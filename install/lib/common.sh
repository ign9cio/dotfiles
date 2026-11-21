#!/usr/bin/env bash

log() { printf '[INFO] %s\n' "$*"; }
warn() { printf '[WARN] %s\n' "$*" >&2; }
die() { printf '[ERROR] %s\n' "$*" >&2; exit 1; }

run_cmd() {
    if "$DRY_RUN"; then
        printf '[DRY-RUN] '
    else
        printf '[RUN] '
    fi
    printf '%q ' "$@"
    printf '\n'
    if ! "$DRY_RUN"; then
        "$@"
    fi
}

contains() {
    local wanted="$1" value
    shift
    for value in "$@"; do
        [[ "$value" != "$wanted" ]] || return 0
    done
    return 1
}

require_command() {
    command -v "$1" >/dev/null 2>&1 || die "Required command not found: $1"
}

require_systemd() {
    if "$DRY_RUN"; then
        log "Activation will require systemd and a running user manager."
        return
    fi
    [[ -d /run/systemd/system ]] || die "Activation requires systemd. On WSL, enable systemd in /etc/wsl.conf and restart the distro first."
    systemctl --user show-environment >/dev/null || die "No user systemd manager. Run from a normal login session, not sudo."
}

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

OPENCODE_INSTALLED=false
install_opencode() {
    if ! "$OPENCODE_INSTALLED"; then
        install_npm_manifest "$INSTALL_DIR/packages_opencode.txt"
        OPENCODE_INSTALLED=true
    fi
}

create_symlink() {
    local src="$1" dest="$2"
    if [[ ! -e "$src" ]]; then
        warn "Source not found; skipping: $src"
        return
    fi
    if [[ -L "$dest" && "$(readlink -f -- "$dest")" == "$(readlink -f -- "$src")" ]]; then
        log "Already linked: $dest"
        return
    fi
    run_cmd mkdir -p "$(dirname -- "$dest")"
    if [[ -e "$dest" || -L "$dest" ]]; then
        local backup="${dest}.bak.$(date +%Y%m%d%H%M%S).$$"
        warn "Preserving existing $dest as $backup"
        run_cmd mv -- "$dest" "$backup"
    fi
    run_cmd ln -s -- "$src" "$dest"
}

link_user_unit() {
    create_symlink "$DOTFILES_REPO/config/systemd/user/$1" "$CONFIG_DIR/systemd/user/$1"
}
