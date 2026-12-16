---
name: fuji-doctor
description: Investigate Fuji itself read-only. Identify which login step, shell client, build, D-Bus action or desktop integration failed and report evidence.
---

# Diagnose before changing state

1. Establish the exact symptom, last working state, host, affected account
   and trigger. A health report is read-only. For a broad check run
   `python3 fuji/scripts/doctor` as the affected user.
   The [inspector](../../../fuji/scripts/doctor) reads files and queries active
   units without rebuilding or restarting them. For one symptom start with
   its [targeted checks](references/symptoms.md).
2. Compare the observed paths with the [installation contract](../../../docs/development/architecture.md#path-contract).
   Distinguish an absent manager or display in a remote, headless or test
   shell from failure of the actual graphical session. Never assume the
   current checkout is the one running.
3. Reproduce once if safe. Follow the first failing boundary: input → CLI →
   bus owner → client → underlying system service. Inspect the affected unit
   only, e.g. `journalctl --user -b -u fuji-panels.service -n 40 --no-pager`.
   Use system logs for system units. Summarize relevant errors without
   exposing private paths, notifications, network details or credentials.
4. Report observations, cause or remaining hypotheses, the smallest corrective
   action and what needs local confirmation. Stop here for diagnosis. If a
   repair was requested, pass the findings to `desktop-recovery` without
   repeating checks.
