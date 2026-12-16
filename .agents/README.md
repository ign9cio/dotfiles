# Fuji and Workstation skills

Start with the closest match. Read its `SKILL.md` and only the references
needed for the task. Run commands from the repository root. These are
repository workflows; the desktop and personal installers do not install them.

| Request | Skill |
| --- | --- |
| Explain startup or trace a feature to its owner | [fuji-desktop](skills/fuji-desktop/SKILL.md) |
| Investigate a failure or check desktop health | [fuji-doctor](skills/fuji-doctor/SKILL.md) |
| Apply changes, recover or restart one client | [fuji-session](skills/fuji-session/SKILL.md) |
| Change a native client, panel, D-Bus action or shared component | [fuji-shell](skills/fuji-shell/SKILL.md) |
| Add a Settings page, preference or system control | [fuji-settings](skills/fuji-settings/SKILL.md) |
| Design a theme or adjust artwork, CSS and typography | [fuji-appearance](skills/fuji-appearance/SKILL.md) |
| Change shortcuts, monitors, input, windows or session hooks | [fuji-hyprland](skills/fuji-hyprland/SKILL.md) |
| Ship a Core dependency, default, link or Pacman package | [fuji-package](skills/fuji-package/SKILL.md) |
| Change the live installer or build a boot image | [fuji-iso](skills/fuji-iso/SKILL.md) |
| Write, verify, eject or restore a physical USB drive | [fuji-usb](skills/fuji-usb/SKILL.md) |
| Choose regression checks, exercise a graphical session or boot a VM | [fuji-test](skills/fuji-test/SKILL.md) |
| Change personal tools, services and host-specific configuration | [workstation](skills/workstation/SKILL.md) |

For example, if a shortcut fails, start with `fuji-doctor`. If the CLI works
but the binding is missing, follow `fuji-hyprland`. If the command reaches a
crashing client, follow `fuji-shell` and test the affected path.

Keep project facts in the [task map and guides](../AGENTS.md). When adding a
workflow, include the task and its boundaries in the description, link its
inputs and explain what confirms success. Exercise helpers with disposable
inputs and verify that the instructions lead to the intended outcome.
