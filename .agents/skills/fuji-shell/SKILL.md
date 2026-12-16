---
name: fuji-shell
description: Implement or debug non-Settings Fuji clients, bar modules, notifications, clipboard, launcher, overlays, portals, D-Bus actions and shared C or GTK code.
---

# Change a native client

1. Locate the binary, unit and source in the [client index](../../../fuji/README.md#client-index).
   Follow [panel or client registration](../../../docs/development/fuji.md#add-a-panel-or-client).
   Prefer an existing process for a new window. Justify independent lifetime
   or a separate bus owner before adding another resident service.
2. For a new interface, present distinct mockups and wait for selection.
   Reuse [GTK helpers](../../../fuji/src/lib/ui.c), theme callbacks, keyboard
   navigation and rectangular styling. Keep dedicated glyph faces explicit.
3. Trace the action from [CLI](../../../fuji/src/main.c) to the receiver.
   Match action names, GVariant types, service names and activation files.
   For a portal change check [advertisement and routing](../../../fuji/README.md#desktop-portals)
   and complete or cancel each request exactly once.
4. Use event sources rather than periodic queries. Document who owns each
   subscription, async result, GObject and borrowed string. Release handlers
   on destruction; suspend expensive sampling while hidden. Exercise service
   disappearance and reopen while an async request is pending.
5. Update [build inputs](../../../fuji/Makefile), then account for
   [runtime resources](../../../docs/development/fuji.md#shipping-a-file). Run `make -C fuji OUT="$(mktemp -d)" check`
   and `make -C fuji OUT="$(mktemp -d)" check-panels check-portal` where applicable. Check repeated open/close, focus,
   Escape, theme changes and idle resource use. Apply via [fuji-session](../fuji-session/SKILL.md)
   only when a live update is requested.
