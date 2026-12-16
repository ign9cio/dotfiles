---
name: desktop-recovery
description: Restore a broken Fuji login or desktop feature such as a missing bar, launcher, panel, wallpaper, notifications, clipboard or file dialog while preserving active work.
---

# Recover the desktop without losing work

Read the exact symptom, screenshot text, time and last successful action.
Explain it in one sentence. Check `uname -n`, the affected session and
`systemctl --user is-active fuji-session.target`. Missing display variables
over SSH are not proof of a crash. For a blank screen, suggest an alternate
TTY or an existing remote connection; never start a second compositor.

1. If the cause is unknown use the [targeted checks](../fuji-doctor/references/symptoms.md)
   or [fuji-doctor](../fuji-doctor/SKILL.md) for a broad failure.
2. If `fuji settings` works but its key does not, check personal overrides
   with `dotfiles-config` before tracing the shipped binding with `fuji-hyprland`.
   Settings, Observatory and calendar share `fuji-panels`; the bar is `fuji-bar`.
   For missing notifications check Do Not Disturb and fullscreen first.
   A portal can be idle until a request; never replace it mid-dialog.
3. For login or logout, compare the selected session, Hyprland errors,
   graphical target and **actual** greeter journal in timestamp order.
   Check the previous boot with `journalctl --list-boots` if appropriate.
   A greeter exiting after session teardown is different from a shell crash.
   Never restart the display manager underneath a logged-in user.
4. Correct only the first failure. If a rebuild or restart is needed, follow
   [fuji-session](../fuji-session/SKILL.md). Avoid losing histories and session
   modes. Don't clear caches or reinstall by default.
5. Check the unit and repeat the exact failed action. If only process health
   can be checked remotely, ask for the remaining visual confirmation.
