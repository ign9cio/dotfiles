#!/usr/bin/env bash
#
# Launch ES-DE with the gamepad PS button (BTN_MODE)
#
# Dependencies:
#   - hyprland (scratch helper)
#   - libnotify (notify-send)

set -u

find_controller() {
	awk '
		$0 == "N: Name=\"Wireless Controller\"" { ctrl = 1; next }
		ctrl && /^N: Name=/ { ctrl = 0 }
		ctrl && /H: Handlers=/ {
			sub(/^.*Handlers=/, "")
			if (split($0, h, " ") > 0 && h[1] ~ /^event[0-9]+$/) {
				print "/dev/input/" h[1]
				exit
			}
		}
	' /proc/bus/input/devices 2>/dev/null
}

launch_esde() {
	local sig
	sig=$(ls -dt /run/user/"$(id -u)"/hypr/*/ 2>/dev/null | head -1 | sed 's|.*/hypr/||; s|/$||')
	[[ -n $sig ]] || return
	HYPRLAND_INSTANCE_SIGNATURE=$sig "$HOME/.config/scripts/scratch" esde "es-de" >/dev/null 2>&1 &
}

last_launch=0

while :; do
	dev=$(find_controller)

	if [[ -z $dev ]]; then
		sleep 5
		continue
	fi

	if ! (exec 3<"$dev") 2>/dev/null; then
		notify-send -a "System" "󱎓 Games" "Gamepad not readable" -u critical
		sleep 15
		continue
	fi

	cat "$dev" 2>/dev/null | stdbuf -oL od -An -v -w24 -t u2 |
	while read -r t1 t2 t3 t4 t5 t6 t7 t8 typ code vlo vhi; do
		[[ $typ == 1 ]] || continue
		[[ $code == 316 ]] || continue          # BTN_MODE (PS button)
		[[ $((vlo + vhi * 65536)) == 1 ]] || continue
		now=$(date +%s%N)
		if (( now - last_launch > 200000000 )); then
			launch_esde
			last_launch=$now
		fi
	done

	sleep 3
done
