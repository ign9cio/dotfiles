#!/usr/bin/env bash

docker_prepare() {
    install_pacman docker docker-compose lazydocker
}

docker_activate() {
    local user
    user=$(id -un)
    # Never trust $USER/SUDO_USER to select the account receiving privileges.
    if ! id -nG "$user" | tr ' ' '\n' | grep -Fxq docker; then
        warn "The docker group grants root-equivalent access to $user."
        run_cmd sudo usermod -aG docker "$user"
        log "Log out and back in for Docker group membership to take effect."
    fi
    run_cmd sudo systemctl enable --now docker.service
}
