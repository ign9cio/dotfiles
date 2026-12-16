#!/usr/bin/env bash
# Read-only facts for the desktop owner. No network requests or service activation.
set -u
export LC_ALL=C
printf 'host\t%s\nkernel\t%s\n' "$(uname -n)" "$(uname -r)"
instructions=${XDG_CONFIG_HOME:-$HOME/.config}/opencode/AGENTS.md
revision=unknown
if path=$(realpath -e "$instructions" 2>/dev/null) && [[ $path == */config/opencode/AGENTS.md ]]; then
    repo=${path%/config/opencode/AGENTS.md}
    revision=$(git -C "$repo" rev-parse --short HEAD 2>/dev/null) || revision=unknown
fi
printf 'dotfiles\t%s\n' "$revision"
if command -v pacman >/dev/null; then
    pacman -Q hyprland pipewire-audio wireplumber bluez tailscale 2>/dev/null |
        awk '{printf "package.%s\t%s\n",$1,$2}'
fi
for directory in / "$HOME"; do
    usage=$(df --output=pcent "$directory" 2>/dev/null | awk 'NR==2 {print $1}')
    if [[ $directory == / ]]; then label=root; else label=home; fi
    printf '%s.used\t%s\n' "$label" "${usage:-unknown}"
done
awk '/^MemTotal:/ {total=$2} /^MemAvailable:/ {avail=$2}
     END {if (total && avail != "") printf "memory.available\t%d/%d MiB\n",avail/1024,total/1024}' /proc/meminfo
shopt -s nullglob
for kind in /sys/class/bluetooth/hci* /sys/class/sound/card[0-9]* /sys/class/drm/card[0-9]*/device/driver; do
    case $kind in
        */driver) printf 'graphics.driver\t%s\n' "$(basename "$(realpath "$kind")")" ;;
        */hci*) printf 'bluetooth.controller\t%s\n' "${kind##*/}" ;;
        */card*) printf 'sound.card\t%s\n' "${kind##*/}" ;;
    esac
done

units() {
    local scope=$1 unit state failures
    shift
    if ! systemctl "--$scope" show -p Version >/dev/null 2>&1; then
        printf '%s.manager\tunavailable\n' "$scope"
        return
    fi
    if failures=$(systemctl "--$scope" --failed --no-legend --no-pager --plain 2>/dev/null); then
        printf '%s.failed\t%s\n' "$scope" "$(awk 'NF {count++} END {print count+0}' <<< "$failures")"
    fi
    for unit in "$@"; do
        state=$(systemctl "--$scope" show "$unit" -p LoadState -p ActiveState --value 2>/dev/null) || state=unknown
        printf '%s.%s\t%s\n' "$scope" "$unit" "${state//$'\n'/ }"
    done
}
units system NetworkManager.service bluetooth.service tailscaled.service docker.service
units user fuji-session.target fuji-build.service fuji-bar.service fuji-panels.service \
    pipewire.socket pipewire-pulse.socket wireplumber.service ssh-agent.service opencode.service
