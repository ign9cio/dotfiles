#!/usr/bin/env bash
#
# Take a screenshot and copy it to the clipboard.
# Usage: screenshot.sh [region|full|window]   (default: region)

mode="${1:-region}"
dir="$HOME/screenshots"
file="$dir/screenshot-$(date +'%Y-%m-%d_%H-%M-%S').png"

mkdir -p "$dir"

case "$mode" in
    region)
        geometry="$(slurp)" || { echo "screenshot cancelled"; exit 1; }
        grim -g "$geometry" "$file"
        ;;
    full)
        grim "$file"
        ;;
    window)
        grim -g "$(hyprctl -j activewindow | jq -r '"\(.at[0]),\(.at[1]) \(.size[0])x\(.size[1])"')" "$file"
        ;;
    *)
        echo "usage: screenshot.sh [region|full|window]" >&2
        exit 1
        ;;
esac

if [ ! -s "$file" ]; then
    notify-send "Screenshot failed" "No image was captured" --icon="camera-photo" -u critical
    exit 1
fi

wl-copy < "$file"
notify-send "Screenshot saved" "$file" --icon="camera-photo"
