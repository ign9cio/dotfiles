#!/usr/bin/env bash

check_session() {
    local dest="$CONFIG_DIR/hypr" answer
    if ! command -v Hyprland >/dev/null || ! command -v start-hyprland >/dev/null; then
        die "Full setup requires an existing Arch Linux desktop with Hyprland. Install Hyprland first or use --headless."
    fi
    if [[ -L $dest && $dest -ef $REPO/config/hypr ]]; then return; fi
    if [[ -e $dest || -L $dest ]]; then
        log "Existing configuration: $dest. Setup will back it up and link $REPO/config/hypr."
        if ! "$DRY_RUN"; then
            printf 'Replace this configuration? [y/N] '
            read -r answer && [[ $answer =~ ^[Yy]([Ee][Ss])?$ ]] || die "Hyprland configuration left in place."
        fi
    fi
}

install_session() {
    local integration="$REPO/fuji/integration" data="${XDG_DATA_HOME:-$HOME/.local/share}"
    local units="$CONFIG_DIR/systemd/user" portals="$CONFIG_DIR/xdg-desktop-portal"
    local dest="$CONFIG_DIR/hypr" backup unit config
    if [[ ! -L $dest || ! $dest -ef $REPO/config/hypr ]]; then
        if [[ -L $dest ]]; then
            backup="$dest.bak.$(date +%Y%m%d-%H%M%S)"
            [[ ! -e $backup && ! -L $backup ]] || die "Backup already exists: $backup"
            run_cmd mv -T -- "$dest" "$backup"
        fi
        create_symlink "$REPO/config/hypr" "$dest"
    fi
    for config in local.fuji.Panels.service org.freedesktop.{Notifications,impl.portal.desktop.fuji}.service; do
        create_symlink "$integration/dbus/$config" "$data/dbus-1/services/$config"
    done
    create_symlink "$integration/portal/fuji.portal" "$data/xdg-desktop-portal/portals/fuji.portal"
    retire_link "$portals/hyprland-portals.conf" "$integration/portal/hyprland-portals.conf"
    create_symlink "$integration/portal/fuji-portals.conf" "$portals/fuji-portals.conf"
    retire_link "$units/hyprland-session.target" "$integration/systemd/hyprland-session.target"
    for unit in fuji-{bar,modes,build,launcher,panels,clipboard,auth,idle,notifications,osd,battery}.service \
                fuji-session.target xdg-desktop-portal-fuji.service hyprpaper.service.d/fuji.conf; do
        link_user_unit "$unit" "$integration/systemd"
    done
    retire_link "$units/graphical-session.target.wants/fuji-bar.service" \
        "$integration/systemd/fuji-bar.service" "$units/fuji-bar.service" ../fuji-bar.service
    run_cmd sudo install -Dm755 "$integration/session/start-fuji" /usr/local/bin/start-fuji
    run_cmd sudo install -Dm644 "$integration/session/fuji.desktop" /usr/share/wayland-sessions/fuji.desktop
    log "Select Fuji at your next graphical login."
}
