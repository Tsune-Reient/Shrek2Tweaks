#!/usr/bin/env bash
# Update an existing Shrek 2 Widescreen installation. Leave other mods alone.
set -euo pipefail
cd_from=$(dirname -- "$(realpath -- "$0")")
system=${1:-${SYSTEM:-"/mnt/sata-hdd1/ext4/.games/Faugus/Library/Shrek 2/System"}}
name=Shrek2Widescreen.asi
target="$system/$name"
fail() { printf '%s\n' "$*" >&2; exit 1; }
[[ $# -le 2 ]] || fail 'Usage: ./install.sh ["/path/to/Shrek 2/System" ["/path/to/Shrek 2 RU"]]'
exe=("$system"/[Gg][Aa][Mm][Ee].[Ee][Xx][Ee])
[[ -f "${exe[0]}" && -f "$target" && ! -L "$target" ]] ||
    fail "Expected an existing installation in $system. Pass the game System directory."
[[ $(sha256sum < "$system/SHGame.u" | cut -d' ' -f1) == ddc28e6c44acb65b362633cc6fd554438f89703d92a95cfcd2956fe948fcbf3f ]] ||
    fail 'Unsupported SHGame.u.'
wrapper=("$system"/[Dd]3[Dd]8.[Dd][Ll][Ll])
grep -aqF Direct3DCreate9 "${wrapper[0]}" 2>/dev/null ||
    fail "d3d8to9 is required. Place its d3d8.dll in $system: https://github.com/crosire/d3d8to9/releases"
if pgrep -ix 'game.exe' >/dev/null; then fail 'Close the game before updating.'; fi
tmp=$(mktemp "$system/.widescreen.XXXXXX")
trap 'unlink "$tmp" 2>/dev/null || true' EXIT
if [[ -f "$cd_from/$name" ]]; then
    cp -- "$cd_from/$name" "$tmp"
elif [[ -f "$cd_from/Shrek2-Widescreen.zip" ]]; then
    unzip -p "$cd_from/Shrek2-Widescreen.zip" "$name" > "$tmp"
else
    cp -- "$cd_from/build/$name" "$tmp"
fi
[[ $(head -c2 "$tmp") == MZ ]] && grep -aqF InitializeASI "$tmp" ||
    fail 'Invalid or missing ASI.'
if [[ $# == 2 ]]; then
    python3 "$cd_from/import-russian.py" "$system" "$2"
elif [[ -f "$system/Russian/pack-v1" || -f "$system/Languages/Russian/pack-v1" ]]; then
    ru="$system/../../Shrek 2 RU"
    if [[ -f "$ru/Help/Logo.bmp" && -f "$ru/Help/SafeLogo.bmp" ]]; then
        python3 "$cd_from/import-russian.py" "$system" "$ru"
    elif [[ -f "$system/Russian/pack-v1" ]]; then
        python3 "$cd_from/import-russian.py" "$system"
    fi
fi
if cmp -s "$tmp" "$target"; then echo 'Already up to date.'; exit 0; fi
backup="$system/../Widescreen backups"
mkdir -p "$backup"
saved=$(mktemp "$backup/Shrek2Widescreen-$(date +%Y%m%d-%H%M%S).XXXXXX.backup")
cp -p -- "$target" "$saved"
cmp "$target" "$saved"
printf 'Backup saved to %s\n' "$saved"
chmod --reference="$target" "$tmp"
digest=$(sha256sum < "$tmp")
mv -fT -- "$tmp" "$target"
trap - EXIT
[[ $(sha256sum < "$target") == "$digest" ]] || fail 'Installed checksum mismatch.'
printf 'Installed and verified %s\n' "$target"
