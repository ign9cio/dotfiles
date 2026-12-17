#!/usr/bin/env bash

cleanup_desktop() {
    local sessions=$1 package entry answer
    local -a packages=() entries=()
    for package in dolphin dunst wofi polkit-kde-agent slurp network-manager-applet nm-connection-editor uwsm; do
        if pacman -Q -- "$package" &>/dev/null; then packages+=("$package"); fi
    done
    for entry in hyprland.desktop hyprland-uwsm.desktop; do
        if [[ -f $sessions/$entry ]]; then entries+=("$sessions/$entry"); fi
    done
    if (( ! ${#packages[@]} && ! ${#entries[@]} )); then
        log "Nothing to clean up."
        return
    fi
    if (( ${#packages[@]} )); then log "Remove packages: ${packages[*]}"; fi
    if (( ${#entries[@]} )); then log "Remove login entries: ${entries[*]}"; fi
    if ! "$DRY_RUN"; then
        [[ -f $sessions/fuji.desktop ]] || die "Install and verify the Fuji login before cleanup."
        printf 'Remove everything listed above? [y/N] '
        if ! read -r answer || [[ ! $answer =~ ^[Yy]([Ee][Ss])?$ ]]; then
            log "Cancelled."
            return
        fi
    fi
    # Let pacman reject dependency conflicts before touching login entries.
    if (( ${#packages[@]} )); then
        run_cmd sudo pacman -R --noconfirm -- "${packages[@]}"
    fi
    if (( ${#entries[@]} )); then
        run_cmd sudo rm -f -- "${entries[@]}"
    fi
}
