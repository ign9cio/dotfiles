#!/usr/bin/env bash
# Exercise the compiled publisher and GLib subscriber without touching the desktop.
set -euo pipefail
root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
export XDG_DATA_HOME="$root/data" XDG_CONFIG_HOME="$root/config" XDG_CACHE_HOME="$root/cache" XDG_STATE_HOME="$root/state"
mkdir -p "$XDG_DATA_HOME" "$XDG_CONFIG_HOME" "$XDG_STATE_HOME/fuji"
export GSETTINGS_BACKEND=memory
ln -s "$PWD" "$XDG_DATA_HOME/fuji"
mkdir -p "$XDG_CONFIG_HOME/fontconfig/conf.d"
font="$XDG_CONFIG_HOME/fontconfig/conf.d/60-fuji.conf"
ln -s "$(realpath ../config/fontconfig/60-fuji.conf)" "$font"
ln -s /usr/bin/true "$root/hyprctl"
PATH="$root:$(dirname "$1"):$PATH"
export PATH
[[ $(fuji current) == 'sumi-fuji ac8a8c' ]]
printf '1\n' > "$XDG_STATE_HOME/fuji/selection"
[[ $(fuji current) == 'first-light ac8a8c' ]]
printf '2\n' > "$XDG_STATE_HOME/fuji/selection"
fuji refresh
[[ $(fuji current) == 'cedar-mist 8aabac' ]]
"$1"
grep -q '<family>Source Sans 3</family>' "$font"
fuji init
[[ $(readlink "$font") == "$(realpath ../config/fontconfig/60-fuji.conf)" ]]
rm "$font"
echo custom > "$font"
fuji init
grep -qx custom "$font"
if fuji select missing 2>/dev/null; then exit 1; fi
if fuji select first-light invalid 2>/dev/null; then exit 1; fi
[[ $(fuji current) == 'offshore 8f8aac' ]]
[[ ! -e "$XDG_STATE_HOME/fuji/highlight" ]]
printf '/old/fuji/views/snowfall.jpg\n' > "$XDG_STATE_HOME/fuji/selection"
fuji refresh
[[ $(fuji current) == 'snowfall c0bed4' ]]
[[ $(<"$XDG_CACHE_HOME/fuji/active.theme") == 'snowfall solid c0bed4 '* ]]
printf '/old/fuji/views/4.jpg\n' > "$XDG_STATE_HOME/fuji/selection"
[[ $(fuji current) == 'offshore 8f8aac' ]]
