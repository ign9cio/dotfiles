#!/usr/bin/env bash
# shellcheck disable=SC2034
iso_name="fuji"
iso_version=$(date --date="@${SOURCE_DATE_EPOCH:-$(date +%s)}" +%Y.%m.%d)
iso_label="FUJI_${iso_version//./}"
iso_publisher="Fuji"
iso_application="Fuji Core installer"
install_dir="arch"
bootmodes=('uefi.systemd-boot')
pacman_conf="pacman.conf"
airootfs_image_type="squashfs"
airootfs_image_tool_options=('-comp' 'zstd' '-b' '1M' '-Xcompression-level' '10')
file_permissions=(
    ["/etc/shadow"]="0:0:400"
    ["/root"]="0:0:700"
    ["/usr/local/bin/fuji-installer"]="0:0:755"
    ["/usr/local/bin/fuji-install-text"]="0:0:755"
    ["/usr/local/lib/fuji/install-system"]="0:0:755"
)
