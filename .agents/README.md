# Repository skills

Choose one starting skill by the requested result, not by shared keywords.
Read another only for a specific subtask or when evidence changes the
diagnosis. Reuse checks already done. Run commands from the repository root.
Skills under `.agents/skills` stay in the checkout.

## Everyday help

Use the target machine's checkout, even when the request came from another
project. Confirm `uname -n`, the active account and the actual linked files.
Resolve a skill's references relative to its own directory.

| Request | Skill |
| --- | --- |
| Edit [personal Hyprland settings](../config/hypr/), Host or Local overrides, managed apps, shell, editor or installer defaults | [dotfiles-config](skills/dotfiles-config/SKILL.md) |
| Learn the desktop, locate a window or find a file | [fuji-guide](skills/fuji-guide/SKILL.md) |
| Change existing Fuji Appearance or Shell preferences | [desktop-customize](skills/desktop-customize/SKILL.md) |
| Recover a missing panel, bar or broken login | [desktop-recovery](skills/desktop-recovery/SKILL.md) |
| Arrange screens, dock or change lid behavior | [monitor-setup](skills/monitor-setup/SKILL.md) |
| Fix audio, Bluetooth, drivers or peripherals | [device-help](skills/device-help/SKILL.md) |
| Troubleshoot connectivity | [connectivity-help](skills/connectivity-help/SKILL.md) |
| Manage one app, file association, local development stack or service | [app-manager](skills/app-manager/SKILL.md) |
| Check health, battery drain, performance or recent changes | [system-health](skills/system-health/SKILL.md) |
| Update Arch, reclaim storage or back up files | [system-maintenance](skills/system-maintenance/SKILL.md) |
| Set up or update the dotfiles on a machine | [sync-setup](skills/sync-setup/SKILL.md) |
| Help on another computer or send a file | [remote-assist](skills/remote-assist/SKILL.md) |
| Compare two installations | [machine-compare](skills/machine-compare/SKILL.md) |
| Configure Git identity and register a key with GitHub | [github-setup](skills/github-setup/SKILL.md) |
| Create or load a key into the managed SSH agent | [ssh-agent-key](skills/ssh-agent-key/SKILL.md) |
| Manage persistent private Tailscale HTTPS routes | [tailscale-routes](../config/opencode/skills/tailscale-routes/SKILL.md) |

For how-to questions give the shortest working graphical path or shortcut
in plain language. For requested changes, distinguish session, local, host
and shared scope. Prefer reversible changes, protect active work and remote
access, and flag interruptions before causing them. Test one likely cause
at a time. Verify the original action, explain how to undo the change and
say what still needs a person at the machine to confirm.

## Development and testing

| Request | Skill |
| --- | --- |
| Diagnose Fuji itself without changing state | [fuji-doctor](skills/fuji-doctor/SKILL.md) |
| Build, apply or restart a known Fuji component | [fuji-session](skills/fuji-session/SKILL.md) |
| Change a non-Settings client, D-Bus action or shared component | [fuji-shell](skills/fuji-shell/SKILL.md) |
| Add a Settings page, preference or system control | [fuji-settings](skills/fuji-settings/SKILL.md) |
| Design a theme or adjust artwork, CSS and typography | [fuji-appearance](skills/fuji-appearance/SKILL.md) |
| Develop [Fuji’s Hyprland integration](../fuji/hypr/), shipped shortcuts, panel rules or session hooks | [fuji-hyprland](skills/fuji-hyprland/SKILL.md) |
| Choose regression checks, exercise a graphical session or boot a VM | [fuji-test](skills/fuji-test/SKILL.md) |

For installer and service changes
follow the [configuration guide](../docs/development/configuration.md) and
[installer checks](skills/fuji-test/SKILL.md).

For startup and feature ownership, follow the [architecture guide](../docs/development/architecture.md)
and [client index](../fuji/README.md#client-index).

## When two skills sound relevant

- “What key opens Settings?” → `fuji-guide`. “Rebind it for me” →
  `dotfiles-config`. “Change Fuji’s default Settings shortcut” → `fuji-hyprland`.
  “Ctrl+H only fails in Neovim inside Zellij” → `dotfiles-config`.
- “Put Firefox on workspace 3” → `dotfiles-config`. “Put workspace 3 on
  HDMI” → `monitor-setup`. “My keyboard isn't detected” → `device-help`.
- “Why is the bar missing?” → `fuji-doctor`. “Bring it back” →
  `desktop-recovery`. “Restart the bar after my edit” → `fuji-session`.
- “Update Firefox” → `app-manager`. “Update Arch” → `system-maintenance`.
  “Pull my dotfiles” → `sync-setup`. “Include Firefox in future installs”
  → `dotfiles-config`.
- A remote host is context. Use `remote-assist` for access or transfer,
  `machine-compare` for a difference between hosts, and the task's own
  skill for work on a single connected host.

Keep project facts in the [task map and guides](../AGENTS.md). When adding a
workflow, include the task and its boundaries in the description, link its
inputs and explain what confirms success. Exercise helpers with disposable
inputs and verify that the instructions lead to the intended outcome.
