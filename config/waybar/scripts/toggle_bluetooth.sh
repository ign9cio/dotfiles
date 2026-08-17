#!/bin/bash

notify() {
    dunstify -r 6611 -i bluetooth "$1" "$2" 2>/dev/null || true
}

if ! bluetoothctl show >/dev/null 2>&1; then
    notify "Bluetooth" "No adapter found"
    exit 1
fi

status=$(bluetoothctl show | awk '/Powered:/ {print $2}')

if [ "$status" == "yes" ]; then
    bluetoothctl power off >/dev/null 2>&1
    notify "Bluetooth" "Powered off"
else
    bluetoothctl power on >/dev/null 2>&1
    bluetoothctl discoverable on >/dev/null 2>&1
    notify "Bluetooth" "Powered on · discoverable"
fi