# Repository skills

Start with the closest match. Read its `SKILL.md` and only the references
needed for the task. Run commands from the repository root. These are
repository workflows; the installer does not install them.

| Request | Skill |
| --- | --- |
| Investigate a failure or check desktop health | [fuji-doctor](skills/fuji-doctor/SKILL.md) |
| Apply changes, recover or restart one client | [fuji-session](skills/fuji-session/SKILL.md) |
| Change a native client, panel, D-Bus action or shared component | [fuji-shell](skills/fuji-shell/SKILL.md) |
| Add a Settings page, preference or system control | [fuji-settings](skills/fuji-settings/SKILL.md) |
| Design a theme or adjust artwork, CSS and typography | [fuji-appearance](skills/fuji-appearance/SKILL.md) |
| Change shortcuts, monitors, input, windows or session hooks | [fuji-hyprland](skills/fuji-hyprland/SKILL.md) |
| Choose regression checks, exercise a graphical session or boot a VM | [fuji-test](skills/fuji-test/SKILL.md) |

For application settings or machine overrides use the bundled
[`dotfiles-config`](../config/opencode/skills/dotfiles-config/SKILL.md) skill.
On a fresh checkout read that file directly. For installer and service changes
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
