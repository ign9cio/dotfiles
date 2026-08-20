#!/usr/bin/env bash
#
# Take a region screenshot and copy it to the clipboard.

file="$HOME/screenshots/screenshot-$(date +'%Y-%m-%d_%H-%M-%S').png"
grim -g "$(slurp)" "$file"
cat "$file" | wl-copy
