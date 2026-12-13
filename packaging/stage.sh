#!/bin/sh
# One process, one clean session. Never read or replace a competitor's settings.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ -z "${DISPLAY:-}" ]; then
    echo "Start the stage kit from an X11 or XWayland desktop (DISPLAY is unset)." >&2
    exit 1
fi
session=$(mktemp -d)
cleanup()
{
    rm -f "$session/settings.json" "$session/frame.png" "$session/progress.json" \
        "$session/progress.json.bak" "$session/matches.jsonl"
    rmdir "$session"
}
trap cleanup EXIT
game="$root/bin/snowstorm-pvp"
if [ "${1:-}" = --koth ]; then
    shift
    printf '%s\n' '{"version":1,"match_mode":"king-of-the-hill","match_preset":"quick"}' > "$session/settings.json"
elif [ "${1:-}" = --ctf ]; then
    shift
    printf '%s\n' '{"version":1,"match_mode":"capture-the-flag","player_count":2,"match_preset":"quick"}' > "$session/settings.json"
else
    printf '%s\n' '{"version":1,"match_mode":"last_snowman_standing","duration_seconds":90}' > "$session/settings.json"
fi
if [ "${1:-}" = --check ]; then
    (cd "$root" && sha256sum --quiet -c SHA256SUMS)
    "$game" --help >/dev/null
    for map in "$root"/lib/snowstorm-pvp/data/maps/*; do
        "$game" --validate-map "$map"
    done
    "$game" --settings "$session/settings.json" --no-audio --screenshot "$session/frame.png"
    test -s "$session/frame.png"
    echo "Files, runtime, maps and graphics passed. Check sound and controllers in person."
    exit 0
fi
"$game" --settings "$session/settings.json" --fullscreen --demo "$@"
