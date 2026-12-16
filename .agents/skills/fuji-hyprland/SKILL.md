---
name: fuji-hyprland
description: Change or troubleshoot Hyprland Lua bindings, monitor arrangements, scaling, input, window rules, workspaces and startup hooks.
---

# Change compositor behavior

1. Check `hyprctl version` on the intended compositor and match its Lua API.
   Inspect only the relevant output from `hyprctl binds`, `hyprctl monitors`,
   `hyprctl devices` or `hyprctl clients`. Do not assume a particular
   connector, keyboard or instance. An absent SSH display is inconclusive.
2. Follow [module order](../../../fuji/config/hypr/hyprland.lua) and the
   [ownership guide](../../../fuji/docs/development.md#shortcuts-and-hyprland).
   Shared defaults belong in Core, personal rules in [apps.lua](../../../workstation/config/hypr/apps.lua),
   Kipp settings behind its hostname condition, local overrides last.
3. For a failed binding, test its underlying action separately. Check modifier
   and key collisions across layers. For Core update the [shortcut reference](../../../fuji/shell/panels/settings/shortcuts.c)
   and user guide. Keep development-only actions conditional. For startup,
   distinguish [compositor hooks](../../../fuji/config/hypr/modules/autostart.lua)
   from units started by the graphical session; avoid duplicate commands.
4. Syntax-check each edited file separately with `luac -p` when available.
   Linked files can trigger a live reload. Keep a working output and recovery
   path for display changes. After reload check `hyprctl configerrors`, the
   effective binding or monitor state, and the original interaction. Check
   login-only behavior in a fresh test session. Report runtime checks skipped
   if the compositor is inaccessible.
