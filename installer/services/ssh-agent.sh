#!/usr/bin/env bash

ssh_agent_prepare() {
    link_user_unit ssh-agent.service
    link_user_unit ssh-add.service
}

ssh_agent_activate() {
    if ! "$DRY_RUN" && ! command -v ssh-agent >/dev/null; then
        die "The SSH agent needs OpenSSH. Install it with sudo pacman -Syu openssh, then retry."
    fi
    run_cmd systemctl --user enable --now ssh-agent.service
    log 'Load a key now: SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket" ssh-add ~/.ssh/<your-key>'
    log "For login-time loading, enable ssh-add.service; custom key names need a drop-in. See docs/services/ssh.md."
}
