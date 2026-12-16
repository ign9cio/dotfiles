#!/usr/bin/env bash

prepare_desktop() {
    log "Configuring Fuji from $SOURCE."
    link_desktop_configs
    run_cmd make -s -C "$SOURCE/fuji" build
    # Retire known checkout links, including temporarily retargeted live sessions.
    local legacy="$CONFIG_DIR/fuji"
    case $(readlink -- "$legacy" || true) in
        "$SOURCE/fuji/shell"|"$SOURCE/fuji"|/usr/share/fuji/shell) run_cmd rm -- "$legacy" ;;
    esac
    legacy="$CONFIG_DIR/fuji-workstation"
    case $(readlink -- "$legacy" || true) in
        "$SOURCE/workstation/config/hypr"|"$SOURCE/config/hypr") run_cmd rm -- "$legacy" ;;
    esac
    local unit
    for unit in fuji-{bar,modes,build,launcher,panels,clipboard,auth,idle,notifications,osd,battery}.service \
                hyprland-session.target xdg-desktop-portal-fuji.service hyprpaper.service.d/fuji.conf; do
        link_user_unit "$unit"
    done
}

install_mountain_ports() {
    local data_dir="${XDG_DATA_HOME:-$HOME/.local/share}"
    source "$SOURCE/config/mountain/source.sh"
    local ports="$data_dir/dotfiles/mountain/$MOUNTAIN_REVISION"
    cache_mountain_ports "$ports"
    create_symlink "$ports/gtk" "$data_dir/themes/Mountain"
    create_symlink "$ports/icons" "$data_dir/icons/Mountain"
}

cache_mountain_ports() {
    local cache=$1 revision=$MOUNTAIN_REVISION
    local archive="${XDG_CACHE_HOME:-$HOME/.cache}/dotfiles/mountain-$revision.tar.gz"
    if [[ ! -f "$cache/REVISION" || ! -f "$cache/gtk/gtk-3.0/gtk.gresource" || ! -f "$cache/icons/index.theme" ]]; then
        run_cmd mkdir -p "$cache" "$(dirname -- "$archive")"
        run_cmd curl --fail --silent --show-error --location --output "$archive" "$MOUNTAIN_URL"
        if ! "$DRY_RUN"; then
            [[ $(sha256sum < "$archive") == "$MOUNTAIN_SHA256  -" ]] || die "Mountain checksum mismatch."
        fi
        run_cmd tar --extract --gzip --file "$archive" --directory "$cache" --strip-components=1 \
            "Mountain-$revision/gtk" "Mountain-$revision/icons"
        if ! "$DRY_RUN"; then
            [[ -f "$cache/gtk/gtk-3.0/gtk.gresource" && -f "$cache/icons/index.theme" ]] \
                || die "Downloaded Mountain GTK/icon ports are incomplete."
        fi
        run_cmd cp -- "$SOURCE/config/mountain/LICENSE" "$cache/LICENSE"
        run_cmd touch "$cache/REVISION"
    fi
    # Share an mmap-able icon index instead of scanning the theme in every GTK client.
    run_cmd gtk-update-icon-cache --quiet --index-only "$cache/icons"
}

link_desktop_configs() {
    local config version
    local data="${XDG_DATA_HOME:-$HOME/.local/share}"
    local shell="$SOURCE/fuji" defaults="$SOURCE/config"
    for config in local.fuji.Panels.service org.freedesktop.{Notifications,impl.portal.desktop.fuji}.service; do
        create_symlink "$shell/dbus/$config" "$data/dbus-1/services/$config"
    done
    create_symlink "$shell/portal/fuji.portal" "$data/xdg-desktop-portal/portals/fuji.portal"
    create_symlink "$shell/portal/hyprland-portals.conf" "$CONFIG_DIR/xdg-desktop-portal/hyprland-portals.conf"
    create_symlink "$shell" "$data/fuji"
    for config in kitty hypr scripts; do
        create_symlink "$defaults/$config" "$CONFIG_DIR/$config"
    done
    create_symlink "$shell/assets/fonts/FujiStatus.ttf" "$data/fonts/FujiStatus.ttf"
    create_symlink "$defaults/fontconfig/60-fuji.conf" "$CONFIG_DIR/fontconfig/conf.d/60-fuji.conf"
    install_mountain_ports
    for version in 3.0 4.0; do
        for config in gtk.css settings.ini; do
            create_symlink "$defaults/gtk-$version/$config" "$CONFIG_DIR/gtk-$version/$config"
        done
        create_symlink "$defaults/gtk/mountain-widgets.css" "$CONFIG_DIR/gtk-$version/mountain-widgets.css"
    done
    create_symlink "$defaults/gtk-3.0/thunar.css" "$CONFIG_DIR/gtk-3.0/thunar.css"
    for config in config.json mountain.colors; do
        create_symlink "$defaults/qtengine/$config" "$CONFIG_DIR/qtengine/$config"
    done
}

apply_desktop_preferences() {
    if command -v gsettings >/dev/null 2>&1; then
        run_cmd gsettings set org.gnome.desktop.interface gtk-theme Mountain
        run_cmd gsettings set org.gnome.desktop.interface icon-theme Mountain
        # prepare_desktop already restored any saved font through `fuji init`.
        if [[ ! -f ${XDG_STATE_HOME:-$HOME/.local/state}/fuji/font ]]; then
            run_cmd gsettings set org.gnome.desktop.interface font-name "Inter 11"
        fi
        run_cmd gsettings set org.gnome.desktop.interface color-scheme prefer-dark
    fi
}

activate_desktop() {
    apply_desktop_preferences
    run_cmd sudo systemctl enable NetworkManager.service bluetooth.service ly@tty1.service
    run_cmd systemctl --user enable fuji-bar.service
    log "At the next boot, select Hyprland in Ly."
}
