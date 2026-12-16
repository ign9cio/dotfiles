#!/usr/bin/env bash

prepare_desktop() {
    log "Configuring Fuji from $REPO."
    local data="${XDG_DATA_HOME:-$HOME/.local/share}"
    create_symlink "$REPO/fuji" "$data/fuji"
    create_symlink "$REPO/fuji/resources/fonts/FujiStatus.ttf" "$data/fonts/FujiStatus.ttf"
    create_symlink "$REPO/config/fontconfig/60-fuji.conf" "$CONFIG_DIR/fontconfig/conf.d/60-fuji.conf"
    install_mountain_ports
    retire_toolkit_links
    run_cmd make -s -C "$REPO/fuji" build
    # Retire known checkout links, including temporarily retargeted live sessions.
    local legacy="$CONFIG_DIR/fuji"
    case $(readlink -- "$legacy" || true) in
        "$REPO/fuji/shell"|"$REPO/fuji"|/usr/share/fuji/shell) run_cmd rm -- "$legacy" ;;
    esac
    legacy="$CONFIG_DIR/fuji-workstation"
    case $(readlink -- "$legacy" || true) in
        "$REPO/workstation/config/hypr"|"$REPO/config/hypr") run_cmd rm -- "$legacy" ;;
    esac
    legacy="$CONFIG_DIR/scripts"
    if [[ $(readlink -- "$legacy" || true) == "$REPO/config/scripts" ]]; then
        run_cmd rm -- "$legacy"
    fi
}
