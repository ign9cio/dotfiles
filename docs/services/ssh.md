# SSH agent

Activation enables only the **user** `ssh-agent.service`. Shell configuration uses
its runtime socket if present and otherwise preserves an existing `SSH_AUTH_SOCK`.
Add the keys you want in an interactive terminal:

```bash
SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/your-key
```

`ssh-add.service` is available but is not enabled automatically. It uses OpenSSH's
standard default key names, not a fixed username or `~/.ssh/github`. Custom names
and passphrase prompts are best handled by interactive `ssh-add`.
