---
name: remote-assist
description: Check which personal machines are online, assist on a specific remote host over an existing authorized Tailscale SSH connection, or send selected files between the user's devices.
---

# Help on the right computer

1. Use `tailscale status` for the user's own devices. For a list, filter
   `tailscale status --json` to relevant host names, OS and online flags.
   Do not expose addresses or unrelated peers. Online does not guarantee SSH
   or a graphical session. Ask which device if names conflict after a rename.
2. Use the confirmed account and existing authorized connection, e.g.
   `tailscale ssh user@device 'uname -n; id -un'`. Let the user complete any
   interactive login locally. If access is denied, ask the owner to check
   sign-in, device approval, SSH enablement and tailnet policy. Never work
   around an access decision. Keep local and remote results clearly labeled.
3. Resolve paths and run commands **on the target**. For multiline Bash,
   use a quoted heredoc to `tailscale ssh user@device 'bash -s'` so `$HOME`
   and command substitutions resolve there. Verify the affected account's
   user manager and active session. Missing display variables in SSH do not
   prove the desktop failed. Never drive another person's desktop or open
   authentication dialogs without their knowledge.
4. Use the relevant task skill on that machine. Preserve the connection and
   the running agent; defer disruptive network, login or power operations
   until an alternate access path exists. If administrator input is needed,
   provide the exact command for the user to run on that host. Verify the
   outcome on the target, including any visual check that still needs them.

## Send a file

Confirm exact source, destination, account and intended filename. For devices
supporting Taildrop, check `tailscale file cp --help` and send just the chosen
file with `tailscale file cp "$file" "$device:"`. Use the receiver's normal
download flow. `tailscale file get` can collect other pending transfers;
check with the recipient before using it. Avoid overwriting files. Verify
receipt by size or checksum where possible. Distinguish sent from received.
Do not publish a Serve endpoint to transfer a file.
