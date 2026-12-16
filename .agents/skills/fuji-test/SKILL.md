---
name: fuji-test
description: Choose and run Fuji and Workstation regression checks, isolated graphical tests, screenshots, package smoke tests and QEMU installation verification.
---

# Verify the changed path

1. Map the change and its consumers to the [test matrix](../../../fuji/docs/testing.md).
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
4. For runtime paths or packaging run [archive verification](../../../fuji/docs/testing.md#package-and-vm).
   For installed services use [check-base](../../../fuji/lab/README.md#test-the-packaged-desktop).
   For image or first-boot changes use [check-iso](../../../fuji/lab/README.md#test-the-installation-medium)
   with the exact image under test. Check host KVM, OVMF, VirGL and disk
   requirements first. Verify the protected disk, disk-only reboot and login.
5. For media helper edits run `make check-media` with simulated drives.
   Physical USB writes are never a regression-test prerequisite. Distinguish
   simulated tests, byte verification, VM boot and physical boot in reports.
6. Report commands, passed/failed/skipped cases, first useful error and
   artifact paths. Explain missing prerequisites rather than counting an
   unavailable display, build host or VM as a pass.
