---
name: fuji-usb
description: Prepare, verify, diagnose, eject or restore physical USB installation media for Fuji Core on Linux. Offer a fresh build when no ISO is specified.
---

# Prepare physical installation media

## Choose the source first

For writing or verification, use **only** the exact ISO the user specifies or
the output of a build they authorize for this request. If they do not specify
an image (including “latest”), ask: **“Build a fresh Fuji Core ISO from this
checkout, or would you like to provide an exact ISO path?”** Stop for the
answer. Never search for images, list image directories, use a remembered
path, pick by date or look on other hosts. An invalid path is not permission
to choose a replacement. Drive inspection, eject and restore need no ISO.

For an approved build follow [fuji-iso](../fuji-iso/SKILL.md) and use its
reported output and digest. For an explicitly named remote file, confirm
the transfer destination and compare hashes at both ends. Run the media
helper on the physical USB host, not automatically on the build machine.

## Prepare or verify

1. Read the [media procedure](../../../fuji/iso/README.md#usb-installation-media).
   Use [media](../../../fuji/iso/media) from the repository root. Inspect
   devices with `./fuji/iso/media inspect`. Have the user identify the drive
   by model, size and serial; never infer authorization from one candidate.
2. For a write, run the unprivileged `plan` command with the exact image and
   `DEVICE:SEQ` token. Compare SHA-256 against a trusted value when provided.
   A newly computed hash alone only identifies the file. Show the host, ISO,
   digest, destination, existing partitions and mounts, data loss and readback.
3. Require explicit confirmation for this exact drive and operation. Have the
   user run the interactive command in their terminal if privileged access
   or a real terminal is unavailable. Never type the confirmation for them,
   bypass checks, pipe answers, or improvise a raw write. Pass the planned
   digest to `prepare`. A changed disk or source needs a new plan.
4. For verification only use `verify` with the specified image; never rewrite
   on mismatch. `prepare` flushes and checks the image-length bytes. After
   success eject the confirmed device. Report byte verification, ejection and
   physical boot separately. On failure report the stage; a partial write
   is not usable media. Reinspect after reconnection before any retry.
5. Point to [boot instructions](../../../fuji/iso/README.md#install). Use
   x86-64 UEFI, select Fuji Core or the terminal entry and connect to the
   network. The separate installation target must be internal and ≥16 GiB.
   Review the [storage plan](../../../fuji/iso/README.md#storage-plans) before installation.
   Remove the installer before booting the installed system.

## Other requests

- Diagnose missing drives on the correct host with `inspect`; check USB
  attachment and device permissions. For a boot failure verify bytes against
  the specified image, UEFI mode and its VM result before suspecting hardware.
- Eject only the specified unmounted drive. For an explicitly requested
  return to normal storage use `restore` with a **separate** destructive
  confirmation. It creates an empty FAT filesystem, not data recovery.
