# Minimal Arch with archinstall

Boot the [official Arch installation medium](https://archlinux.org/download/) in UEFI mode.
Use Ethernet or [connect with iwctl](https://wiki.archlinux.org/title/Iwd#iwctl).
Confirm `ping -c 2 archlinux.org` works, then run `archinstall`.
Menu labels vary between releases.

| Setting | Selection |
| --- | --- |
| Language, keyboard, mirrors, timezone | Choose for your location; enable time synchronization |
| Disk configuration | Choose the intended drive by model and size. For a disposable or empty drive, use the suggested ext4 layout. For shared disks use manual partitioning; preserve existing data and EFI files. |
| Encryption and swap | Choose in Arch; keep the passphrase available for reboot |
| Bootloader | systemd-boot for UEFI |
| Hostname and accounts | Set a hostname and create a normal user with sudo privileges and a password |
| Profile | Minimal; no desktop, greeter or audio stack |
| Kernel | `linux` |
| Network | NetworkManager |
| Additional packages | `git sudo linux-firmware` and the [graphics packages](graphics.md) for this hardware |

Review the disk operations before selecting **Install**. Reboot without the
USB, log in as the new user and connect to the network (`nmtui` for Wi-Fi).
Verify `sudo -v`, `git --version`, `curl -I https://archlinux.org` and the
[graphics checks](graphics.md). Continue with [the repository installer](../../README.md).
