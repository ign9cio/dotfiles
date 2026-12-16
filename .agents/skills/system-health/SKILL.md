---
name: system-health
description: Give a read-only computer health report, diagnose slowness, heat or battery drain and trace what changed since the last working boot or update.
---

# Explain how this machine is doing

Use the affected account. For a general check run `bash scripts/summary.sh`
relative to this skill. It prints selected local facts without network access
or privilege escalation. For a single symptom start with its own checks.
Distinguish an unavailable user manager, a headless install and an idle
on-demand service from a failed desktop. Absence of a Bluetooth controller
or battery can be normal. Do not install tools or change settings for a report.
If the failed count is nonzero, check `systemctl --failed` or
`systemctl --user --failed`. Explain the effect of each relevant failure;
don't clear the counters to make a report look clean.

- **Slow:** use `Super+P` during the problem. Compare several samples, not a
  single peak. `vmstat 1 5` if available (skip the first summary), `free -h`,
  `df -h` and `df -i` distinguish CPU saturation, active swapping, storage
  pressure and exhausted inodes. Look at process names and resource use
  without dumping command arguments. Check a suspected service's restart
  count, memory and CPU time deltas. Separate a slow site from a slow machine.
- **Hot or draining:** check `Super+Shift+P`, current power profile, AC state,
  brightness, active workload, temperatures if available and `upower` battery
  energy rate over comparable unplugged intervals. Full vs design capacity
  measures wear, not current consumption. Compare suspend/resume timestamps
  for overnight drain. Avoid waking a sleeping discrete GPU repeatedly.
- **What changed:** establish a time window. Compare `journalctl --list-boots`,
  affected unit events, matching transactions in `/var/log/pacman.log`, running
  vs installed kernel, linked checkout history, local edits and app versions.
  Use the previous boot if available. Dates alone don't prove causation;
  suggest the smallest reversible test that distinguishes the likely causes.
- **Fuji:** for a wider desktop check use `python3 fuji/scripts/doctor` from
  the linked checkout if Python is available. For an actual repair use
  `desktop-recovery`, `device-help` or `system-maintenance`.

Lead with what affects the user now, then evidence, what looks normal, and
one useful next action. Keep raw journals, paths and unrelated data local.
