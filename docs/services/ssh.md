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

`ssh-add.service` is available but is not enabled automatically. It uses OpenSSH's
standard default key names. Custom names
and passphrase prompts are best handled by interactive `ssh-add`.
