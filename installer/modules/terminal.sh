#!/usr/bin/env bash

install_terminal() {
    link_shared_configs
    set_login_shell
}

set_login_shell() {
    local zsh_path
    zsh_path=$(command -v zsh || printf '/usr/bin/zsh')
    if [[ -e "$zsh_path" ]]; then
        zsh_path=$(readlink -f -- "$zsh_path")
    fi
    if "$DRY_RUN" || grep -Fxq -- "$zsh_path" /etc/shells; then
        local login_shell
        login_shell=$(getent passwd "$(id -un)" | cut -d: -f7)
        if [[ "$login_shell" != "$zsh_path" ]]; then
            run_cmd sudo usermod -s "$zsh_path" "$(id -un)"
            log "Log out and back in to use the new login shell."
        fi
    else
        warn "$zsh_path is not in /etc/shells; login shell unchanged."
    fi
}

link_shared_configs() {
    local config defaults="$REPO/config"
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
        # Retire only links previously managed by this checkout.
        for config in app-manager connectivity-help desktop-customize desktop-recovery \
            device-help dotfiles-config fuji-guide machine-compare monitor-setup \
            remote-assist sync-setup system-health system-maintenance \
            github-setup ssh-agent-key tailscale-routes; do
            retire_link "$skills/$config" "$defaults/opencode/skills/$config"
        done
        for config in "$defaults/opencode/skills"/*; do
            create_symlink "$config" "$skills/${config##*/}"
        done
    else
        create_symlink "$defaults/opencode/skills" "$skills"
    fi
}
