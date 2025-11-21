#!/bin/bash

set -euo pipefail
IFS=$'\n\t'

# --- Configuration ---
CONFIG_DIR="$HOME/.config"
DOTFILES_REPO="$HOME/sarcophagus/dotfiles" # Assuming dotfiles are here
PACMAN_PACKAGES_FILE="packages_pacman.txt"
YAY_PACKAGES_FILE="packages_yay.txt"
UNNECESSARY_PACKAGES_FILE="unnecessary_packages.txt"

# --- Logging ---
log() {
    echo -e "\033[1;32m[INFO]\033[0m $1"
}

warn() {
    echo -e "\033[1;33m[WARN]\033[0m $1"
}

error() {
    echo -e "\033[1;31m[ERROR]\033[0m $1" >&2
}

# --- Helper Functions ---
run_cmd() {
    log "Running: $*"
    if "$@"; then
        log "Successfully ran: $*"
    else
        error "Failed to run: $*"
        exit 1
    fi
}

create_symlink() {
    local src="$1"
    local dest="$2"
    if [ -e "$dest" ] || [ -L "$dest" ]; then
        warn "Removing existing $dest"
        run_cmd rm -rf "$dest"
    fi
    log "Creating symlink from $src to $dest"
    run_cmd ln -sf "$src" "$dest"
}

# --- Installation Modules ---

setup_system_basics() {
    log "Setting up basic system directories and configurations..."
    run_cmd mkdir -p "$HOME"/{principia,duoc,screenshots}
    log "Setting up git config..."
    run_cmd git config --global user.name "ign9cio"
    run_cmd git config --global user.email "ig.peralta@proton.me"
}

install_core_packages() {
    log "Updating system and installing core packages via pacman..."
    run_cmd sudo pacman -Syu --noconfirm

    if [ ! -f "$PACMAN_PACKAGES_FILE" ]; then
        error "Pacman packages file not found: $PACMAN_PACKAGES_FILE"
        exit 1
    fi

    local pacman_packages
    readarray -t pacman_packages < "$PACMAN_PACKAGES_FILE"

    if [ ${#pacman_packages[@]} -gt 0 ]; then
        run_cmd sudo pacman -S --noconfirm "${pacman_packages[@]}"
    else
        warn "No pacman packages listed in $PACMAN_PACKAGES_FILE"
    fi
}

remove_unnecessary_packages() {
    log "Removing unnecessary packages..."
    if [ ! -f "$UNNECESSARY_PACKAGES_FILE" ]; then
        error "Unnecessary packages file not found: $UNNECESSARY_PACKAGES_FILE"
        exit 1
    fi

    local unnecessary_packages
    readarray -t unnecessary_packages < "$UNNECESSARY_PACKAGES_FILE"

    for pkg in "${unnecessary_packages[@]}"; do
        if pacman -Qq "$pkg" &> /dev/null; then
            run_cmd sudo pacman -R --noconfirm "$pkg"
        else
            warn "$pkg not found, skipping removal."
        fi
    done
}

setup_docker() {
    log "Setting up Docker..."
    run_cmd sudo usermod -aG docker "$USER"
    run_cmd sudo systemctl enable --now docker
}

enable_system_services() {
    log "Enabling system services..."
    run_cmd sudo systemctl enable --now bluetooth
    # run_cmd systemctl --user enable --now hypridle.service
}

set_default_shell() {
    log "Setting ZSH as default shell..."
    local zsh_path
    zsh_path=$(which zsh)

    if grep -q "^$zsh_path$" /etc/shells; then
        if [ "$(basename "$SHELL")" != "zsh" ]; then
            run_cmd chsh -s "$zsh_path"
            log "Please log out and back in for the shell change to take effect."
        else
            log "ZSH is already the default shell."
        fi
    else
        warn "ZSH ($zsh_path) is not listed in /etc/shells. Cannot set ZSH as default using chsh."
    fi
}

install_yay_helper() {
    if ! command -v yay &> /dev/null; then
        log "Installing yay (AUR helper)..."
        local yay_dir="yay-bin"
        run_cmd git clone https://aur.archlinux.org/yay-bin.git "$yay_dir"
        (cd "$yay_dir" && run_cmd makepkg -si --noconfirm)
        run_cmd rm -rf "$yay_dir"
    else
        log "yay is already installed."
    fi
}

install_aur_packages() {
    if ! command -v yay &> /dev/null; then
        error "yay is not installed. Cannot install AUR packages."
        return 1
    fi

    log "Installing AUR packages via yay..."
    if [ ! -f "$YAY_PACKAGES_FILE" ]; then
        error "Yay packages file not found: $YAY_PACKAGES_FILE"
        exit 1
    fi

    local yay_packages
    readarray -t yay_packages < "$YAY_PACKAGES_FILE"

    if [ ${#yay_packages[@]} -gt 0 ]; then
        run_cmd yay -S --noconfirm "${yay_packages[@]}"
    else
        warn "No yay packages listed in $YAY_PACKAGES_FILE"
    fi
}

install_misc_tools() {
    log "Installing miscellaneous tools..."

    log "Installing lazydocker..."
    local lazydocker_install_script
    lazydocker_install_script=$(curl -fsSL https://raw.githubusercontent.com/jesseduffield/lazydocker/master/scripts/install_update_linux.sh)
    bash -c "$lazydocker_install_script"
    # Attempt to move to a system PATH, ignore if it fails
    sudo mv ~/.local/bin/lazydocker /usr/local/bin || warn "Could not move lazydocker to /usr/local/bin"
    run_cmd rm -rf ~/.local/bin/lazydocker # Clean up potentially lingering binary

    log "Installing Node.js via NVM..."
    local nvm_install_script
    nvm_install_script=$(curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh)
    bash -c "$nvm_install_script"
    # Source NVM for the current shell to use it immediately
    export NVM_DIR="$HOME/.nvm"
    [ -s "$NVM_DIR/nvm.sh" ] && . "$NVM_DIR/nvm.sh"
    if command -v nvm &> /dev/null; then
        run_cmd nvm install 22
        run_cmd node -v
    else
        error "NVM did not install correctly. Node.js not installed."
    fi


    log "Installing Starship prompt..."
    local starship_install_script
    starship_install_script=$(curl -sS https://starship.rs/install.sh)
    sh -c "$starship_install_script -- -y"

    log "Installing Atuin..."
    local atuin_install_script
    atuin_install_script=$(curl --proto '=https' --tlsv1.2 -LsSf https://setup.atuin.sh)
    bash -c "$atuin_install_script"

    log "Installing pnpm..."
    local pnpm_install_script=$(curl -fsSL https://get.pnpm.io/install.sh)
    bash -c "$pnpm_install_script"

    log "Installing Bun..."
    local bun_install_script=$(curl -fsSL https://bun.sh/install)
    bash -c "$bun_install_script"
}

configure_login_and_display() {
    log "Configuring login manager and display server autostart..."

    if pacman -Qq ly &> /dev/null; then
        log "Removing LY login manager..."
        run_cmd sudo pacman -R --noconfirm ly
    else
        log "LY login manager not found, skipping removal."
    fi

    # log "Setting up TTY auto-login..."
    # local autologin_conf_src="$DOTFILES_REPO/system/autologin.conf"
    # local autologin_conf_dest="/etc/systemd/system/getty@tty1.service.d/autologin.conf"
    # if [ -f "$autologin_conf_src" ]; then
    #     run_cmd sudo mkdir -p "$(dirname "$autologin_conf_dest")"
    #     run_cmd sudo cp -f "$autologin_conf_src" "$autologin_conf_dest"
    # else
    #     error "Autologin config file not found: $autologin_conf_src"
    # fi

    log "Setting up Hyprland autostart via systemd..."
    local hyprland_service_src="$DOTFILES_REPO/system/hyprland.service"
    local hyprland_service_dest="$CONFIG_DIR/systemd/user/hyprland.service"
     if [ -f "$hyprland_service_src" ]; then
        run_cmd mkdir -p "$(dirname "$hyprland_service_dest")"
        run_cmd ln -sf "$hyprland_service_src" "$hyprland_service_dest"
        run_cmd systemctl --user enable --now hyprland.service
    else
        error "Hyprland service file not found: $hyprland_service_src"
    fi
}

setup_user_services() {
    log "Setting up user-specific services..."

    log "Setting up Docker Notify..."
    local docker_notify_service_src="$DOTFILES_REPO/system/docker-notify.service"
    local docker_notify_service_dest="$CONFIG_DIR/systemd/user/docker-notify.service"
    local docker_notify_script="$DOTFILES_REPO/system/scripts/docker_notify.sh"
    if [ -f "$docker_notify_service_src" ] && [ -f "$docker_notify_script" ]; then
        run_cmd mkdir -p "$(dirname "$docker_notify_service_dest")"
        run_cmd ln -sf "$docker_notify_service_src" "$docker_notify_service_dest"
        run_cmd chmod +x "$docker_notify_script"
        run_cmd systemctl --user enable --now docker-notify.service
    else
        error "Docker Notify service or script not found. Skipping setup."
    fi


    log "Setting up SSH Agent and SSH Add services..."
    local ssh_agent_service_src="$DOTFILES_REPO/system/ssh-agent.service"
    local ssh_add_service_src="$DOTFILES_REPO/system/ssh-add.service"
    local ssh_agent_service_dest="$CONFIG_DIR/systemd/user/ssh-agent.service"
    local ssh_add_service_dest="$CONFIG_DIR/systemd/user/ssh-add.service"

    run_cmd mkdir -p "$(dirname "$ssh_agent_service_dest")"

    if [ -f "$ssh_agent_service_src" ]; then
        create_symlink "$ssh_agent_service_src" "$ssh_agent_service_dest"
        run_cmd systemctl --user enable --now ssh-agent.service
    else
        error "SSH Agent service file not found: $ssh_agent_service_src. Skipping setup."
    fi

     if [ -f "$ssh_add_service_src" ]; then
        create_symlink "$ssh_add_service_src" "$ssh_add_service_dest"
        run_cmd systemctl --user enable --now ssh-add.service
    else
        error "SSH Add service file not found: $ssh_add_service_src. Skipping setup."
    fi
}


setup_dotfiles() {
    log "Setting up dotfiles via symlinks..."

    # Ensure config directory exists
    run_cmd mkdir -p "$CONFIG_DIR"
    run_cmd mkdir -p "$CONFIG_DIR/systemd/user"

    # array of source-destination pairs (src:dest)
    declare -A symlinks=(
        ["$DOTFILES_REPO/config/zsh/zshrc"]="$HOME/.zshrc"
        ["$DOTFILES_REPO/config/starship/starship.toml"]="$CONFIG_DIR/starship.toml"
        ["$DOTFILES_REPO/config/nvim"]="$CONFIG_DIR/nvim"
        ["$DOTFILES_REPO/config/kitty"]="$CONFIG_DIR/kitty"
        ["$DOTFILES_REPO/config/zellij"]="$CONFIG_DIR/zellij"
        ["$DOTFILES_REPO/config/btop"]="$CONFIG_DIR/btop"
        ["$DOTFILES_REPO/config/atuin"]="$CONFIG_DIR/atuin"
        ["$DOTFILES_REPO/config/wofi"]="$CONFIG_DIR/wofi"
        ["$DOTFILES_REPO/theme"]="$HOME/.theme"
        ["$DOTFILES_REPO/scripts/sessionizer.sh"]="$HOME/.sessionizer.sh"
        ["$DOTFILES_REPO/scripts/wallpaper_changer.sh"]="$HOME/.wallpaper_changer.sh"
        ["$DOTFILES_REPO/config/hypr"]="$CONFIG_DIR/hypr"
        ["$DOTFILES_REPO/config/waybar"]="$CONFIG_DIR/waybar"
        ["$DOTFILES_REPO/config/dunst"]="$CONFIG_DIR/dunst"
        ["$DOTFILES_REPO/config/environment.d"]="$CONFIG_DIR/environment.d"
    )

    for src in "${!symlinks[@]}"; do
        dest="${symlinks[$src]}"
        # Check if source exists before creating symlink
        if [ -e "$src" ]; then
            create_symlink "$src" "$dest"
        else
            warn "Source file/directory not found for symlink: $src. Skipping."
        fi
    done

    log "Dotfiles setup complete!"
}

# --- Main Execution ---
main() {
    log "Starting dotfiles and system setup script..."

    # setup_system_basics
    # install_core_packages
    # setup_docker
    # enable_system_services
    # set_default_shell
    # install_yay_helper
    # install_aur_packages
    # install_misc_tools
    # configure_login_and_display
    # setup_user_services
    setup_dotfiles

    log "All setup steps completed!"
    log "Please consider logging out and back in for changes to take effect (especially shell changes and Docker group membership)."
}

main
