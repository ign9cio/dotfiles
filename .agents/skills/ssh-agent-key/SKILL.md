---
name: ssh-agent-key
description: Add an existing SSH private key to the dotfiles SSH agent, or create and load a new key after confirming its name, location, and passphrase preference with the user.
---

# Add a key to the SSH agent

Work on the intended host as the user who owns the key. On a remote or
shared OpenCode session, confirm the host and account if unclear. Use the
dotfiles agent socket, even when the session has an unrelated or forwarded
`SSH_AUTH_SOCK`. Check `systemctl --user is-active ssh-agent.service` first.
Repeat the export in every new shell that runs `ssh-add` or SSH:

```bash
export SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket"
ssh-add -l
```

An empty agent is ready. If the service is inactive or the socket is unavailable, check
`systemctl --user status ssh-agent.service` and start the installed unit with
`systemctl --user start ssh-agent.service` if inactive. Do not restart a
running agent, start a second agent, or use `sudo`. If OpenSSH or the user
unit is missing, report the prerequisite. After starting the unit, recheck
the socket with `ssh-add -l`. Stop if the service agent remains unreachable.

## Existing key

Ask for the filename under `~/.ssh` or the full path if missing. Resolve
it to an absolute path on that host. Check that it is a readable file
with private permissions, without displaying its contents. If they
gave a `.pub` path, ask for the corresponding private key path. If the path
is missing or unusable, ask for a correction rather than generating a replacement.
Load only the confirmed key with `ssh-add -- "$key"`. Use the interactive
procedure below if OpenSSH prompts for a passphrase.

## New key

Ask whether to create a key or load an existing one if unclear. Before
generating anything, confirm the filename and directory, the
intended use (for a public-key comment), and whether to protect it with a
passphrase. Recommend Ed25519, a descriptive filename such as `id_ed25519_work`
under `~/.ssh`, and a passphrase entered locally. Use a different key type only
if the destination requires it. Keep the key outside any Git checkout or
shared directory. Never ask the user to send a passphrase in chat.

Once confirmed, resolve the destination. Create missing directories with
private permissions. Check both `"$key"` and `"$key.pub"` for existing files
or symlinks; if either exists, ask for another name. Use `umask 077` and
`ssh-keygen -t ed25519 -f "$key" -C "$comment"`. Never approve an overwrite
prompt. Use `-N ''` only if the user explicitly chose no passphrase, then
load the new private key with `ssh-add -- "$key"`.

## Passphrases and verification

Use a user-facing terminal on the intended host for any passphrase prompt.
If you cannot provide one, give the exact, safely quoted commands for the
user to run there, including the socket assignment above for `ssh-add`.
Do not pass passphrases as arguments, environment variables, or tool input.
After the user finishes, run `ssh-add -l` on the same socket and verify the
target fingerprint. Compare it with `ssh-keygen -lf "$key.pub"` if the matching
public key is available. Do not report a key as loaded until verified.

Report the key path and fingerprint. Share only the `.pub` file if asked.
Never display, copy, commit, or upload the private key. Loading a key does
not authorize it on a server or register it with a Git hosting provider.
