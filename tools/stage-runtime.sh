#!/usr/bin/env bash
# Package the game-specific Linux libraries from the configured Debian/Ubuntu host.
set -euo pipefail
export LC_ALL=C
package=$1
lib="$package/lib/snowstorm-pvp"
runtime="$lib/runtime"
mkdir "$runtime"
ldd "$lib/snowstorm_client" > "$package/linked.txt"
for soname in libsfml-{graphics,window,audio,system}.so.3.0 libSDL2-2.0.so.0 \
              libstb.so.0 libvorbis.so.0 libvorbisfile.so.3 libvorbisenc.so.2 libFLAC.so.14 libogg.so.0; do
    source_path=$(awk -v name="$soname" '$1==name && $2=="=>" {print $3}' "$package/linked.txt")
    if [[ ! -f $source_path ]]; then
        echo "Missing stage dependency $soname. Use --compo for a system-library build." >&2
        exit 1
    fi
    owner=$(dpkg-query -S "$(readlink -f "$source_path")")
    package_id=${owner%%: *}
    owner=${package_id%%:*}
    cp -L "$source_path" "$runtime/$soname"
    cp -L "/usr/share/doc/$owner/copyright" "$lib/licenses/$owner.txt"
    printf '%s  ' "$soname" >> "$lib/licenses/runtime.txt"
    dpkg-query -W -f='${Package} ${Version}\n' "$package_id" >> "$lib/licenses/runtime.txt"
done
rm "$package/linked.txt"
