---
name: fuji-package
description: Build or troubleshoot fuji-desktop Pacman packages, official Arch dependencies, user setup, offline installs, upgrades and checkout links.
---

# Ship Core independently

1. Classify the change with [shipping a file](../../../fuji/docs/development.md#shipping-a-file).
   Trace [install](../../../fuji/install) → [user setup](../../../fuji/installer/desktop.sh)
   and [package builder](../../../fuji/packaging/build) → [recipe](../../../fuji/packaging/PKGBUILD).
   Use official Arch packages for Core. Personal or AUR tools go to
   [workstation](../workstation/SKILL.md); live-only dependencies go to [fuji-iso](../fuji-iso/SKILL.md).
2. Follow the runtime reader to its destination and back to the allowlist.
   Check executable modes, compiled paths, D-Bus descriptors and transformed
   user units. Keep bundled artwork and pinned Mountain ports available
   offline. For a moved path consider existing users before removing the
   old target. Increment `pkgrel` for a changed release at the same `pkgver`.
3. Compare `./fuji/install --dry-run` and `./fuji/install --dev --dry-run`.
   Run `make check-fuji`; for common helpers also run `make check-workstation`.
   Test repeated setup, backup handling and dev/package transitions in
   disposable homes. Do not activate the host to test preparation.
4. Follow the [archive check](../../../fuji/docs/testing.md#package-and-vm)
   using a fresh output directory outside Git. Inspect `pacman -Qip` and
   `bsdtar -tf` on that exact archive. Check for leaked source, personal
   files, missing resources and build-host paths. Verify real installation
   and offline reactivation with the [VM lab](../../../fuji/lab/README.md#test-the-packaged-desktop).
5. Report version, artifact path, checksum and the evidence for each tested
   mode. Keep host installation separate from a request to build.
