#!/usr/bin/env bash

retire_desktop_links() {
    # Old sources can already be absent after a pull. Match only our own targets.
    local name link
    local wants="$CONFIG_DIR/systemd/user/graphical-session.target.wants/waybar.service"
    if [[ -L $wants && $(readlink -m -- "$wants") == "$REPO/config/systemd/user/waybar.service" ]]; then
        run_cmd rm -- "$wants"
    fi
    for name in waybar dunst rofi menu systemd/user/waybar.service; do
        link="$CONFIG_DIR/$name"
        if [[ -L $link && $(readlink -m -- "$link") == "$REPO/config/$name" ]]; then
            run_cmd rm -- "$link"
        fi
    done
}

remove_unnecessary_desktop_packages() {
    local package
    local -a targets=()
    read_packages "$INSTALL_DIR/unnecessary_packages.txt"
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
