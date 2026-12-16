# Login shell on tty1 of the installation medium only.
fuji_install_graphical() {
    local log=$1
    if cage -s -- fuji-installer --live 2>"$log"; then
        return 0
    fi
    # Retry only if Cage failed before launching the installer. Preserve
    # the original graphics error for diagnosis.
    if grep -Fq 'Unable to create the wlroots renderer' "$log"; then
        echo "Graphics driver unavailable. Trying software rendering…"
        WLR_RENDERER=pixman cage -s -- fuji-installer --live 2>"${log%.log}-pixman.log"
    else
        return 1
    fi
}

if [[ $(tty) == /dev/tty1 && -d /run/archiso ]]; then
    printf 'Server = https://geo.mirror.pkgbuild.com/$repo/os/$arch\n' >/etc/pacman.d/mirrorlist
    if grep -Fqw 'fuji.text' /proc/cmdline; then
        fuji-install-text
    else
        fuji_install_graphical /run/fuji-cage.log ||
            echo 'Graphics unavailable. See /run/fuji-cage.log and, if present, /run/fuji-cage-pixman.log.'
    fi
    echo 'Fuji installation shell. Run fuji-install-text for the terminal installer.'
    echo 'For the graphical installer, run: fuji_install_graphical /run/fuji-cage.log'
    echo 'Type exit to return to the installer. Use nmtui for network settings.'
fi
