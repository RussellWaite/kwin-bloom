#!/usr/bin/env bash
# Use a disposable Nix profile, tiny stand-in build outputs and no real desktop.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export HOME=$work
export NIX_CONFIG='extra-experimental-features = nix-command flakes'
plugin=lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so
profile=$work/.nix-profile
mkdir -p "$work/pkg/$(dirname "$plugin")" "$work/other/bin"
echo other > "$work/other/bin/unrelated"
echo first > "$work/pkg/$plugin"
first=$(nix store add-path --name kwin-bloom-0.2.0 "$work/pkg")
echo second > "$work/pkg/$plugin"
second=$(nix store add-path --name kwin-bloom-0.2.0 "$work/pkg")
other=$(nix store add-path --name unrelated "$work/other")

# Only the profile commands go to Nix. Always provide a private --profile.
export work profile plugin
nix() {
    if [[ $1 == build ]]; then
        [[ $* == *"github:NixOS/nixpkgs/0123456789012345678901234567890123456789"* ]] || return 1
        [[ $build != fail ]] || return 1
        echo "$build"
        return
    fi
    [[ $1 == profile ]] || return 1
    if [[ $2 == remove && $3 == "${fail_remove:-}" ]]; then return 1; fi
    command nix profile "$2" --profile "$profile" "${@:3}"
}
nixos-version() { echo '{"nixpkgsRevision":"0123456789012345678901234567890123456789"}'; }
kwriteconfig6() { echo "$4 $6=$7" >> "$work/settings"; }
qdbus() {
    echo "$*" >> "$work/calls"
    if [[ -f $work/offline ]]; then return 1; fi
    case $3 in
        *.GetConnectionUnixProcessID) echo 1234 ;;
        *.isEffectLoaded) if [[ -f $work/maps ]]; then echo true; else echo false; fi ;;
        *.loadEffect) readlink -e "$profile/$plugin" > "$work/maps"; echo true ;;
        reconfigure|*.reconfigureEffect) ;;
        *) return 1 ;;
    esac
}
awk() {
    if [[ $2 == /proc/1234/maps ]]; then
        if [[ -f $work/maps ]]; then cat "$work/maps"; fi
    else
        command awk "$@"
    fi
}
export -f nix nixos-version kwriteconfig6 qdbus awk
expect_failure() {
    if "$@" > "$work/log" 2>&1; then
        cat "$work/log"
        echo "Expected failure: $*" >&2
        exit 1
    fi
}

export build=$first
expect_failure bash install.sh --unknown
expect_failure bash install.sh --status --enable
bash install.sh --build-only
[[ ! -e $profile && ! -e $work/settings && ! -e $work/calls ]]
touch "$work/offline"
bash install.sh > "$work/log"
grep -F 'verified on disk only' "$work/log"
expect_failure bash install.sh --status
[[ ! -e $work/settings && -f $profile/$plugin ]]
rm -- "$work/offline"
bash install.sh --enable --preset
grep -Fx 'Plugins kwin_bloomEnabled=true' "$work/settings"
grep -Fx 'Effect-kwin_bloom Strength=1.6' "$work/settings"
bash install.sh --status
[[ $(cat "$work/maps") == "$first/$plugin" ]]
bash install.sh --preset > "$work/log"
grep -F 'org.kde.kwin.Effects.reconfigureEffect kwin_bloom' "$work/calls"

nix profile add "$other"
generation=$(readlink "$profile")
before=$(cat "$work/settings")
bash install.sh
[[ $(readlink "$profile") == "$generation" && $(cat "$work/settings") == "$before" ]]
build=fail expect_failure bash install.sh --enable
build=$other expect_failure bash install.sh
[[ $(readlink "$profile") == "$generation" ]]

build=$second
export fail_remove=$first
expect_failure bash install.sh
[[ $(readlink -e "$profile/$plugin") == "$first/$plugin" ]]
nix profile list --json | jq -e '.elements | length == 2' >/dev/null
unset fail_remove
: > "$work/calls"
bash install.sh > "$work/log"
grep -F 'log out and back in' "$work/log"
[[ $(readlink -e "$profile/$plugin") == "$second/$plugin" ]]
[[ $(cat "$work/settings") == "$before" && -f $profile/bin/unrelated ]]
if grep -E 'loadEffect|reconfigure' "$work/calls"; then exit 1; fi
expect_failure bash install.sh --status
echo "$second/$plugin" > "$work/maps"
bash install.sh --status

# A second update may change the Nix entry name. Never rely on its suffix.
build=$first
bash install.sh
[[ $(readlink -e "$profile/$plugin") == "$first/$plugin" ]]
nix profile list --json | jq -e '.elements | length == 2' >/dev/null
nix profile add --priority 7 "$second"
generation=$(readlink "$profile")
expect_failure bash install.sh
[[ $(readlink "$profile") == "$generation" ]]
echo "Installer tests passed"
