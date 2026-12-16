#!/usr/bin/env bash

read_packages() {
    local file="$1" package
    [[ -f "$file" ]] || die "Package manifest not found: $file"
    PACKAGES=()
    while IFS= read -r package || [[ -n "$package" ]]; do
        package=${package%%#*}
        package="${package#"${package%%[![:space:]]*}"}"
        package="${package%"${package##*[![:space:]]}"}"
        [[ -z "$package" ]] || PACKAGES+=("$package")
    done < "$file"
}


PACMAN_UPDATED=false
install_pacman() {
    (( $# )) || return 0
    if "$PACMAN_UPDATED"; then
        run_cmd sudo pacman -S --needed --noconfirm "$@"
    else
        # Upgrade with the first install to avoid Arch partial upgrades.
        run_cmd sudo pacman -Syu --needed --noconfirm "$@"
        PACMAN_UPDATED=true
    fi
}

install_pacman_manifest() {
    read_packages "$1"
    install_pacman "${PACKAGES[@]}"
}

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

install_npm_manifest() {
    read_packages "$1"
    (( ${#PACKAGES[@]} )) || return 0
    local -a packages=("${PACKAGES[@]}")
    # Never require sudo npm or assume a system-wide prefix is user-writable.
    case ":$PATH:" in
        *":$HOME/.local/bin:"*) ;;
        *) export PATH="$HOME/.local/bin:$PATH" ;;
    esac
    # These CLI packages install their platform binary during postinstall.
    run_cmd npm install --global --prefix "$HOME/.local" \
        --allow-scripts=@opencode/cli,bun,tree-sitter-cli "${packages[@]}"
}
