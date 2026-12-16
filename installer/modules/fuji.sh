#!/usr/bin/env bash

prepare_desktop() {
    log "Configuring Fuji from $REPO."
    link_desktop_configs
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
    local unit
    for unit in fuji-{bar,modes,build,launcher,panels,clipboard,auth,idle,notifications,osd,battery}.service \
                hyprland-session.target xdg-desktop-portal-fuji.service hyprpaper.service.d/fuji.conf; do
        link_user_unit "$unit" "$REPO/fuji/integration/systemd"
    done
}
