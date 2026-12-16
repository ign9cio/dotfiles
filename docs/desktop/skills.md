# Ask OpenCode for help

Describe what you want to do in your own words. OpenCode can choose a skill
from the request, or you can include a name like `@monitor-setup`. Say
“show me how” for instructions, “check only” for a diagnosis, or “fix it”
to ask for a change. Mention the computer if it isn't the one you're using.

## Desktop and hardware

| Try asking | Skill |
| --- | --- |
| Firefox is running but I can't see it. Where did it go? | [fuji-guide](../../config/opencode/skills/fuji-guide/SKILL.md) |
| Make the bar less crowded and the text bigger on this computer. | [desktop-customize](../../config/opencode/skills/desktop-customize/SKILL.md) |
| My bar disappeared after an update. Can you bring it back without logging me out? | [desktop-recovery](../../config/opencode/skills/desktop-recovery/SKILL.md) |
| Keep my external screen working with the lid closed but sleep when undocked. | [monitor-setup](../../config/opencode/skills/monitor-setup/SKILL.md) |
| My headphones work but nobody can hear me in Discord. | [device-help](../../config/opencode/skills/device-help/SKILL.md) |
| Wi-Fi says connected but websites won't open. | [connectivity-help](../../config/opencode/skills/connectivity-help/SKILL.md) |

For monitors, describe the physical arrangement, where you want apps to open
and what should happen when you unplug a cable, close the lid or reopen it.
You don't need to know the connector names. The skill checks
[layout](../../config/opencode/skills/monitor-setup/references/layout.md) and
[sleep policy](../../config/opencode/skills/monitor-setup/references/lid.md)
separately. A person at the laptop should confirm the physical transitions.

## Apps, maintenance and other computers

Use [`@dotfiles-config`](../../config/opencode/skills/dotfiles-config/SKILL.md)
from any project to change a managed setting. For example:

- “Increase Kitty's text by one point without changing the desktop font.”
- “My Neovim shortcut works in Kitty but not inside Zellij. Fix it.”
- “Add a project folder to my Zsh picker on this computer only.”
- “Make Super+E open my home folder on all my desktops.”

The skill traces the active configuration and checks whether the change
belongs in a shared default, a host override or a local preference. It covers
[terminal tools](../../config/opencode/skills/dotfiles-config/references/terminal.md),
[Neovim](../../config/opencode/skills/dotfiles-config/references/editor.md),
[desktop apps](../../config/opencode/skills/dotfiles-config/references/desktop.md)
and [services and installer defaults](../../config/opencode/skills/dotfiles-config/references/services.md).

| Try asking | Skill |
| --- | --- |
| Install a PDF reader and make it the default. | [app-manager](../../config/opencode/skills/app-manager/SKILL.md) |
| My laptop got slow yesterday. What changed? Check only. | [system-health](../../config/opencode/skills/system-health/SKILL.md) |
| What's taking up disk space? Show me what I can reclaim before deleting anything. | [system-maintenance](../../config/opencode/skills/system-maintenance/SKILL.md) |
| Update my dotfiles on Tars. Preserve my local display settings. | [sync-setup](../../config/opencode/skills/sync-setup/SKILL.md) |
| Is Kipp online? Send this PDF there. | [remote-assist](../../config/opencode/skills/remote-assist/SKILL.md) |
| Why does sound work on Kipp but not on Tars? | [machine-compare](../../config/opencode/skills/machine-compare/SKILL.md) |

The [health summary](../../config/opencode/skills/system-health/scripts/summary.sh)
reads local hardware, resource, package and service information. It doesn't
contact other machines. Run it yourself as your regular user:

```sh
bash "${XDG_CONFIG_HOME:-$HOME/.config}/opencode/skills/system-health/scripts/summary.sh"
```

`loaded active` is a running or activated unit, not proof the app works.
`not-found inactive` may be normal on a headless machine. A failed count
includes units outside the short list shown. The report is a snapshot, not
a background monitor.

## Accounts and private services

Use [`@ssh-agent-key` or `@github-setup`](../services/ssh.md) for Git access,
[`@tailscale-preview`](../services/opencode.md#project-preview-skill) for a
temporary project preview, and [`@tailscale-routes`](../services/tailscale.md)
for persistent private HTTPS routes.

Both profiles link the [global skills](../../config/opencode/skills) under
`~/.config/opencode/skills` (or your XDG config root). A linked directory
picks up new skills after updating the checkout. An existing real directory
gets individual links during installation. These everyday skills work outside
the repository; [repository skills](../../.agents/README.md) cover development
and testing inside it.
