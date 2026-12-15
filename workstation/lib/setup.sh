#!/usr/bin/env bash

prepare_workstation() {
    log "Installing desktop-independent development tools."
    install_pacman_manifest "$INSTALL_DIR/packages/pacman.txt"
    install_aur_manifest "$INSTALL_DIR/packages/yay.txt"
    install_npm_manifest "$INSTALL_DIR/packages/npm.txt"

    link_workstation_configs
    set_login_shell
    log "Git user.name and user.email are left unchanged; configure your own identity if needed."
}

link_workstation_configs() {
    local config defaults="$SOURCE/config"
    for config in zsh nvim zellij atuin; do
        create_symlink "$defaults/$config" "$CONFIG_DIR/$config"
    done
    create_symlink "$defaults/zsh/.zshrc" "$HOME/.zshrc"
    create_symlink "$defaults/starship/starship.toml" "$CONFIG_DIR/starship.toml"
    # Link UI settings individually; server config, auth and generated data stay local.
    for config in themes/mountain.json cli.json AGENTS.md; do
        create_symlink "$defaults/opencode/$config" "$CONFIG_DIR/opencode/$config"
    done
    for config in glow.yml mountain.json; do
        create_symlink "$defaults/glow/$config" "$CONFIG_DIR/glow/$config"
    done
    log "Linking bundled OpenCode skills."
    local skills="$CONFIG_DIR/opencode/skills"
    if [[ -d $skills && ! -L $skills ]]; then
        for config in "$defaults/opencode/skills"/*; do
            create_symlink "$config" "$skills/${config##*/}"
        done
    else
        create_symlink "$defaults/opencode/skills" "$skills"
    fi
}

prepare_workstation_desktop() {
    install_pacman_manifest "$INSTALL_DIR/packages/desktop.txt"
    # Desktop notifications remain available, but are never auto-enabled.
    link_user_unit docker-notify.service
    create_symlink "$SOURCE/config/systemd/scripts/docker_notify.sh" "$CONFIG_DIR/systemd/scripts/docker_notify.sh"
    create_symlink "$SOURCE/config/hypr" "$CONFIG_DIR/fuji-workstation"
    link_firefox_preferences
}

link_firefox_preferences() {
    local profile config legacy_content
    for profile in "$CONFIG_DIR/mozilla/firefox"/* "$HOME/.mozilla/firefox"/*; do
        [[ -f "$profile/prefs.js" ]] || continue
        create_symlink "$SOURCE/config/firefox/user.js" "$profile/user.js"
        for config in userChrome.css userContent.css mountain-chrome.css; do
            create_symlink "$SOURCE/config/firefox/$config" "$profile/chrome/$config"
        done
        legacy_content="$profile/chrome/mountain-content.css"
        if [[ -L "$legacy_content" && "$(readlink -- "$legacy_content")" == "$REPO/config/firefox/mountain-content.css" ]]; then
            run_cmd rm -- "$legacy_content"
        fi
    done
}
