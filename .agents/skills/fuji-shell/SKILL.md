---
name: fuji-shell
description: Implement or debug native C and GTK clients, panels, bar modules, notifications, clipboard, launcher, overlays, portals and shared shell code.
---

# Change a native client

1. Locate the binary, unit and source in the [client index](../../../fuji/shell/README.md#client-index).
   Follow [panel or client registration](../../../fuji/docs/development.md#add-a-panel-or-client).
   Prefer an existing process for a new window. Justify independent lifetime
   or a separate bus owner before adding another resident service.
2. For a new interface, present distinct mockups and wait for selection.
   Reuse [GTK helpers](../../../fuji/shell/lib/ui.c), theme callbacks, keyboard
   navigation and rectangular styling. Keep dedicated glyph faces explicit.
3. Trace the action from [CLI](../../../fuji/shell/fuji.c) to the receiver.
   Match action names, GVariant types, service names and activation files.
   For a portal change check [advertisement and routing](../../../fuji/shell/README.md#desktop-portals)
   and complete or cancel each request exactly once.
4. Use event sources rather than periodic queries. Document who owns each
   subscription, async result, GObject and borrowed string. Release handlers
   on destruction; suspend expensive sampling while hidden. Exercise service
   disappearance and reopen while an async request is pending.
5. Update [build inputs](../../../fuji/shell/Makefile), then account for
   [packaged resources](../fuji-package/SKILL.md). Run `make check-shell`
   and `make check-gui` where applicable. Check repeated open/close, focus,
   Escape, theme changes and idle resource use. Apply via [fuji-session](../fuji-session/SKILL.md)
   only when a live update is requested.
