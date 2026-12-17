---
name: ssh-agent-key
description: Add or create an SSH private key, load it into the dotfiles SSH agent, and persist it across agent restarts with ssh-add.service after confirming its name, location, and passphrase preference with the user.
---

# Add a key to the SSH agent

Work on the intended host as the user who owns the key. On a remote or
shared OpenCode session, confirm the host and account if unclear. Use the
dotfiles agent socket, even when the session has an unrelated or forwarded
`SSH_AUTH_SOCK`. Check `systemctl --user is-active ssh-agent.service` first.
Repeat the export in every new shell that runs `ssh-add`, `ssh-add.service`
commands, or SSH:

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

## Persist across agent restarts

Keys loaded with `ssh-add` live only in the running agent. Do not treat a key
as fully added until its login-time loading is configured and verified.

1. If the user chose a passphrase, do not add the key to `ssh-add.service`: the
   service starts without a terminal. Leave interactive `ssh-add` as the loading
   method and explicitly report that the key will not load automatically.
2. For a key without a passphrase, configure `ssh-add.service` (the installer
   links it but does not enable it). With no overrides, it runs
   `/usr/bin/ssh-add` with no arguments, which loads OpenSSH's standard default
   key names (`id_rsa`, `id_ecdsa`, `id_ed25519`, and their `_sk` variants).
   - **Standard default filename under `~/.ssh/`:** no drop-in is needed if no
     drop-in already overrides `ExecStart`. If one exists, it replaces the stock
     no-argument command, so add this key's line there too.
   - **Custom filename or path** (not one of OpenSSH's default names): inspect
     `~/.config/systemd/user/ssh-add.service.d/` first. If a drop-in there
     already sets `ExecStart=`, update that file; a later drop-in's `ExecStart=`
     reset replaces earlier commands. Otherwise create
     `~/.config/systemd/user/ssh-add.service.d/10-keys.conf`. Keep the empty
     `ExecStart=` reset and one `ExecStart=/usr/bin/ssh-add ...` line per key
     (`ssh-add.service` is `oneshot` and runs each command in order):

     ```ini
     [Service]
     ExecStart=
     ExecStart=/usr/bin/ssh-add %h/.ssh/<key-name>
     ```

     Use `%h` for paths under the home directory; use an absolute path
     otherwise. Do not duplicate an existing key line. Create the drop-in
     directory with mode `700` and the file with mode `600`. The drop-in is
     machine-local and stays outside the checkout; preserve existing keys and
     drop-ins.
3. Apply the unit configuration and enable login-time loading:

   ```bash
   systemctl --user daemon-reload
   systemctl --user enable --now ssh-add.service
   ```

   If the unit is masked or blocked by host policy, report that instead of
   overriding it, and tell the user the key remains interactive-only.
4. Verify persistence as well as the current agent:

   ```bash
   systemctl --user is-enabled ssh-add.service
   systemctl --user show ssh-add.service -p Result -p ExecMainStatus
   ssh-add -l
   ssh-keygen -lf "$key.pub"
   ```

   Require `enabled`, `Result=success`, `ExecMainStatus=0`, and the expected
   fingerprint in `ssh-add -l`. The unit is `inactive (dead)` after a successful
   `oneshot` run; that is normal. If it failed, inspect
   `journalctl --user -u ssh-add.service -n 20 --no-pager` and fix the drop-in
   rather than reporting success. Do not restart a running agent to test it.

## Passphrases and verification

Use a user-facing terminal on the intended host for any passphrase prompt.
If you cannot provide one, give the exact, safely quoted commands for the
user to run there, including the socket assignment above for `ssh-add`.
Do not pass passphrases as arguments, environment variables, or tool input.
After the user finishes, run `ssh-add -l` on the same socket and verify the
target fingerprint. Compare it with `ssh-keygen -lf "$key.pub"` if the matching
public key is available. Do not report a key as loaded until verified.

Report the key path and fingerprint, and say whether it is configured through
`ssh-add.service` for login-time loading or interactive-only. Share only the
`.pub` file if asked. Never display, copy, commit, or upload the private key.
Loading a key does not authorize it on a server or register it with a Git
hosting provider.
