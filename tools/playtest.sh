#!/usr/bin/env bash
# Build and verify a local Linux candidate from an existing Release configuration.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
cd "${1:-$root/build}"
build=$PWD
for setting in CMAKE_BUILD_TYPE:STRING=Release SNOWSTORM_BUILD_CLIENT:BOOL=ON BUILD_TESTING:BOOL=ON; do
    grep -Fxq "$setting" CMakeCache.txt || { echo "Configure with $setting first" >&2; exit 1; }
done
edition=playtest
if [[ ${2:-} == --compo ]]; then
    edition=compo
elif [[ ${2:-} == --stage ]]; then
    edition=stage
elif [[ -n ${2:-} ]]; then
    echo "Usage: tools/playtest.sh BUILD_DIR [--compo|--stage]" >&2
    exit 1
fi
name="snowstorm-$edition"
out=$(mktemp -d "$build/$edition-XXXXXX")
echo "Playtest output: $out"
{
    cmake --build . --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
    ctest --output-on-failure --no-tests=error
    if [[ $edition != playtest ]]; then
        # Assemble from an allowlist, leaving the ordinary installation untouched.
        installed="$out/stage/lib/snowstorm-pvp"
        cmake --install . --prefix "$out/stage" --strip
        python3 "$root/tools/compo_assets.py" "$out/generated"
        package="$out/dist/$name"
        lib="$package/lib/snowstorm-pvp"
        mkdir -p "$lib/assets/"{audio,sprites,terrain}
        cp -R "$out/stage/bin" "$package/"
        cp -R "$installed"/{data,licenses,snowstorm_client} "$lib/"
        cp -R "$installed/assets/shaders" "$lib/assets/"
        cp "$installed/assets/sprites/"{players,players_slide,arena_cover}.png "$lib/assets/sprites/"
        while read -r cue; do
            cp "$installed/assets/audio/$cue.wav" "$lib/assets/audio/"
        done < <(awk -F ', ' '/^SOUND\(/ {print $2}' "$root/client/SoundBank.def")
        cp "$out/generated/"*.wav "$lib/assets/audio/"
        cp "$out/generated/snowfield.png" "$lib/assets/terrain/"
        cp "$root/packaging/COMPO_ASSETS.md" "$lib/assets/LICENSES.md"
        if [[ $edition == stage ]]; then
            "$root/tools/stage-runtime.sh" "$package"
            cp "$root/packaging/stage.sh" "$package/"
            { cat "$root/packaging/STAGE.txt"; echo; cat "$root/packaging/COMPO.txt"; } > "$package/README.txt"
            (cd "$package" && find bin lib stage.sh README.txt -type f -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
        else
            cp "$root/packaging/COMPO.txt" "$package/README.txt"
        fi
        tar -C "$out/dist" -czf "$out/$name.tar.gz" "$name"
        guide=README.txt
    else
        cpack -G TGZ -B "$out" -D CPACK_PACKAGE_FILE_NAME="$name"
        guide=PLAYTEST.md
    fi
    cd "$out"
    sha256sum "$name.tar.gz" > SHA256SUMS
    sha256sum -c SHA256SUMS
    tar -xzf "$name.tar.gz"
    game="$out/$name/bin/snowstorm-pvp"
    content="$out/$name/lib/snowstorm-pvp"
    test -s "$name/$guide"
    if [[ $edition == stage ]]; then
        "$name/stage.sh" --check
        "$name/stage.sh" --koth --no-audio --screenshot stage-koth.png
        test -s stage-koth.png
        "$name/stage.sh" --ctf --no-audio --screenshot stage-ctf.png
        test -s stage-ctf.png
        LD_LIBRARY_PATH="$content/runtime" ldd "$content/snowstorm_client" > runtime.log
        for library in "$content"/runtime/*; do
            grep -Fq "=> $library (" runtime.log
        done
    fi
    "$game" --help
    for map in "$root"/data/maps/*.{json,ldtk}; do
        "$game" --validate-map "$content/data/maps/${map##*/}"
    done
    for mode in free-for-all king-of-the-hill last-snowman-standing capture-the-flag; do
        scale=1
        if [[ $mode == last-snowman-standing ]]; then scale=2; fi
        printf '{"version":1,"match_mode":"%s","ui_scale":%s}\n' "$mode" "$scale" > "$mode.json"
        "$game" --settings "$mode.json" --save-settings
        grep -Eq "\"match_mode\"[[:space:]]*:[[:space:]]*\"$mode\"" "$mode.json"
        "$game" --settings "$mode.json" --no-audio --screenshot "$mode.png"
        test -s "$mode.png"
    done
    # Check the packaged client's migration before launching any legacy CTF roster.
    printf '%s\n' '{"version":1,"match_mode":"capture-the-flag","player_count":3}' > legacy-ctf.json
    "$game" --settings legacy-ctf.json --save-settings
    grep -Eq '"player_count"[[:space:]]*:[[:space:]]*4' legacy-ctf.json
    echo "Checks passed. See $out/$name/$guide"
} 2>&1 | tee "$out/checks.log"
