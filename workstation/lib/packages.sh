#!/usr/bin/env bash

install_aur_manifest() {
    read_packages "$1"
    (( ${#PACKAGES[@]} )) || return 0
    local -a packages=("${PACKAGES[@]}")
    if ! command -v yay >/dev/null 2>&1; then
        install_pacman base-devel git
        local build_dir="${XDG_CACHE_HOME:-$HOME/.cache}/dotfiles/yay-build"
        if ! "$DRY_RUN"; then
            mkdir -p "$(dirname -- "$build_dir")"
            build_dir=$(mktemp -d "${build_dir}.XXXXXX")
        fi
        run_cmd git clone https://aur.archlinux.org/yay-bin.git "$build_dir"
        if "$DRY_RUN"; then
            log "Build yay using makepkg -si --needed --noconfirm in $build_dir"
        else
            (cd -- "$build_dir" && run_cmd makepkg -si --needed --noconfirm)
        fi
    fi
    run_cmd yay -S --needed --noconfirm "${packages[@]}"
}

ensure_npm() {
    command -v npm >/dev/null 2>&1 && return 0
    export NVM_DIR="${NVM_DIR:-$HOME/.nvm}"
    if "$DRY_RUN"; then
        log "Install NVM v0.40.3 and Node.js 22 if npm is unavailable."
        return
    fi
    if [[ ! -s "$NVM_DIR/nvm.sh" ]]; then
        local installer="${XDG_CACHE_HOME:-$HOME/.cache}/dotfiles/nvm-install.sh"
        run_cmd mkdir -p "$(dirname -- "$installer")"
        run_cmd curl --fail --silent --show-error --location --output "$installer" \
            https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh
        run_cmd env PROFILE=/dev/null NVM_DIR="$NVM_DIR" bash "$installer"
    fi
    # NVM is an external shell script that does not support nounset everywhere.
    set +u
    source "$NVM_DIR/nvm.sh"
    set -u
    run_cmd nvm install 22
    require_command npm
}

install_npm_manifest() {
    read_packages "$1"
    (( ${#PACKAGES[@]} )) || return 0
    local -a packages=("${PACKAGES[@]}")
    ensure_npm
    # Never require sudo npm or assume a system-wide prefix is user-writable.
    case ":$PATH:" in
        *":$HOME/.local/bin:"*) ;;
        *) export PATH="$HOME/.local/bin:$PATH" ;;
    esac
    run_cmd npm install --global --prefix "$HOME/.local" "${packages[@]}"
}
