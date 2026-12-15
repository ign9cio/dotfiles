#!/bin/bash
# Runs only in the Arch ISO guest. The VM passes this script through QEMU fw_cfg.
set -euo pipefail
exec >/dev/ttyS0 2>&1
trap 'echo "BASE FAILED at line $LINENO"' ERR
echo "Starting Fuji lab base installation"
[[ $(systemd-detect-virt) == kvm && -d /run/archiso && -d /sys/firmware/efi ]]
udevadm settle
disk=/dev/disk/by-id/virtio-fuji-lab-blank
[[ $(readlink -f "$disk") == /dev/vda && -b $disk ]]
types=$(lsblk -nr -o TYPE "$disk")
signatures=$(wipefs --noheadings --output TYPE "$disk")
[[ $types == disk && -z $signatures ]]
hash=$(cat /sys/firmware/qemu_fw_cfg/by_name/opt/password-hash/raw)
[[ $hash == '$6$'* ]]

systemctl start systemd-networkd systemd-resolved pacman-init.service
timeout 60 /usr/lib/systemd/systemd-networkd-wait-online --any --ipv4
printf 'Server = https://geo.mirror.pkgbuild.com/$repo/os/$arch\n' >/etc/pacman.d/mirrorlist
sfdisk "$disk" <<'EOF'
label: gpt
size=1GiB, type=U
type=L
EOF
udevadm settle
mkfs.fat -F32 /dev/vda1
mkfs.ext4 -q /dev/vda2
mount /dev/vda2 /mnt
mount --mkdir /dev/vda1 /mnt/boot
pacstrap -K /mnt base linux sudo git networkmanager
genfstab -U /mnt >/mnt/etc/fstab
echo fuji-lab >/mnt/etc/hostname
echo 'en_US.UTF-8 UTF-8' >/mnt/etc/locale.gen
echo LANG=en_US.UTF-8 >/mnt/etc/locale.conf
arch-chroot /mnt locale-gen
arch-chroot /mnt ln -sf /usr/share/zoneinfo/UTC /etc/localtime
arch-chroot /mnt useradd -m -G wheel -s /bin/bash lab
printf 'lab:%s\n' "$hash" | arch-chroot /mnt chpasswd -e
echo '%wheel ALL=(ALL:ALL) ALL' >/mnt/etc/sudoers.d/10-wheel
chmod 440 /mnt/etc/sudoers.d/10-wheel
arch-chroot /mnt visudo -c
systemctl --root=/mnt enable NetworkManager
arch-chroot /mnt bootctl --esp-path=/boot --no-variables install
printf 'default arch.conf\ntimeout 0\n' >/mnt/boot/loader/loader.conf
cat >/mnt/boot/loader/entries/arch.conf <<EOF
title Arch Linux
linux /vmlinuz-linux
initrd /initramfs-linux.img
options root=UUID=$(blkid -s UUID -o value /dev/vda2) rw console=tty0 console=ttyS0,115200
EOF
test -s /mnt/boot/initramfs-linux.img
test -s /mnt/boot/EFI/BOOT/BOOTX64.EFI
# pacstrap -K can leave GnuPG helpers using the target keyring.
arch-chroot /mnt gpgconf --homedir /etc/pacman.d/gnupg --kill all
rm -f /mnt/var/cache/pacman/pkg/*.pkg.tar.*
truncate -s 0 /mnt/etc/machine-id
rm -f /mnt/var/lib/systemd/random-seed
fstrim /mnt
sync
# systemd shuts the guest down immediately and releases any remaining mounts.
umount -R /mnt || fuser -vm /mnt || true
echo 'BASE INSTALLED'
