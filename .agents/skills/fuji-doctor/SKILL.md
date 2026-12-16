---
name: fuji-doctor
description: Diagnose broken Fuji desktop behavior, startup, missing UI, device problems, high resource use or stale builds, and perform read-only health checks.
---

# Diagnose before changing state

1. Establish the exact symptom, last working state, host, affected account
   and trigger. A health report is read-only. For a broad check run
   `python3 fuji/tools/doctor` and `make check-links` as the affected user.
   The [inspector](../../../fuji/tools/doctor) avoids running the development
   bootstrap, which can rebuild a missing cache. For one symptom start with
   its [targeted checks](references/symptoms.md).
2. Compare the observed paths with the [installation contract](../../../fuji/docs/architecture.md#path-contract).
   Distinguish an absent manager or display in a remote, headless or test
   shell from failure of the actual graphical session. Never assume the
   current checkout is the one running.
3. Reproduce once if safe. Follow the first failing boundary: input → CLI →
   bus owner → client → underlying system service. Inspect the affected unit
   only, e.g. `journalctl --user -b -u fuji-panels.service -n 40 --no-pager`.
   Use system logs for system units. Summarize relevant errors without
   exposing private paths, notifications, network details or credentials.
4. Explain the evidence and smallest corrective action. When asked to fix,
   change one cause, use [targeted reloads](../fuji-session/SKILL.md), then
   repeat the original interaction. Preserve preferences and histories;
   don't erase caches or reinstall to test a guess.
5. Report observations, cause or remaining hypotheses, action taken and
   verification. State what requires a local session or hardware to confirm.
