---
name: fuji-test
description: Run Fuji native and isolated graphical tests, capture screenshots, and verify the installer locally or in QEMU.
---

# Verify the changed path

1. Map the change and its consumers to the [test matrix](../../../docs/development/testing.md).
   Include moved assets and existing symlink targets. Start with the
   narrowest check that can catch the reported failure. Reproduce a bug
   before editing when feasible. Run `python3 -B -m unittest discover -s installer/tests` for installer changes.
2. For C edits use `make -C fuji OUT="$(mktemp -d)" check` with a new external `OUT` for
   clean builds. For a header or build-rule change verify incremental
   dependencies too. Keep `fuji build` out of test runs.
3. Run `make -C fuji OUT="$(mktemp -d)" check-panels check-portal` under an isolated graphical session. Use temporary
   HOME and XDG config, state, data and cache, a private session bus and
   disposable compositor for interactive tests. Confirm their identity
   before sending input or taking screenshots. Compare the same geometry,
   theme and scale before/after; save relevant images outside Git.
4. For installer and runtime path changes, use the [VM lab](../../../installer/lab/README.md#test-the-installer).
   `./installer/lab/run --all` tests `HEAD` on separate overlays. For staged changes,
   pass `--checkout` with an archive of the index.
5. Report commands, passed/failed/skipped cases, first useful error and
   artifact paths. Explain missing prerequisites rather than counting an
   unavailable display, build host or VM as a pass.
