#!/usr/bin/env bash
set -euo pipefail
# Set only bloom keys, preserving all other KWin configuration.
cd -- "$(dirname -- "$0")"
while IFS='=' read -r key value; do
    [[ -z "$key" || "$key" == \[* || "$key" == \#* ]] && continue
    kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key "$key" "$value"
done < recommended.ini
