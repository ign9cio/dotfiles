---
name: desktop-customize
description: Personalize Fuji themes, wallpaper, fonts, bar controls, keyboard shortcuts, keyboard layout, touchpad, window rules and workspace assignments. Use monitor-setup for physical screens.
---

# Make the desktop feel right

Translate the goal into the smallest control. Record the previous setting,
confirm scope if ambiguous, change one thing, verify it in the affected app,
and give the exact undo. Do not modify the desktop for a how-to question.

| Goal | First choice |
| --- | --- |
| Colors or wallpaper | `Super+Shift+T`, preview theme cards. For a requested CLI change record `fuji current` and use `fuji select ID` from the installed catalog. |
| Larger labels | Appearance → Interface font, preview 90–120%, Enter applies, Esc cancels. Kitty and browser zoom are separate. |
| Less clutter, clock, notification duration, clipboard size, screenshot folder or idle lock | `Super+,` → Shell. Use the existing preference and verify its consumer; do not edit generated caches. |
| Shortcut or input behavior | Compare `hyprctl binds` or `hyprctl devices` with `config/hypr/` and the host's overrides. Test the intended action separately. |
| Always place an app here | Inspect its stable class with `hyprctl -j clients`; avoid broad title matches. Use an application rule, not a global workspace move. |

For persistent edits see `docs/development/fuji.md` and `docs/desktop/appearance.md`.
Use `dotfiles-config` for the binding recipes, shortcuts intercepted by
terminal apps, and settings outside the Fuji desktop.
Local `~/.config/fuji-local/{keybinds,input}.lua` loads last; use the actual
XDG root. Tracked host changes go through `config/hypr/hosts/<hostname>/init.lua`.
Use `layer.bind` or `layer.window_rule` with the exact earlier chord or name
when deliberately replacing it. Avoid collisions and preserve existing keys.
Check Lua syntax, `hyprctl configerrors` and the real shortcut or next new window.
For new artwork, controls or shared functionality consult the repository's
appearance, Settings or Hyprland skill rather than patching installed outputs.
