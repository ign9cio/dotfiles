---
name: fuji-hyprland
description: Edit or debug Hyprland Lua layers, desktop keybindings, keyboard layout, touchpad settings, app-to-workspace rules and session hooks.
---

# Change compositor behavior

For workspace-to-screen placement, outputs or lid behavior start with
`monitor-setup`. For an app rule match the stable class from
`hyprctl -j clients`, avoid broad title matches and test a new window. A binding needs
an executable available to Hyprland, not a Zsh alias. Ask before replacing
an occupied chord.

1. Check `hyprctl version` on the intended compositor and match its Lua API.
   Inspect only the relevant output from `hyprctl binds`, `hyprctl monitors`,
   `hyprctl devices` or `hyprctl clients`. Do not assume a particular
   connector, keyboard or instance. An absent SSH display is inconclusive.
2. Follow the [Hyprland hierarchy](../../../docs/development/hyprland.md)
   for both login paths, the correct layer and safe overrides.
3. For a failed binding, test its underlying action separately. Check modifier
   and key collisions across layers. For shared bindings update the [Settings reference](../../../fuji/src/panels/settings/shortcuts.c)
   and [shortcut guide](../../../docs/desktop/shortcuts.md). For startup,
   distinguish [compositor hooks](../../../fuji/hypr/autostart.lua)
   from units started by the graphical session; avoid duplicate commands.
4. Syntax-check each edited file separately with `luac -p` when available.
   Linked files can trigger a live reload. Keep a working output and recovery
   path for display changes. After reload check `hyprctl configerrors`, the
   effective binding or monitor state, and the original interaction. Check
   login-only behavior in a fresh test session. Report runtime checks skipped
   if the compositor is inaccessible.
