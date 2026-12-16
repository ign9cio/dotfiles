# Peripherals

- **Camera:** check the shutter, `/dev/video*`, `v4l2-ctl --list-devices`
  if installed, PipeWire devices, the app's selected camera and site permissions.
  Distinguish a camera from screen sharing (the latter uses a desktop portal).
  Check for another app using the device. Let the user perform the preview;
  do not capture or transmit frames.
- **Printer:** determine USB vs network, check `lpstat -t` if CUPS is
  installed, queue state and selected default. For network printing use the
  known printer address and its supported IPP configuration. A stopped queue
  and a missing driver are different. Preserve jobs. Print a test page only
  when requested and verify it physically.
- **Input:** compare `hyprctl devices` with kernel input devices and the
  actual keyboard layout. Test one app vs all apps and distinguish key
  mapping from shortcuts. Keep a working input path when changing touchpad
  or keyboard behavior. For persistent layout/scroll settings use
  `desktop-customize`. Do not log keystrokes.

If a diagnostic utility isn't installed, use existing tools first. Check
session access rather than making device files world-writable.
