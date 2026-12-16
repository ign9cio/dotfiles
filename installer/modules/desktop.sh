#!/usr/bin/env bash

link_desktop_configs() {
    local config
    local data="${XDG_DATA_HOME:-$HOME/.local/share}"
    local shell="$REPO/fuji" defaults="$REPO/config"
    for config in local.fuji.Panels.service org.freedesktop.{Notifications,impl.portal.desktop.fuji}.service; do
        create_symlink "$shell/integration/dbus/$config" "$data/dbus-1/services/$config"
    done
    create_symlink "$shell/integration/portal/fuji.portal" "$data/xdg-desktop-portal/portals/fuji.portal"
    create_symlink "$shell/integration/portal/hyprland-portals.conf" "$CONFIG_DIR/xdg-desktop-portal/hyprland-portals.conf"
    create_symlink "$shell" "$data/fuji"
    for config in kitty hypr; do
        create_symlink "$defaults/$config" "$CONFIG_DIR/$config"
    done
    create_symlink "$shell/resources/fonts/FujiStatus.ttf" "$data/fonts/FujiStatus.ttf"
    create_symlink "$defaults/fontconfig/60-fuji.conf" "$CONFIG_DIR/fontconfig/conf.d/60-fuji.conf"
    install_mountain_ports
    retire_toolkit_links
}

activate_desktop() {
    apply_desktop_preferences
    run_cmd sudo systemctl enable NetworkManager.service bluetooth.service ly@tty1.service
    run_cmd systemctl --user enable fuji-bar.service
    log "At the next boot, select Hyprland in Ly."
}
