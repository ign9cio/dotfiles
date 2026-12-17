# SSH agent

Both profiles configure the agent, which requires an existing OpenSSH
installation. If setup reports `ssh-agent` as pending, install OpenSSH with
`sudo pacman -Syu openssh` and rerun the same profile. Check the agent with:

```sh
systemctl --user status ssh-agent.service
```

Zsh uses the agent's socket when available and otherwise preserves `SSH_AUTH_SOCK`.
Add the keys you want in an interactive terminal:

```bash
SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/your-key
```

The bundled [`@ssh-agent-key` skill](../../config/opencode/skills/ssh-agent-key/SKILL.md)
can load a key by path. If you omit the path, it asks where to create the
key, what to name it, and whether to protect it with a passphrase.
Use [`@github-setup`](../../config/opencode/skills/github-setup/SKILL.md) to
configure the Git commit name and email, register the selected public key
with the intended GitHub account using GitHub CLI (`gh`, installed by both
profiles), and verify SSH access through the managed agent.

`ssh-add.service` is available but is not enabled automatically. It uses OpenSSH's
standard default key names. Custom names
and passphrase prompts are best handled by interactive `ssh-add`.
