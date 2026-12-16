---
name: desktop-customize
description: Change existing Fuji Appearance and Shell preferences, including installed themes, interface text size, bar visibility, notifications, clipboard, screenshot folder and idle lock.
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

See [Appearance](../../../docs/desktop/appearance.md). If the control does
not exist, distinguish new artwork (`fuji-appearance`) from a new Settings
control (`fuji-settings`). Use `dotfiles-config` for personal compositor rules.
