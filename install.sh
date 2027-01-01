#!/usr/bin/env bash
# Update a Shrek2Tweaks or legacy Shrek 2 Widescreen installation.
set -euo pipefail
cd_from=$(dirname -- "$(realpath -- "$0")")
system=${1:-${SYSTEM:-}}
[[ -n "$system" ]] || { echo 'Pass the path to your game System folder.' >&2; exit 1; }
name=Shrek2Tweaks.asi
target="$system/$name"
legacy="$system/Shrek2Widescreen.asi"
fail() { printf '%s\n' "$*" >&2; exit 1; }
[[ $# -le 3 ]] || fail 'Usage: ./install.sh "/path/to/Shrek 2/System" ["/path/to/localized PC edition" ["Language"]]'
exe=("$system"/[Gg][Aa][Mm][Ee].[Ee][Xx][Ee])
[[ -f "${exe[0]}" && ( -f "$target" || -f "$legacy" ) && ! -L "$target" && ! -L "$legacy" ]] ||
    fail "Expected an existing installation in $system. Pass the game System directory."
[[ $(sha256sum < "$system/SHGame.u" | cut -d' ' -f1) == ddc28e6c44acb65b362633cc6fd554438f89703d92a95cfcd2956fe948fcbf3f ]] ||
    fail 'Unsupported SHGame.u.'
wrapper=("$system"/[Dd]3[Dd]8.[Dd][Ll][Ll])
grep -aqF Direct3DCreate9 "${wrapper[0]}" 2>/dev/null ||
    fail "d3d8to9 is required. Place its d3d8.dll in $system: https://github.com/crosire/d3d8to9/releases"
if pgrep -ix 'game.exe' >/dev/null; then fail 'Close the game before updating.'; fi
tmp=$(mktemp "$system/.tweaks.XXXXXX")
trap 'unlink "$tmp" 2>/dev/null || true' EXIT
if [[ -f "$cd_from/$name" ]]; then
    cp -- "$cd_from/$name" "$tmp"
elif [[ -f "$cd_from/Shrek2Tweaks.zip" ]]; then
    unzip -p "$cd_from/Shrek2Tweaks.zip" "$name" > "$tmp"
else
    cp -- "$cd_from/build/$name" "$tmp"
fi
[[ $(head -c2 "$tmp") == MZ ]] && grep -aqF InitializeASI "$tmp" ||
    fail 'Invalid or missing ASI.'
if [[ $# -ge 2 ]]; then
    python3 "$cd_from/import-language.py" "$system" "$2" "${3:-Russian}"
elif [[ -f "$system/Russian/pack-v1" && ! -e "$system/Languages/Russian" ]]; then
    python3 "$cd_from/import-russian.py" "$system"
fi
backup="$system/../Shrek2Tweaks backups"
mkdir -p "$backup"
save_backup() {
    local src=$1 saved
    saved=$(mktemp "$backup/$(basename "$src")-$(date +%Y%m%d-%H%M%S).XXXXXX.backup")
    cp -p -- "$src" "$saved" || return 1
    cmp "$src" "$saved" || return 1
    printf '%s\n' "$saved"
}
reference="$legacy"
[[ -f "$target" ]] && reference="$target"
chmod --reference="$reference" "$tmp"
digest=$(sha256sum < "$tmp")
saved_target=""
saved_legacy=""
if [[ -f "$target" ]] && ! cmp -s "$tmp" "$target"; then
    saved_target=$(save_backup "$target")
    printf 'Backup saved to %s\n' "$saved_target"
fi
if [[ -f "$legacy" ]]; then
    saved_legacy=$(save_backup "$legacy")
    # Keep the byte-identical backup outside the ASI loader's search directory.
    mv -fT -- "$legacy" "$saved_legacy"
    printf 'Legacy ASI archived at %s\n' "$saved_legacy"
fi
if ! cmp -s "$tmp" "$target"; then
    if ! mv -fT -- "$tmp" "$target" || [[ $(sha256sum < "$target") != "$digest" ]]; then
        [[ -z "$saved_target" ]] || cp -p -- "$saved_target" "$target"
        if [[ -z "$saved_target" && -n "$saved_legacy" ]]; then rm -f -- "$target"; fi
        [[ -z "$saved_legacy" ]] || cp -p -- "$saved_legacy" "$legacy"
        fail 'Replacement failed; original ASI restored.'
    fi
fi
# The plugin performs the same migration on manual installs. Never overwrite new files.
for ext in ini history log; do
    old="$system/Shrek2Widescreen.$ext"
    new="$system/Shrek2Tweaks.$ext"
    if [[ -f "$old" && ! -L "$old" && ! -e "$new" && ! -L "$new" ]]; then mv -n -- "$old" "$new"; fi
done
printf 'Installed and verified %s\n' "$target"
