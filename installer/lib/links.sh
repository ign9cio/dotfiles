#!/usr/bin/env bash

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
    local source=${2:-$REPO/config/systemd/user}/$1
    # systemctl can point *.wants/ directly at a checkout or the installed
    # package. Follow the user unit when switching between those two modes.
    for enabled in "$CONFIG_DIR"/systemd/user/*.wants/"$1"; do
        [[ -L "$enabled" ]] || continue
        target=$(readlink -- "$enabled")
        if [[ $target == "$REPO/config/systemd/user/$1" ||
              ( -L $dest && $target == "$(readlink -- "$dest")" ) ]]; then
            create_symlink "$source" "$enabled"
        fi
    done
    create_symlink "$source" "$dest"
}

retire_link() {
    local dest=$1
    shift
    if [[ -L $dest ]] && contains "$(readlink -- "$dest")" "$@"; then
        run_cmd rm -- "$dest"
    fi
}
