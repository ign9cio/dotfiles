# Sound and microphones

1. Have the user play audio or open the affected app's input test. In
   `Super+A`, check **Output** or **Input**, volume and mute. Compare
   `wpctl status` and `wpctl get-volume @DEFAULT_AUDIO_SINK@` or
   `@DEFAULT_AUDIO_SOURCE@`. Do not make a recording to diagnose a mute.
2. If only one app is affected check its device selector and permission,
   then Playback or Recording (`1` or `2`). A pinned stream ignores the system
   default. Move only that stream. An output monitor records desktop sound,
   not a microphone. For speakers vs HDMI or a jack use Devices (`3`) and
   Profiles (`4`); profile changes affect the whole card.
3. No real device? Compare `/proc/asound/cards`, `wpctl status`, `pactl info`
   if available, and `systemctl --user is-active pipewire.socket
   pipewire-pulse.socket wireplumber.service`. Check individual results.
   ALSA cards with no PipeWire nodes point to userspace; compare installed
   packages to `installer/packages/fuji.txt`. If the cards are absent, use
   [driver checks](drivers.md). Don't interrupt an active call to restart audio.
4. Retest a known sound at moderate volume, or let the user check the input
   meter in the affected app. Confirm the routing survives reopening the app.

## Bluetooth

`Super+Shift+B` opens Bluetooth. Check `/sys/class/bluetooth/hci*`,
`rfkill list bluetooth`, `systemctl status bluetooth` and `bluetoothctl list`
when the daemon is running. A service skipped for a missing kernel interface,
an unpowered controller, and a blocked radio require different fixes.
A proprietary 2.4 GHz receiver is not necessarily a Bluetooth controller.

If no controller appears, check the machine specification, USB enumeration
and driver messages before declaring hardware absent. If present, check
`bluetoothctl show`, physical radio switches and the BlueZ packages. Use
short discovery in Settings with the intended accessory in pairing mode.
Confirm identity before pairing. Avoid removing existing pairings to test.
For low-quality headset audio, compare stereo playback with the two-way
microphone profile; consider a separate microphone. Check the actual sound
route after connection, not just the paired flag.
