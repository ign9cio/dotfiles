#!/usr/bin/env bash

ssh_agent_prepare() {
    install_pacman openssh
    link_user_unit ssh-agent.service
    link_user_unit ssh-add.service
}

ssh_agent_activate() {
    run_cmd systemctl --user enable --now ssh-agent.service
    log 'Add keys interactively: SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/<your-key>'
    log "ssh-add.service is not auto-enabled: key names and passphrases are user-specific."
}
