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

create_symlink() {
    local src="$1" dest="$2" backup
    if [[ ! -e "$src" ]] && ! "$DRY_RUN"; then
        die "Missing configuration: $src"
    fi
    if [[ -L "$dest" && "$(readlink -- "$dest")" == "$src" ]]; then
        log "Already linked: $dest"
        return
    fi
    run_cmd mkdir -p "$(dirname -- "$dest")"
    if [[ -e "$dest" && ! -L "$dest" ]]; then
        backup="$dest.bak.$(date +%Y%m%d-%H%M%S)"
        [[ ! -e "$backup" && ! -L "$backup" ]] || die "Backup already exists: $backup"
        run_cmd mv -T -- "$dest" "$backup"
    fi
    run_cmd ln -sfnT -- "$src" "$dest"
}

link_user_unit() {
    local dest="$CONFIG_DIR/systemd/user/$1" enabled target
    # systemctl can point *.wants/ directly at a checkout or the installed
    # package. Follow the user unit when switching between those two modes.
    for enabled in "$CONFIG_DIR"/systemd/user/*.wants/"$1"; do
        [[ -L "$enabled" ]] || continue
        target=$(readlink -- "$enabled")
        if [[ $target == "$REPO/config/systemd/user/$1" ||
              ( -L $dest && $target == "$(readlink -- "$dest")" ) ]]; then
            create_symlink "$SOURCE/config/systemd/user/$1" "$enabled"
        fi
    done
    create_symlink "$SOURCE/config/systemd/user/$1" "$dest"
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
