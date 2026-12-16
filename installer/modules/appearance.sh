#!/usr/bin/env bash

install_mountain_ports() {
    local data_dir="${XDG_DATA_HOME:-$HOME/.local/share}"
    source "$REPO/installer/resources/mountain/source.sh"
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
        run_cmd cp -- "$REPO/installer/resources/mountain/LICENSE" "$cache/LICENSE"
        run_cmd touch "$cache/REVISION"
    fi
    # Share an mmap-able icon index instead of scanning the theme in every GTK client.
    run_cmd gtk-update-icon-cache --quiet --index-only "$cache/icons"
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

retire_toolkit_links() {
    local state="${XDG_STATE_HOME:-$HOME/.local/state}/fuji/toolkits" file version
    for file in gtk-{3,4}.0/{gtk.css,settings.ini} gtk-3.0/thunar.css qtengine/{config.json,mountain.colors}; do
        retire_link "$CONFIG_DIR/$file" "$REPO/config/$file" "$state/${file//\//-}"
    done
    for version in 3.0 4.0; do
        retire_link "$CONFIG_DIR/gtk-$version/mountain-widgets.css" \
            "$REPO/installer/resources/mountain/mountain-widgets.css"
    done
}
