---
name: tailscale-ssh
description: Connect to another machine over Tailscale SSH, handle browser sign-in, run remote commands and clean up temporary files, processes and packages. Use throughout remote work, including comparisons and troubleshooting.
---

# Work over Tailscale SSH

Leave only the requested result and changes the user agreed to keep.
Apply these rules separately to every host, including on failure or cancellation.

## Connect and verify

1. Confirm the intended device, remote account and task. Check `tailscale status`
   locally; disclose only relevant peers. Resolve ambiguous names with the user.
   An online device may still deny SSH. Use the existing authorized account.
2. Start with a read-only probe, replacing `user@device` with the confirmed target:

   ```sh
   tailscale ssh user@device 'uname -n; id -un'
   ```

3. **If SSH asks for verification**, tell the user which connection is waiting.
   Tailscale check mode can require browser sign-in again, even on every connection.
   Show the user the Tailscale verification URL from the SSH prompt privately.
   Ask them to open it on the initiating device, verify the target in the
   Tailscale console and complete sign-in and any MFA themselves. Keep the
   connection pending while they approve. Never request passwords, codes or
   cookies, save the link in files, or approve on their behalf.
4. Wait for the probe to succeed and check both values before making changes.
   If it expired, start a fresh probe with the user. On cancellation, denial or
   a mismatch, stop. Never bypass policy, switch to root, change SSH settings
   or disable verification. Preserve the access path and the running agent.

## Keep changes contained

- Record the starting state of affected files, Git changes, packages, services
  and listeners as relevant. On the initiating machine, track exactly what
  you create or change on each host. Never copy secrets into that list.
- Prefer existing tools and read-only checks. Stream reviewed scripts over
  stdin. Quote the heredoc delimiter so paths expand on the target:

  ```sh
  tailscale ssh user@device 'bash -s' <<'REMOTE'
  set -eu
  umask 077
  work=$(mktemp -d /tmp/opencode.XXXXXXXX)
  trap 'rm -rf -- "$work"' EXIT
  trap 'exit 1' HUP INT TERM
  printf 'Scratch directory: %s\n' "$work"
  cd "$work"
  # Run temporary checks here. Keep requested outputs outside this directory.
  REMOTE
  ```

- Use scratch space only when needed. Record its exact path for recovery
  before risky steps. Keep downloads, builds and temporary caches there.
  Avoid persistent shell edits, forwarded credentials and background jobs.
  If a process is essential, record its PID and identity for targeted cleanup.

## Missing dependencies

1. Check what is already installed and whether a built-in tool suffices.
   For a missing helper, identify the target's package manager and preview
   the transaction. Explain the purpose, packages, upgrades and service effects.
   Ask before installing: **Skip, install and keep, or install and remove
   after the task?** Distinguish required runtime packages from temporary tools.
2. Use the native package manager. Have the user handle interactive privilege
   prompts on the target. Record the actual newly installed packages, including
   dependencies, from the transaction. Never assume every change since login
   was yours.
3. If retention is undecided, ask whether to keep or remove the new packages.
   For approved removal, preview it and check reverse dependencies first.
   Remove only confirmed additions no longer needed. Stop if removal affects
   existing software, the requested result or access. Never run blanket
   autoremove, clear shared caches or undo system upgrades.

## Verify before disconnecting

Stop only your own temporary processes, close temporary tunnels, remove your
scratch files and restore temporary settings. Preserve user edits, requested
deliverables, existing sessions, shell history and system logs. Check the
result and compare against the starting state. Verify cleanup on the target;
an exit trap alone is insufficient. If disconnected, reverify host and account
before resuming. If blocked, report exact leftovers and safe cleanup steps.
Report what changed, what was removed, what remains and why.
