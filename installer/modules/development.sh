#!/usr/bin/env bash

install_development() {
    install_pacman_manifest "$REPO/installer/packages/development.txt"
    install_aur_manifest "$REPO/installer/packages/aur.txt"
    install_npm_manifest "$REPO/installer/packages/npm.txt"
    log "Git identity is left unchanged."
}
