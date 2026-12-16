# SSH agent

Both profiles install OpenSSH and link the user units. Start the agent and
enable it for future logins:

```sh
./install --service ssh-agent --activate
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
