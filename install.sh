#!/usr/bin/env bash
# Run as the desktop user on the NixOS host. Never restart KWin.
set -euo pipefail
cd -- "$(dirname -- "$0")"

usage() {
    cat <<'EOF'
Usage: bash install.sh [--enable] [--preset]
       bash install.sh --build-only | --status | --help

Build against the running NixOS revision and install or update the user's
Bloom package. Keep existing settings and startup policy by default.
  --enable      Enable at login and load now if the session can use this build.
  --preset      Apply Subtle Neon (overwrites the keys in recommended.ini).
  --build-only  Build and verify ./result without changing the profile or KDE.
  --status      Inspect the installed plugin and current KWin session only.
EOF
}

die() { echo "Bloom: $*" >&2; exit 1; }
need() { command -v "$1" >/dev/null || die "Missing command: $1"; }

enable=false
preset=false
action=install
for arg in "$@"; do
    case "$arg" in
        --enable) enable=true ;;
        --preset) preset=true ;;
        --status|--build-only) [[ $# == 1 ]] || die "$arg must be used alone"; action=$arg ;;
        --help|-h) usage; exit 0 ;;
        *) usage >&2; die "Unknown option: $arg" ;;
    esac
done

plugin=lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so
installed=$HOME/.nix-profile/$plugin
effect() { "$bus" org.kde.KWin /Effects "org.kde.kwin.Effects.$1" kwin_bloom; }

# Process names are wrapped on NixOS. Inspect the owner of the actual bus name.
inspect_session() {
    local pid paths path
    stale=false
    mapped=false
    loaded=unknown
    bus=$(command -v qdbus || command -v qdbus6 || true)
    if [[ -z $bus ]] || ! pid=$("$bus" org.freedesktop.DBus /org/freedesktop/DBus \
        org.freedesktop.DBus.GetConnectionUnixProcessID org.kde.KWin 2>/dev/null) ||
        [[ ! $pid =~ ^[0-9]+$ ]]; then
        echo "No accessible KWin session. Run bash install.sh --status from KDE."
        return 1
    fi
    loaded=$(effect isEffectLoaded) || { echo "Could not query KWin effects."; return 1; }
    echo "KWin PID $pid, Bloom loaded: $loaded"
    paths=$(awk '/\/kwin_bloom[.]so( |$)/ {print $6}' "/proc/$pid/maps" | sort -u) ||
        { echo "Could not inspect KWin's mapped libraries."; return 1; }
    while IFS= read -r path; do
        [[ -n $path ]] || continue
        echo "Mapped: $path"
        mapped=true
        if [[ $path != "$target" ]]; then stale=true; fi
    done <<< "$paths"
    if $stale; then
        echo "KWin still maps another Bloom build. Save work and log out and back in when ready."
        echo "After login run bash install.sh --status to verify the new library."
        return 1
    fi
    if [[ $loaded == true ]] && ! $mapped; then
        echo "Bloom reports loaded but its mapped file could not be verified."
        return 1
    fi
    if [[ $loaded == true ]]; then
        echo "KWin has loaded the installed build."
    elif [[ $loaded != false ]]; then
        echo "Unexpected KWin response: $loaded"
        return 1
    fi
}

if [[ $action == --status ]]; then
    target=$(readlink -e "$installed") || die "No plugin found at $installed"
    echo "Installed: $target"
    inspect_session || exit 1
    [[ $loaded == true ]] || die "Bloom is installed but unloaded. Run bash install.sh --enable to enable it."
    exit 0
fi

for cmd in nix nixos-version jq; do need "$cmd"; done
if $preset || $enable; then need kwriteconfig6; fi
if $preset; then [[ -r recommended.ini && -r configure-bloom.sh ]] || die "Preset files missing"; fi
rev=$(nixos-version --json | jq -er '.nixpkgsRevision') || die "Cannot read the NixOS revision"
[[ $rev =~ ^[[:xdigit:]]{40}$ ]] || die "Expected a full nixpkgs revision, got $rev"
echo "Building KWin Bloom with nixpkgs $rev"
out=$(nix build -L --no-write-lock-file --print-out-paths \
    --override-input nixpkgs "github:NixOS/nixpkgs/$rev" .) || die "Build failed. Profile unchanged."
target=$out/$plugin
[[ $out == /nix/store/* && -f $target && -s $target ]] || die "Build did not produce $target"
echo "Built: $target"
if [[ $action == --build-only ]]; then exit 0; fi

# Identify the owner by the actual plugin file, independent of profile entry names.
entries=$(nix profile list --json | jq -r '
    .elements[] as $entry | $entry.storePaths[] |
    [., ($entry.priority // 5), ($entry.storePaths | length), $entry.active] | @tsv')
old=
priority=5
while IFS=$'\t' read -r path rank count active; do
    [[ -n $path && -f $path/$plugin ]] || continue
    [[ -z $old ]] || die "Multiple profile entries provide Bloom. Inspect nix profile list."
    [[ $path =~ ^/nix/store/[a-z0-9]{32}-kwin-bloom-[0-9] && $count == 1 && $active == true ]] ||
        die "Refusing to replace a shared or unmanaged entry: $path"
    old=$path
    # Give the two outputs distinct priorities while both are present.
    if [[ $rank == 5 ]]; then priority=6; fi
done <<< "$entries"

current=$(readlink -e "$installed" || true)
[[ $current == "${old:+$old/$plugin}" ]] || die "Profile and $installed disagree. Check nix profile list."
if [[ $old == "$out" ]]; then
    echo "This build is already installed."
else
    # Add first so failed builds and failed adds cannot remove the working copy.
    nix profile add --priority "$priority" "$out"
    if [[ -n $old ]]; then
        echo "Previous build: $old"
        if ! nix profile remove "$old"; then
            echo "Could not remove the old entry. Undoing the add." >&2
            nix profile remove "$out"
            die "Update aborted. Check nix profile list."
        fi
    fi
fi
[[ $(readlink -e "$installed") == "$target" ]] || die "Profile verification failed. Check nix profile list."
echo "Installed: $target"

if $preset; then bash configure-bloom.sh; echo "Applied Subtle Neon."; fi
if $enable; then
    kwriteconfig6 --file kwinrc --group Plugins --key kwin_bloomEnabled true
    echo "Enabled at login."
fi
if ! inspect_session; then
    echo "Installation verified on disk only. No live changes requested from KWin."
    exit 0
fi
if [[ $loaded == true ]]; then
    if $preset; then effect reconfigureEffect; fi
elif $enable; then
    "$bus" org.kde.KWin /KWin reconfigure
    loaded=$(effect isEffectLoaded)
    if [[ $loaded == false ]]; then
        effect loadEffect >/dev/null
    fi
    inspect_session && [[ $loaded == true ]] || die "Installed, but live activation could not be verified."
else
    echo "Startup setting preserved. Use bash install.sh --enable to enable Bloom."
fi
