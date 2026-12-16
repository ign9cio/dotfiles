#!/usr/bin/env bash

# shellcheck disable=SC2034 # consumed by the installer profile selector
GUI_SERVICES=(docker-notify)

install_full() {
    install_pacman_manifest "$REPO/installer/packages/desktop.txt"
    install_pacman_manifest "$REPO/installer/packages/fuji.txt"
    prepare_desktop
    install_headless
    prepare_workstation_desktop
}
