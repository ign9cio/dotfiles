---
name: fuji-hyprland
description: Develop or debug Fuji's own Hyprland integration in fuji/hypr/, including shipped shell shortcuts, panel rules, portal environment and session hooks.
---

# Change Fuji's Hyprland integration

Start at [fuji/hypr/hyprland.lua](../../../fuji/hypr/hyprland.lua). Only
the Fuji login loads this layer. Follow its [environment](../../../fuji/hypr/environment.lua),
[session hooks](../../../fuji/hypr/autostart.lua), [shell shortcuts](../../../fuji/hypr/keybinds.lua)
or [shell window rules](../../../fuji/hypr/window-rules.lua).
For personal changes, even overrides of Fuji actions, use
[dotfiles-config](../dotfiles-config/SKILL.md).

1. Check `hyprctl version` on the intended compositor and match its Lua API.
   Confirm the Fuji login and inspect the relevant `hyprctl binds` or
   `hyprctl clients` output. An absent SSH display is inconclusive.
2. Follow the [Hyprland hierarchy](../../../docs/development/hyprland.md)
   to rule out later User, Host or Local overrides before changing a default.
3. For a failed binding, test its underlying action separately. Check modifier
   and key collisions across layers. For shared bindings update the [Settings reference](../../../fuji/src/panels/settings/shortcuts.c)
   and [shortcut guide](../../../docs/desktop/shortcuts.md). For startup,
   distinguish [compositor hooks](../../../fuji/hypr/autostart.lua)
   from units started by the graphical session; avoid duplicate commands.
4. Syntax-check each edited file separately with `luac -p` when available.
   Linked files can trigger a live reload. Check `hyprctl configerrors`,
   the effective binding or rule, and the original interaction. Check
   login-only behavior in a fresh test session. Report runtime checks skipped
   if the compositor is inaccessible.
