#!/usr/bin/env bash

prepare_desktop() {
    log "Installing opt-in desktop packages and configuration."
    install_pacman_manifest "$INSTALL_DIR/desktop/packages_pacman.txt"

    link_desktop_configs
    run_cmd make -s -C "$CONFIG_DIR/fuji" build
    create_symlink "$DOTFILES_REPO/config/scripts/fuji" "$HOME/.local/bin/fuji"
    link_user_unit fuji-bar.service
    link_user_unit fuji-modes.service
    link_user_unit hyprland-session.target
    link_user_unit fuji-build.service
    link_user_unit fuji-launcher.service
    link_user_unit fuji-panels.service
    link_user_unit fuji-clipboard.service
    link_user_unit fuji-auth.service
    link_user_unit fuji-idle.service
    link_user_unit fuji-notifications.service
    link_user_unit fuji-osd.service
    link_user_unit fuji-battery.service
    link_user_unit xdg-desktop-portal-fuji.service
    create_symlink "$DOTFILES_REPO/config/fuji/org.freedesktop.Notifications.service" \
        "${XDG_DATA_HOME:-$HOME/.local/share}/dbus-1/services/org.freedesktop.Notifications.service"
    link_user_unit hyprpaper.service.d/fuji.conf
    # Desktop notifications remain available, but are never auto-enabled.
    link_user_unit docker-notify.service
    create_symlink "$DOTFILES_REPO/config/systemd/scripts/docker_notify.sh" "$CONFIG_DIR/systemd/scripts/docker_notify.sh"

    retire_desktop_links
    remove_unnecessary_desktop_packages
}

retire_desktop_links() {
    # Old sources can already be absent after a pull. Match only our own targets.
    local name link
    local wants="$CONFIG_DIR/systemd/user/graphical-session.target.wants/waybar.service"
    if [[ -L $wants && $(readlink -m -- "$wants") == "$DOTFILES_REPO/config/systemd/user/waybar.service" ]]; then
        run_cmd rm -- "$wants"
    fi
    for name in waybar dunst rofi menu systemd/user/waybar.service; do
        link="$CONFIG_DIR/$name"
        if [[ -L $link && $(readlink -m -- "$link") == "$DOTFILES_REPO/config/$name" ]]; then
            run_cmd rm -- "$link"
        fi
    done
}

remove_unnecessary_desktop_packages() {
    local package
    local -a targets=()
    read_packages "$INSTALL_DIR/desktop/unnecessary_packages.txt"
    for package in "${PACKAGES[@]}"; do
        if "$DRY_RUN" || pacman -Q -- "$package" >/dev/null 2>&1; then
            targets+=("$package")
        fi
    done
    if (( ${#targets[@]} )); then
        log "Remove listed desktop controls if installed."
        run_cmd sudo pacman -R --noconfirm -- "${targets[@]}"
    fi
}

install_mountain_ports() {
    local revision="4bd729ea9fc7521f0d3c10725bb12efc67f3334f"
    local data_dir="${XDG_DATA_HOME:-$HOME/.local/share}"
    local cache="$data_dir/dotfiles/mountain/$revision"
    local archive="${XDG_CACHE_HOME:-$HOME/.cache}/dotfiles/mountain-$revision.tar.gz"
    if [[ ! -f "$cache/REVISION" || ! -f "$cache/gtk/gtk-3.0/gtk.gresource" || ! -f "$cache/icons/index.theme" ]]; then
        run_cmd mkdir -p "$cache" "$(dirname -- "$archive")"
        run_cmd curl --fail --silent --show-error --location --output "$archive" \
            "https://codeload.github.com/mountain-theme/Mountain/tar.gz/$revision"
        run_cmd tar --extract --gzip --file "$archive" --directory "$cache" --strip-components=1 \
            "Mountain-$revision/gtk" "Mountain-$revision/icons"
        if ! "$DRY_RUN"; then
            [[ -f "$cache/gtk/gtk-3.0/gtk.gresource" && -f "$cache/icons/index.theme" ]] \
                || die "Downloaded Mountain GTK/icon ports are incomplete."
        fi
        run_cmd cp -- "$DOTFILES_REPO/config/mountain/LICENSE" "$cache/LICENSE"
        run_cmd touch "$cache/REVISION"
    fi
    # Share an mmap-able icon index instead of scanning the theme in every GTK client.
    run_cmd gtk-update-icon-cache --quiet --index-only "$cache/icons"
    create_symlink "$cache/gtk" "$data_dir/themes/Mountain"
    create_symlink "$cache/icons" "$data_dir/icons/Mountain"
}

link_desktop_configs() {
    local config version profile legacy_content
    local data="${XDG_DATA_HOME:-$HOME/.local/share}"
    create_symlink "$DOTFILES_REPO/config/fuji/panels/local.fuji.Panels.service" \
        "$data/dbus-1/services/local.fuji.Panels.service"
    create_symlink "$DOTFILES_REPO/config/fuji/fuji.portal" "$data/xdg-desktop-portal/portals/fuji.portal"
    create_symlink "$DOTFILES_REPO/config/fuji/hyprland-portals.conf" "$CONFIG_DIR/xdg-desktop-portal/hyprland-portals.conf"
    create_symlink "$DOTFILES_REPO/config/fuji/org.freedesktop.impl.portal.desktop.fuji.service" \
        "$data/dbus-1/services/org.freedesktop.impl.portal.desktop.fuji.service"
    for config in kitty hypr scripts fuji; do
        create_symlink "$DOTFILES_REPO/config/$config" "$CONFIG_DIR/$config"
    done
    create_symlink "$DOTFILES_REPO/config/fuji/styles/fonts/FujiStatus.ttf" \
        "${XDG_DATA_HOME:-$HOME/.local/share}/fonts/FujiStatus.ttf"
    install_mountain_ports
    for version in 3.0 4.0; do
        for config in gtk.css settings.ini; do
            create_symlink "$DOTFILES_REPO/config/gtk-$version/$config" "$CONFIG_DIR/gtk-$version/$config"
        done
        create_symlink "$DOTFILES_REPO/config/gtk/mountain-widgets.css" "$CONFIG_DIR/gtk-$version/mountain-widgets.css"
    done
    create_symlink "$DOTFILES_REPO/config/gtk-3.0/thunar.css" "$CONFIG_DIR/gtk-3.0/thunar.css"
    if [[ -d "$CONFIG_DIR/qtengine" ]]; then
        for config in config.json mountain.colors; do
            create_symlink "$DOTFILES_REPO/config/qtengine/$config" "$CONFIG_DIR/qtengine/$config"
        done
    fi
    for profile in "$CONFIG_DIR/mozilla/firefox"/* "$HOME/.mozilla/firefox"/*; do
        [[ -f "$profile/prefs.js" ]] || continue
        create_symlink "$DOTFILES_REPO/config/firefox/user.js" "$profile/user.js"
        for config in userChrome.css userContent.css mountain-chrome.css; do
            create_symlink "$DOTFILES_REPO/config/firefox/$config" "$profile/chrome/$config"
        done
        legacy_content="$profile/chrome/mountain-content.css"
        if [[ -L "$legacy_content" && "$(readlink -- "$legacy_content")" == "$DOTFILES_REPO/config/firefox/mountain-content.css" ]]; then
            run_cmd rm -- "$legacy_content"
        fi
    done
}

activate_desktop() {
    if command -v gsettings >/dev/null 2>&1; then
        run_cmd gsettings set org.gnome.desktop.interface gtk-theme Mountain
        run_cmd gsettings set org.gnome.desktop.interface icon-theme Mountain
        run_cmd gsettings set org.gnome.desktop.interface color-scheme prefer-dark
    fi
    run_cmd sudo systemctl enable --now bluetooth.service
    run_cmd sudo systemctl enable NetworkManager.service
    run_cmd systemctl --user enable fuji-bar.service
    log "Fuji Bar will start with your next Hyprland session."
    log "Docker notifications are prepared but require manual opt-in."
}
