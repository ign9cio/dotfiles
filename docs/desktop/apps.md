# Desktop applications

The full profile installs Kitty, Firefox, OpenCode Desktop and Discord.
[Hyprland rules](../../config/hypr/window-rules.lua) place Firefox on workspace 1,
OpenCode on 2, Kitty on 3, WhatsApp on 4, and Discord and YouTube on 5.
See [shortcuts](shortcuts.md) for workspace keys.

## Firefox

Setup finds profiles containing `prefs.js` under `~/.config/mozilla/firefox/`
or `~/.mozilla/firefox/`. It links [preferences and styles](../../config/firefox)
into each profile. On a fresh desktop, open Firefox once, close it, then
rerun `./install` to apply the defaults. Restart Firefox after changes.

Picture-in-Picture opens as a floating, pinned 640×360 window at the
bottom-right of the display.

## Machine-specific settings

Use **Host** for a setting that should follow a named computer through a
reinstall, or **Local** to keep it out of Git. See the
[Hyprland hierarchy](../development/hyprland.md) for files and examples.
