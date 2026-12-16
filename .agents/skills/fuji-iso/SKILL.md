---
name: fuji-iso
description: Build or inspect Fuji Core Archiso images, change the GTK or terminal installer and troubleshoot UEFI boot, installation or first login.
---

# Build a traceable Fuji image

1. For installer edits follow the [file map](../../../fuji/iso/README.md#file-map).
   Keep GUI, terminal frontend and shared backend validation in agreement.
   Test disk operations only in disposable guests. For new UI agree on a
   mockup first. Use `make check-iso` and [preview](../../../fuji/iso/README.md#try-the-interface)
   through Review at normal and compact sizes; preview is not installation.
2. For a requested build check x86-64 Arch, `mkarchiso`, build dependencies,
   writable free space, network and privilege availability on the chosen
   builder. Record `git rev-parse HEAD` and `git status --short`. If using
   another host, verify it has the intended revision including requested
   uncommitted changes. Do not silently substitute an existing image.
3. Follow the [build commands](../../../fuji/iso/README.md#build-the-image)
   with unique paths outside Git. Build and [check the package](../fuji-package/SKILL.md)
   as the ordinary user. Compile the installer with a fresh `OUT` and the
   selected `THEME`; pass that binary and package to [build](../../../fuji/iso/build)
   with a nonexistent image output directory. Elevate only the image step.
4. Use the exact output reported by this build. Inspect the ISO label,
   UEFI boot resources and live filesystem. Check the embedded package
   against the input if the filesystem can be extracted. Record image path,
   byte size, `sha256sum`, revision and dirty state, package version/hash,
   theme and build date in a report alongside the artifact. Keep validation
   results tied to its hash. A checksum alone doesn't establish provenance.
5. Run the [UEFI lab](../../../fuji/lab/README.md#test-the-installation-medium)
   for an installation claim. For failures locate the last successful stage,
   inspect `/run/fuji-cage.log` or `/run/fuji-install.log` in the guest and
   preserve relevant evidence. Report skipped checks. Pass the exact image
   and hash to [fuji-usb](../fuji-usb/SKILL.md) only for requested media.
