#!/usr/bin/env bash

require_systemd() {
    if "$DRY_RUN"; then
        log "Activation will require systemd and a running user manager."
        return
    fi
    [[ -d /run/systemd/system ]] || die "Activation requires systemd. On WSL, enable systemd in /etc/wsl.conf and restart the distro first."
    systemctl --user show-environment >/dev/null || die "No user systemd manager. Run from a normal login session, not sudo."
}
