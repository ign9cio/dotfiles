# Workstation services

Both profiles install these dependencies and prepare the units. Use `--activate`
to enable them. See [profiles](profiles.md) for targeted activation and
[OpenCode](opencode.md) for Tailscale sign-in and server setup.

## Docker

Activation enables the **system** Docker service and adds the actual invoking user
(`id -un`, not a hardcoded name or `$USER`) to the Docker group. That group gives
root-equivalent privileges. Log out and back in to use the new membership.
No Docker group changes are made during preparation alone.

## SSH agent

Activation enables only the **user** `ssh-agent.service`. Shell configuration uses
its runtime socket if present and otherwise preserves an existing `SSH_AUTH_SOCK`.
Add the keys you want in an interactive terminal:

```bash
SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/your-key
```

`ssh-add.service` is available but is not enabled automatically. It uses OpenSSH's
standard default key names, not a fixed username or `~/.ssh/github`. Custom names
and passphrase prompts are best handled by interactive `ssh-add`.
