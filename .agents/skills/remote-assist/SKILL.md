---
name: remote-assist
description: Check which personal machines are online, establish authorized access over existing Tailscale SSH or transfer selected files between the user's devices.
---

# Help on the right computer

1. Use `tailscale status` for the user's own devices. For a list, filter
   `tailscale status --json` to relevant host names, OS and online flags.
   Do not expose addresses or unrelated peers. Online does not guarantee SSH
   or a graphical session. Ask which device if names conflict after a rename.
2. Probe with `tailscale ssh user@device 'uname -n; id -un'` using the
   confirmed account. Tailscale may require browser approval on any connection.
   Show the SSH verification URL privately and keep the probe open while the
   user checks the destination and signs into the Tailscale console on the
   initiating device. Never ask for credentials or MFA codes. Wait for a
   matching host and account before proceeding. If denied, stop and check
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
5. Follow the cleanup rules below on every host, including after failure.

## Leave the target clean

- Record relevant starting state and track your changes per host. Stream
  scripts over stdin. If files are necessary, use a private `mktemp -d`
  directory, record its path and arrange cleanup on exit. Track temporary
  processes and tunnels by identity.
- Prefer installed tools. For missing helpers, preview the native package
  manager transaction and ask **skip, install and keep, or install and remove
  after use?** Explain any upgrades or service changes. Record actual additions,
  including dependencies. Ask if retention remains undecided.
- Before approved removal, check reverse dependencies and preview the removal.
  Remove only unused additions from this task. Never run blanket autoremove,
  purge shared caches, erase logs or touch pre-existing packages or user edits.
- Stop only your temporary jobs, close your tunnels, remove scratch files
  and restore temporary settings. Preserve requested outputs. Verify against
  the starting state. After a disconnect recheck identity before cleanup.
  Report what remains and how to finish if access is lost.

## Send a file

Confirm exact source, destination, account and intended filename. For devices
supporting Taildrop, check `tailscale file cp --help` and send just the chosen
file with `tailscale file cp "$file" "$device:"`. Use the receiver's normal
download flow. `tailscale file get` can collect other pending transfers;
check with the recipient before using it. Avoid overwriting files. Verify
receipt by size or checksum where possible. Distinguish sent from received.
Do not publish a Serve endpoint to transfer a file.
