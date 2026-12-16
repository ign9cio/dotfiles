# Minimal Arch by hand (UEFI, ext4)

This example uses an **empty dedicated disk** and systemd-boot. For an
existing OS, encryption or a different filesystem, follow the relevant
[Arch installation guide](https://wiki.archlinux.org/title/Installation_guide)
sections or use [archinstall](archinstall.md). The repository installer never
partitions disks or configures boot.

Boot the [official Arch ISO](https://archlinux.org/download/) in UEFI mode.
Connect Ethernet or use `iwctl` for Wi-Fi. Check the clock and identify devices:

```sh
test -d /sys/firmware/efi/efivars
ping -c 2 archlinux.org
timedatectl set-ntp true
lsblk -o PATH,SIZE,MODEL,SERIAL,FSTYPE,MOUNTPOINTS
```

Use `cfdisk /dev/your-disk` on the intended blank disk. Create GPT, a 1 GiB
EFI System partition and a Linux filesystem partition using the remaining
space. Write, quit and check `lsblk` again. Replace both placeholders below
with **partition paths**. Formatting destroys their contents.

```sh
esp=/dev/your-efi-partition
root=/dev/your-root-partition
mkfs.fat -F32 "$esp"
mkfs.ext4 "$root"
mount "$root" /mnt
mount --mkdir "$esp" /mnt/boot
pacstrap -K /mnt base linux linux-firmware networkmanager sudo git nano
genfstab -U /mnt > /mnt/etc/fstab
cat /mnt/etc/fstab
arch-chroot /mnt
```

Inside the chroot, substitute your time zone, locale, hostname and username.
Use `intel-ucode` or `amd-ucode` for your processor on physical hardware.
Install the matching [graphics packages](graphics.md) with `pacman -S` here
or after the first reboot. Regenerate the initramfs after installing microcode.

```sh
ln -sf /usr/share/zoneinfo/Etc/UTC /etc/localtime
hwclock --systohc
sed -i 's/^#en_US.UTF-8 UTF-8/en_US.UTF-8 UTF-8/' /etc/locale.gen
locale-gen
echo LANG=en_US.UTF-8 > /etc/locale.conf
echo myhost > /etc/hostname
passwd
useradd -m -G wheel -s /bin/bash myuser
passwd myuser
echo '%wheel ALL=(ALL:ALL) ALL' > /etc/sudoers.d/10-wheel
chmod 440 /etc/sudoers.d/10-wheel
visudo -c
systemctl enable NetworkManager
mkinitcpio -P
bootctl --esp-path=/boot install
printf 'default arch.conf\ntimeout 3\n' > /boot/loader/loader.conf
cat > /boot/loader/entries/arch.conf <<ENTRY
title Arch Linux
linux /vmlinuz-linux
initrd /initramfs-linux.img
options root=UUID=$(findmnt -n -o UUID /) rw
ENTRY
cat /boot/loader/entries/arch.conf
bootctl list
```

Check the root UUID against `lsblk -f`. Confirm the kernel and initramfs are
on `/boot`. Exit the chroot with `exit`, run `umount -R /mnt`, then `reboot`.
Remove the ISO. Log in as your user, connect using `nmtui` if needed, check
`sudo -v` and `curl -I https://archlinux.org`, then follow the [graphics checks](graphics.md)
and [run setup](../../README.md).
