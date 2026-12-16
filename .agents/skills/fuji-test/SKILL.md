---
name: fuji-test
description: Choose and run Fuji and Workstation regression checks, isolated graphical tests, screenshots, installer checks and QEMU verification.
---

# Verify the changed path

1. Map the change and its consumers to the [test matrix](../../../docs/testing.md).
   Include moved assets and both modes of deployed links. Start with the
   narrowest check that can catch the reported failure. Reproduce a bug
   before editing when feasible. `make check` covers the local baseline.
2. For C edits use `make check-shell` with a new external `CHECK_DIR` for
   clean builds. For a header or build-rule change verify incremental
   dependencies too. Keep `fuji build` out of test runs.
3. Run `make check-gui` under an isolated graphical session. Use temporary
   HOME and XDG config, state, data and cache, a private session bus and
   disposable compositor for interactive tests. Confirm their identity
   before sending input or taking screenshots. Compare the same geometry,
   theme and scale before/after; save relevant images outside Git.
4. For installer and runtime paths run the [VM lab](../../../lab/README.md#test-the-installer)
   with an explicit tracked archive. Test full and headless profiles on
   separate overlays, including reruns, login and service health.
5. Report commands, passed/failed/skipped cases, first useful error and
   artifact paths. Explain missing prerequisites rather than counting an
   unavailable display, build host or VM as a pass.
