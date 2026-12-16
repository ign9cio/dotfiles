# Login shell on tty1 of the installation medium only.
if [[ $(tty) == /dev/tty1 && -d /run/archiso ]]; then
    printf 'Server = https://geo.mirror.pkgbuild.com/$repo/os/$arch\n' >/etc/pacman.d/mirrorlist
    if grep -Fqw 'fuji.text' /proc/cmdline; then
        fuji-install-text
    else
        cage -s -- fuji-installer --live 2>/run/fuji-cage.log ||
            echo 'Graphics unavailable. See /run/fuji-cage.log.'
    fi
    echo 'Fuji installation shell. Run fuji-install-text for the terminal installer.'
    echo 'Type exit to return to the installer. Use nmtui for network settings.'
fi
