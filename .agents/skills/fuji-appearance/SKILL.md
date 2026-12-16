---
name: fuji-appearance
description: Design or troubleshoot Fuji themes, wallpaper crops, Mountain styling, icons, bar art, OSD illustrations and graphical typography.
---

# Design and verify appearance

1. Use the [asset map](../../../fuji/docs/themes.md) to distinguish shell CSS,
   toolkit defaults, personal app styling and the installer. For new UI
   present multiple mockups with keyboard behavior and wait for a choice.
2. For artwork follow the [catalog recipe](../../../fuji/docs/themes.md#add-a-fuji-theme).
   Keep one stable ID per JPEG, attribution, automatic accent and valid scene
   fields. Check both wide and portrait crops. Test a replacement with a warm
   preview cache as well as a fresh home. Preserve legacy saved selections.
3. For fonts follow the [typography recipe](../../../fuji/docs/development.md#change-interface-typography).
   Keep the eight approved choices, icon faces and Kitty's separate fixed
   font. Never write generated preferences through checkout links. Check
   multilingual text, calendar glyphs, scaling limits, preview cancellation,
   applied selection, toolkit copies and reset back to defaults.
4. Capture before/after screenshots at matching geometry in an isolated
   graphical session, outside Git. Inspect wallpaper, focused border, bar,
   launcher, Settings, OSD, notification, clipboard, panels and portal dialogs
   affected by the edit. Test lock styling in a disposable session.
5. Run the [relevant checks](../../../fuji/docs/testing.md). Verify packaged
   assets when shipping new files. Preview [installer artwork](../../../fuji/iso/README.md#try-the-interface)
   independently; `THEME` and the build-time default font must not follow
   per-user desktop preferences.
