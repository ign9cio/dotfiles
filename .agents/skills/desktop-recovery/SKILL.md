---
name: desktop-recovery
description: Recover missing Fuji panels, bar, launcher, notifications, clipboard, wallpaper, file dialogs or broken login/logout. Interpret desktop error screenshots and restart only the component that failed.
---

# Recover the desktop without losing work

Read the exact symptom, screenshot text, time and last successful action.
Explain it in one sentence. Check `uname -n`, the affected session and
`systemctl --user is-active fuji-session.target`. Missing display variables
over SSH are not proof of a crash. For a blank screen, suggest an alternate
TTY or an existing remote connection; never start a second compositor.

1. In the linked checkout consult `fuji/README.md` and
   `.agents/skills/fuji-doctor/references/symptoms.md`. Run `fuji session status`.
   For a broad graphical failure, `python3 fuji/scripts/doctor` if available.
2. Trace shortcut → CLI → service → underlying device. For example, if
   `fuji settings` works but its key does not, inspect bindings. Settings,
   Observatory and calendar share `fuji-panels`; the bar is `fuji-bar`.
   For missing notifications check Do Not Disturb and fullscreen first.
   Check `journalctl --user -b -u UNIT -n 40 --no-pager` for the relevant unit.
   A portal can be idle until a request; never replace it mid-dialog.
3. For login or logout, compare the selected session, Hyprland errors,
   graphical target and **actual** greeter journal in timestamp order.
   Check the previous boot with `journalctl --list-boots` if appropriate.
   A greeter exiting after session teardown is different from a shell crash.
   Never restart the display manager underneath a logged-in user.
4. When fixing, address the first failure. For a stale client verify the
   linked source and installed binary; run `fuji build` only if necessary.
   Stop on build failure. Use `fuji session restart fuji-panels` or the
   specific affected unit. A full `fuji reload` loses clipboard and notification
   history and resets session modes. Don't clear caches or reinstall by default.
5. Check the unit and repeat the exact failed action. If only process health
   can be checked remotely, ask for the remaining visual confirmation.
