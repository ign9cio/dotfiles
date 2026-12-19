---
name: machine-compare
description: Explain why something works on one of the user's machines but not another. Compare relevant hardware, dotfiles, packages, services and live behavior without copying machine-specific settings.
---

# Compare two machines

1. Identify the working and affected hosts, accounts and exact action.
   For remote access and cleanup follow `remote-assist` on each host.
   Pause for the user's Tailscale browser sign-in when prompted.
   Confirm each host with `uname -n`
   rather than trusting a stale tailnet name. Check whether each is desktop,
   headless or WSL. Do not assume the working computer is the desired template.
2. Use the same checks on both. For a broad comparison load `system-health`
   and run its `scripts/summary.sh` on each host as the owner. If versions
   differ use the same reviewed script via `bash -s` over the authorized
   connection. Compare rows by label, allowing multiple GPUs and controllers.
   Missing rows mean not observed, not necessarily absent hardware.
3. Narrow by symptom. Compare `pacman -Q` for relevant packages only, the
   running kernel and bound driver, active vs merely enabled services, effective
   preferences and the linked checkout revision. For Fuji compare the actual
   process executable with the published binary (`/proc/PID/exe` and
   `~/.local/lib/fuji/CLIENT` via `test -ef`); a matching Git revision does
   not imply matching builds. For display differences use `monitor-setup`.
4. Give a small table: fact | working host | affected host | why it matters.
   Separate expected differences, likely causes and missing evidence. Propose
   one discriminating test. When asked to fix, change only the affected host
   and retest the same action. Never copy home directories, hardware rules,
   credentials, device IDs or account state to make the rows match.
5. Keep comparisons read-only. Stream checks without installing tools or
   leaving reports behind. After a requested fix, verify cleanup on each host
   and confirm the user's keep/remove choice for any new helper packages.
