#!/usr/bin/env bash

prepare_core() {
    log "Installing desktop-independent development tools."
    install_pacman_manifest "$INSTALL_DIR/core/packages_pacman.txt"
    install_aur_manifest "$INSTALL_DIR/core/packages_yay.txt"
    install_npm_manifest "$INSTALL_DIR/core/packages_npm.txt"

    link_core_configs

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

link_core_configs() {
    local config
    for config in zsh nvim zellij btop atuin; do
        create_symlink "$DOTFILES_REPO/config/$config" "$CONFIG_DIR/$config"
    done
    create_symlink "$DOTFILES_REPO/config/zsh/.zshrc" "$HOME/.zshrc"
    create_symlink "$DOTFILES_REPO/config/starship/starship.toml" "$CONFIG_DIR/starship.toml"
    # Link UI settings individually; server config, auth and generated data stay local.
    create_symlink "$DOTFILES_REPO/config/opencode/themes/mountain.json" "$CONFIG_DIR/opencode/themes/mountain.json"
    create_symlink "$DOTFILES_REPO/config/opencode/cli.json" "$CONFIG_DIR/opencode/cli.json"
    for config in glow.yml mountain.json; do
        create_symlink "$DOTFILES_REPO/config/glow/$config" "$CONFIG_DIR/glow/$config"
    done
    # Link only bundled instructions, never the whole private OpenCode config.
    if [[ -e "$DOTFILES_REPO/config/opencode/AGENTS.md" ]]; then
        create_symlink "$DOTFILES_REPO/config/opencode/AGENTS.md" "$CONFIG_DIR/opencode/AGENTS.md"
    fi
    if [[ -d "$DOTFILES_REPO/config/opencode/skills" ]]; then
        log "Linking bundled OpenCode skills."
        create_symlink "$DOTFILES_REPO/config/opencode/skills" "$CONFIG_DIR/opencode/skills"
    fi
}
