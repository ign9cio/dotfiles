#!/usr/bin/env bash

prepare_desktop() {
    log "Installing opt-in desktop packages and configuration."
    install_pacman_manifest "$INSTALL_DIR/desktop/packages_pacman.txt"
    install_aur_manifest "$INSTALL_DIR/desktop/packages_yay.txt"

    local config
    for config in kitty rofi hypr waybar dunst scripts menu; do
        create_symlink "$DOTFILES_REPO/config/$config" "$CONFIG_DIR/$config"
    done
    link_user_unit waybar.service
    link_user_unit hyprland-session.target
    # Desktop notifications remain available, but are never auto-enabled.
    link_user_unit docker-notify.service
    create_symlink "$DOTFILES_REPO/config/systemd/scripts/docker_notify.sh" "$CONFIG_DIR/systemd/scripts/docker_notify.sh"

    if [[ -d "$DOTFILES_REPO/wallpapers" ]]; then
        run_cmd mkdir -p "$HOME/wallpapers"
        run_cmd cp -rn -- "$DOTFILES_REPO/wallpapers/." "$HOME/wallpapers/"
    fi
}

activate_desktop() {
    run_cmd sudo systemctl enable --now bluetooth.service
    # Waybar starts with the next graphical session, not in this installer terminal.
    run_cmd systemctl --user enable waybar.service
    log "Waybar will start with your next Hyprland session."
    log "Docker notifications are prepared but require manual opt-in."
}
