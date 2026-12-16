---
name: fuji-hyprland
description: Change or troubleshoot Hyprland Lua bindings, monitor arrangements, scaling, input, window rules, workspaces and startup hooks.
---

# Change compositor behavior

1. Check `hyprctl version` on the intended compositor and match its Lua API.
   Inspect only the relevant output from `hyprctl binds`, `hyprctl monitors`,
   `hyprctl devices` or `hyprctl clients`. Do not assume a particular
   connector, keyboard or instance. An absent SSH display is inconclusive.
2. Follow [Fuji](../../../fuji/hypr/hyprland.lua) → [Personal](../../../config/hypr/hyprland.lua) → Host and the
   [ownership guide](../../../docs/development/fuji.md#shortcuts-and-hyprland).
   Shared defaults belong in [modules](../../../config/hypr/), application rules in [window-rules.lua](../../../config/hypr/window-rules.lua),
   Kipp settings behind its hostname condition, local overrides last.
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
