---
name: fuji-settings
description: Implement or debug the Fuji Settings app, including Overview, page registration, device controls, preference storage, preview, reset and keyboard navigation.
---

# Extend Settings

1. Find the ID and owner in the [page map](../../../docs/development/fuji.md#settings).
   Reproduce with `fuji settings PAGE` in a test session. For a new UI,
   get a mockup selected before coding. For new controls on existing pages
   follow the nearest control's layout, accessibility and interaction.
2. For a [new page](../../../docs/development/fuji.md#add-a-page), keep enum,
   registry, builder, hint, build stem, CLI allowlist and tests aligned.
   Check [window initialization](../../../fuji/src/panels/settings/settings.c)
   before referencing lazy widgets. Share hardware state with Overview.
3. Identify the authoritative value. For a system property subscribe to its
   service and reflect the confirmed state, including unavailable and denied
   states. For an [integer preference](../../../docs/development/fuji.md#add-a-preference)
   match fallback and range at the control and consumer. Extend the existing
   watcher. Surface save failures via `page_status`. Paths and fonts have
   [separate stores](../../../docs/development/architecture.md#state-and-events).
4. Verify defaults in a disposable home, then change one value. Check both
   its persisted representation and the actual consumer. Reopen, restart the
   consumer and reset. Cancelled previews must leave applied state intact.
   For typography follow [fuji-appearance](../fuji-appearance/SKILL.md).
5. Run `make -C fuji OUT="$(mktemp -d)" check-panels check-portal`, update [panel coverage](../../../fuji/tests/panels.py)
   and [user controls](../../../docs/desktop/overview.md#system-controls).
   Exercise search, Tab order, Enter, Escape, compact geometry and 120% scale.
