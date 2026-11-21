#!/usr/bin/env bash

prepare_core() {
    log "Installing desktop-independent development tools."
    install_pacman_manifest "$INSTALL_DIR/packages_pacman.txt"
    install_aur_manifest "$INSTALL_DIR/packages_yay.txt"
    install_npm_manifest "$INSTALL_DIR/packages_npm.txt"
    install_opencode

    local config
    for config in zsh nvim zellij btop atuin; do
        create_symlink "$DOTFILES_REPO/config/$config" "$CONFIG_DIR/$config"
    done
    create_symlink "$DOTFILES_REPO/config/zsh/.zshrc" "$HOME/.zshrc"
    create_symlink "$DOTFILES_REPO/config/starship/starship.toml" "$CONFIG_DIR/starship.toml"
    # Optional local agent instructions are linked individually, never over auth/config.
    for config in AGENTS.md skills; do
        if [[ -e "$DOTFILES_REPO/config/opencode/$config" ]]; then
            create_symlink "$DOTFILES_REPO/config/opencode/$config" "$CONFIG_DIR/opencode/$config"
        fi
    done

    local zsh_path
    zsh_path=$(command -v zsh || printf '/usr/bin/zsh')
    if [[ -e "$zsh_path" ]]; then
        zsh_path=$(readlink -f -- "$zsh_path")
    fi
    if "$DRY_RUN" || grep -Fxq -- "$zsh_path" /etc/shells; then
        local login_shell
        login_shell=$(getent passwd "$(id -un)" | cut -d: -f7)
        if [[ "$login_shell" != "$zsh_path" ]]; then
            run_cmd chsh -s "$zsh_path"
            log "Log out and back in to use the new login shell."
        fi
    else
        warn "$zsh_path is not in /etc/shells; login shell unchanged."
    fi
    log "Git user.name and user.email are left unchanged; configure your own identity if needed."
}
