#!/bin/bash
# Use an already verified official Arch ISO. Always provision a new disk.
set -euo pipefail
umask 077
here=$(cd "$(dirname "$0")" && pwd)
iso=$(realpath -e "${1:?specify a verified Arch Linux ISO}")
out=${2:?specify an unused output directory}
mkdir "$out"
cd "$out"
bsdtar -xf "$iso" arch/boot/x86_64/{vmlinuz-linux,initramfs-linux.img} loader/entries/01-archiso-linux.conf
options=$(sed -n 's/^options  *//p' loader/entries/01-archiso-linux.conf)
[[ $options == *archisobasedir=arch* ]]
openssl rand -hex 20 >password
openssl passwd -6 -stdin <password >password.hash
qemu-img create -f qcow2 arch.qcow2 24G
cp "${OVMF_DIR:-/usr/share/edk2/x64}/OVMF_VARS.4m.fd" vars.fd
timeout 30m qemu-system-x86_64 \
    -machine q35,accel=kvm -cpu host -smp 4 -m 4096 -no-reboot \
    -drive "if=pflash,format=raw,readonly=on,file=${OVMF_DIR:-/usr/share/edk2/x64}/OVMF_CODE.4m.fd" \
    -drive if=pflash,format=raw,file=vars.fd \
    -drive file=arch.qcow2,format=qcow2,if=none,id=target,discard=unmap \
    -device virtio-blk-pci,drive=target,serial=fuji-lab-blank \
    -nic user,model=virtio-net-pci -display none -serial file:install.log \
    -cdrom "$iso" -kernel arch/boot/x86_64/vmlinuz-linux -initrd arch/boot/x86_64/initramfs-linux.img \
    -fw_cfg "name=opt/fuji,file=$here/install-base.sh" \
    -fw_cfg name=opt/password-hash,file=password.hash \
    -append "$options console=ttyS0,115200 systemd.show_status=no modules_load=qemu_fw_cfg systemd.run=\"/bin/bash /sys/firmware/qemu_fw_cfg/by_name/opt/fuji/raw\" systemd.run_success_action=poweroff systemd.run_failure_action=poweroff"
grep -aq '^BASE INSTALLED' install.log || { grep -a -B10 'BASE FAILED' install.log; exit 1; }
qemu-img check arch.qcow2
chmod 400 arch.qcow2
rm password.hash arch/boot/x86_64/{vmlinuz-linux,initramfs-linux.img}
