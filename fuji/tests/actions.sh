#!/usr/bin/env bash
set -euo pipefail
export HOME
HOME=$(mktemp -d)
trap 'rm -rf "$HOME"' EXIT
export XDG_STATE_HOME="$HOME/state" PATH="$HOME:$PATH"
export DBUS_SESSION_BUS_ADDRESS=unix:path="$HOME/no-bus"
cp "$1" "$HOME/fuji"
cat > "$HOME/mock" <<'EOF'
#!/bin/bash
echo "${0##*/} $*" >> "$HOME/log"
case ${0##*/} in
    hyprctl) echo '{"at":[-50,20],"size":[640,480]}' ;;
    grim) echo image > "${!#}" ;;
    wl-copy) cat > "$HOME/copied" ;;
    wpctl) echo "Volume: 0.57" ;;
    brightnessctl) echo "screen,backlight,50,50%,100" ;;
    make) exit "${BUILD_STATUS:-0}" ;;
esac
EOF
chmod +x "$HOME/mock"
for tool in hyprctl grim wl-copy notify-send wpctl brightnessctl osd make systemctl; do
    ln -s mock "$HOME/$tool"
done
fuji screenshot window
grep -q '^grim -g -50,20 640x480 ' "$HOME/log"
cmp "$HOME/copied" "$HOME"/screenshots/*.png
fuji level volume up
fuji level brightness down
grep -qx 'osd volume 57 up' "$HOME/log"
grep -qx 'osd brightness 50 down' "$HOME/log"
export XDG_DATA_HOME="$HOME/data"
mkdir -p "$XDG_DATA_HOME/fuji"
touch "$XDG_DATA_HOME/fuji/Makefile"
if BUILD_STATUS=1 fuji reload --build 2>/dev/null; then exit 1; fi
if grep -Eq '^(systemctl|hyprctl reload)' "$HOME/log"; then exit 1; fi
: > "$HOME/log"
fuji reload
fuji reload --build
diff -u - <(sed -E 's/^(make|systemctl --user restart) .*/\1/;s/^notify-send .* -u low /notify /' "$HOME/log") <<'EOF'
hyprctl reload
systemctl --user restart
notify Fuji Shell restarted
make
hyprctl reload
systemctl --user restart
notify Fuji Shell rebuilt and restarted
EOF
