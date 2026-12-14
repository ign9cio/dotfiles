#!/usr/bin/env bash
# Exercise the real shell publisher and GLib subscriber without a desktop.
set -euo pipefail
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
export XDG_CONFIG_HOME="$root/config" XDG_CACHE_HOME="$root/cache" XDG_STATE_HOME="$root/state"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_STATE_HOME/fuji"
ln -s "$PWD" "$XDG_CONFIG_HOME/fuji"
hyprctl() { :; }
pkill() { :; }
export -f hyprctl pkill
printf '2\n' > "$XDG_STATE_HOME/fuji/selection"
../scripts/fuji refresh
[[ $(../scripts/fuji current) == 'cedar-mist 8aabac' ]]
"$1"
if ../scripts/fuji select missing 2>/dev/null; then exit 1; fi
[[ $(../scripts/fuji current) == 'offshore 8f8aac' ]]
[[ $(<"$XDG_STATE_HOME/fuji/highlight") == inlay ]]
