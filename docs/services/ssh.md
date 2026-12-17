# SSH agent

Both profiles configure the agent, which requires an existing OpenSSH
installation. If setup reports `ssh-agent` as pending, install OpenSSH with
`sudo pacman -Syu openssh` and rerun the same profile. Check the agent with:

```sh
systemctl --user status ssh-agent.service
```

Zsh uses the agent's socket when available and otherwise preserves
`SSH_AUTH_SOCK`. Use that socket for every agent command:

```bash
export SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket"
```

## Load a key now

Add an existing key to the running agent in an interactive terminal:

```bash
ssh-add ~/.ssh/your-key
```

Keys in the agent are held in memory only and disappear when
`ssh-agent.service` restarts. Loading a key is not enough to make it survive a
reboot or a dropped agent connection.

## Load keys automatically at login

The installer links `ssh-add.service` for both profiles but does not enable it.
With no overrides, the unit runs `ssh-add` without arguments, which loads
OpenSSH's standard default key names (for example `~/.ssh/id_ed25519`) when the
agent starts:

```bash
systemctl --user enable --now ssh-add.service
```

Do not put passphrase-protected keys in this non-interactive service: it runs
without a terminal and cannot enter a passphrase unless an askpass mechanism is
configured separately. Load those interactively with `ssh-add` after login.

### Custom key names

Keys with custom filenames under `~/.ssh/` are ignored by the stock unit. Add
a user drop-in under `~/.config/systemd/user/ssh-add.service.d/` that replaces
`ExecStart` and names each key explicitly. Once a drop-in overrides
`ExecStart`, list every key to load there, including standard default names;
the stock no-argument command no longer runs. Use `%h` for the home directory
and keep the empty `ExecStart=` line; it clears the stock command before the
replacement runs:

```ini
[Service]
ExecStart=
ExecStart=/usr/bin/ssh-add %h/.ssh/your-key
```

Use one drop-in that sets `ExecStart=`; for example
`~/.config/systemd/user/ssh-add.service.d/10-keys.conf`. If a drop-in already
configures this agent, edit that file instead of adding a second one, because a
later drop-in's `ExecStart=` reset replaces the earlier command. For multiple
custom keys, add one `ExecStart=/usr/bin/ssh-add ...` line per key to that same
drop-in; `ssh-add.service` is a `oneshot` unit and runs each command in order.

```bash
chmod 700 ~/.config/systemd/user/ssh-add.service.d
chmod 600 ~/.config/systemd/user/ssh-add.service.d/10-keys.conf
systemctl --user daemon-reload
systemctl --user enable --now ssh-add.service
```

Verify that the unit is enabled, its last run succeeded, and the expected
fingerprint is present in the agent. A successful `oneshot` unit is
`inactive (dead)` after running; check `Result` and `ExecMainStatus` instead:

```bash
systemctl --user is-enabled ssh-add.service
systemctl --user show ssh-add.service -p Result -p ExecMainStatus
ssh-add -l
ssh-keygen -lf ~/.ssh/your-key.pub
```

The drop-in is machine-local and stays outside the checkout. Do not restart a
running `ssh-agent.service` merely to test a key; the enabled unit runs on the
next login. Use `systemctl --user start ssh-add.service` to load a changed
drop-in now.

## Skills

The repository’s [`@ssh-agent-key` skill](../../.agents/skills/ssh-agent-key/SKILL.md)
loads or creates the selected key, configures persistent loading with
`ssh-add.service` (including the custom-name drop-in when needed), and verifies
both the agent fingerprint and the service result. If you omit the key path, it
asks where to create the key, what to name it, and whether to protect it with a
passphrase.

Use [`@github-setup`](../../.agents/skills/github-setup/SKILL.md) to
configure the Git commit name and email, register the selected public key
with the intended GitHub account using GitHub CLI (`gh`, installed by both
profiles), and verify SSH access through the managed agent.
