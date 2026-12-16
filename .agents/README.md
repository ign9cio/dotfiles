# Repository skills

Start with the closest match. Read its `SKILL.md` and only the references
needed for the task. Run commands from the repository root. These are
repository workflows; the installer does not install them.

## Everyday help

Use the target machine's checkout, even when the request came from another
project. Confirm `uname -n`, the active account and the actual linked files.
Resolve a skill's references relative to its own directory.

| Request | Skill |
| --- | --- |
| Configure managed apps, shell, editor, shortcuts or defaults | [dotfiles-config](skills/dotfiles-config/SKILL.md) |
| Learn the desktop, locate a window or find a file | [fuji-guide](skills/fuji-guide/SKILL.md) |
| Personalize the desktop | [desktop-customize](skills/desktop-customize/SKILL.md) |
| Recover a missing panel, bar or broken login | [desktop-recovery](skills/desktop-recovery/SKILL.md) |
| Arrange screens, dock or change lid behavior | [monitor-setup](skills/monitor-setup/SKILL.md) |
| Fix audio, Bluetooth, drivers or peripherals | [device-help](skills/device-help/SKILL.md) |
| Troubleshoot connectivity | [connectivity-help](skills/connectivity-help/SKILL.md) |
| Install, remove or troubleshoot apps | [app-manager](skills/app-manager/SKILL.md) |
| Check health, battery drain, performance or recent changes | [system-health](skills/system-health/SKILL.md) |
| Update Arch, reclaim storage or back up files | [system-maintenance](skills/system-maintenance/SKILL.md) |
| Set up or update the dotfiles on a machine | [sync-setup](skills/sync-setup/SKILL.md) |
| Help on another computer or send a file | [remote-assist](skills/remote-assist/SKILL.md) |
| Compare two installations | [machine-compare](skills/machine-compare/SKILL.md) |

For how-to questions give the shortest working graphical path or shortcut
in plain language. For requested changes, distinguish session, local, host
and shared scope. Prefer reversible changes, protect active work and remote
access, and flag interruptions before causing them. Test one likely cause
at a time. Verify the original action, explain how to undo the change and
say what still needs a person at the machine to confirm.

## Development and testing

| Request | Skill |
| --- | --- |
| Investigate a failure or check desktop health | [fuji-doctor](skills/fuji-doctor/SKILL.md) |
| Apply changes, recover or restart one client | [fuji-session](skills/fuji-session/SKILL.md) |
| Change a native client, panel, D-Bus action or shared component | [fuji-shell](skills/fuji-shell/SKILL.md) |
| Add a Settings page, preference or system control | [fuji-settings](skills/fuji-settings/SKILL.md) |
| Design a theme or adjust artwork, CSS and typography | [fuji-appearance](skills/fuji-appearance/SKILL.md) |
| Change shortcuts, monitors, input, windows or session hooks | [fuji-hyprland](skills/fuji-hyprland/SKILL.md) |
| Choose regression checks, exercise a graphical session or boot a VM | [fuji-test](skills/fuji-test/SKILL.md) |

For installer and service changes
follow the [configuration guide](../docs/development/configuration.md) and
[installer checks](skills/fuji-test/SKILL.md).

For startup and feature ownership, follow the [architecture guide](../docs/development/architecture.md)
and [client index](../fuji/README.md#client-index).

For example, if a shortcut fails, start with `fuji-doctor`. If the CLI works
but the binding is missing, follow `fuji-hyprland`. If the command reaches a
crashing client, follow `fuji-shell` and test the affected path.

Keep project facts in the [task map and guides](../AGENTS.md). When adding a
workflow, include the task and its boundaries in the description, link its
inputs and explain what confirms success. Exercise helpers with disposable
inputs and verify that the instructions lead to the intended outcome.
