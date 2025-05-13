#!/bin/bash

set -euo pipefail
IFS=$'\n\t'

CONFIG_DIR="$HOME/.config"
DOTFILES_DIR="$HOME/sarcophagus/dotfiles"

log() {
    echo -e "\033[1;32m[INFO]\033[0m $1"
}

run_cmd() {
    "$@" || { echo "[ERROR] Failed to run: $*"; exit 1; }
}

create_directories() {
    log "Creating directories..."
    mkdir -p "$HOME"/{principia,duoc,screenshots}
}

setup_git() {
    log "Setting up git..."
    git config --global user.name "ign9cio"
    git config --global user.email "ig.peralta@proton.me"
}

install_packages() {
    log "Installing packages via pacman..."
    sudo pacman -Syu --noconfirm
    sudo pacman -S --noconfirm \
        ansible jq zsh fzf pavucontrol ripgrep neovim eza \
        neofetch btop dbeaver docker docker-compose zellij \
        lazygit noto-fonts-cjk ttf-firacode-nerd ttf-font-awesome \
        wofi bluez bluez-utils bluetui discord unzip wl-clipboard \
        spotify-launcher power-profiles-daemon brightnessctl \
        hyprpaper inotify-tools waybar hyprlock hypridle fprintd
}

setup_docker() {
    log "Setting up Docker..."
    sudo usermod -aG docker "$USER"
    sudo systemctl enable --now docker
}

enable_services() {
    log "Enabling services..."
    sudo systemctl enable --now bluetooth
    systemctl --user enable --now hypridle.service
}

set_zsh_default() {
    log "Setting ZSH as default shell..."
    chsh -s "$(which zsh)"
}

install_lazydocker() {
    log "Installing lazydocker..."
    curl -fsSL https://raw.githubusercontent.com/jesseduffield/lazydocker/master/scripts/install_update_linux.sh | bash
    sudo mv ~/.local/bin/lazydocker /usr/local/bin || true
    rm -rf ~/.local/bin
}

install_yay() {
    log "Installing yay (AUR helper)..."
    git clone https://aur.archlinux.org/yay-bin.git
    (cd yay-bin && makepkg -si --noconfirm)
    rm -rf yay-bin
}

install_postman() {
    log "Installing Postman..."
    yay -S --noconfirm postman-bin
}

install_node() {
    log "Installing Node.js via NVM..."
    curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh | bash
    export NVM_DIR="$HOME/.nvm"
    [ -s "$NVM_DIR/nvm.sh" ] && . "$NVM_DIR/nvm.sh"
    nvm install 22
    node -v
}

install_starship() {
    log "Installing Starship prompt..."
    curl -sS https://starship.rs/install.sh | sh -s -- -y
}

install_atuin() {
    log "Installing Atuin..."
    curl --proto '=https' --tlsv1.2 -LsSf https://setup.atuin.sh | sh
}

remove_ly() {
    log "Removing LY login manager..."
    sudo pacman -R --noconfirm ly
}

setup_autologin() {
    log "Setting up TTY auto-login..."
    sudo cp -f "$DOTFILES_DIR/system/autologin.conf" "/etc/systemd/system/getty@tty1.service.d/autologin.conf"
}

fix_fprintd_restart() {
    log "Fixing fprintd service restart behavior..."
    sudo cp -f "$DOTFILES_DIR/system/fprintd.override.conf" "/etc/systemd/system/fprintd.service.d/override.conf"
}

autostart_hyprland() {
    log "Setting up Hyprland autostart via systemd..."
    sudo ln -sf "$DOTFILES_DIR/system/hyprland.service" "$CONFIG_DIR/systemd/user/hyprland.service"
    systemctl --user enable --now hyprland.service
}

setup_docker_notify() {
    log "Setting up Docker Notify..."
    sudo ln -sf "$DOTFILES_DIR/system/docker-notify.service" "$CONFIG_DIR/systemd/user/docker-notify.service"
    chmod +x "$DOTFILES_DIR/system/scripts/docker_notify.sh"
    systemctl --user enable --now docker-notify.service
}

setup_ssh_services() {
    log "Setting up SSH Agent and SSH Add services..."
    sudo ln -sf "$DOTFILES_DIR/system/ssh-agent.service" "$CONFIG_DIR/systemd/user/ssh-agent.service"
    sudo ln -sf "$DOTFILES_DIR/system/ssh-add.service" "$CONFIG_DIR/systemd/user/ssh-add.service"
    systemctl --user enable --now ssh-agent.service
    systemctl --user enable --now ssh-add.service
}

create_symlink() {
  local src="$1"
  local dest="$2"
  if [ -e "$dest" ]; then
    echo "Removing existing $dest"
    rm -rf "$dest"
  fi
  echo "Creating symlink from $src to $dest"
  ln -sf "$src" "$dest"
}

setup_dotfiles() {
  # array of source-destination pairs (src:dest)
  declare -A symlinks=(
    ["$DOTFILES_DIR/config/zsh/zshrc"]="$HOME/.zshrc"
    ["$DOTFILES_DIR/config/starship/starship.toml"]="$CONFIG_DIR/starship.toml"
    ["$DOTFILES_DIR/config/nvim"]="$CONFIG_DIR/nvim"
    ["$DOTFILES_DIR/config/kitty"]="$CONFIG_DIR/kitty"
    ["$DOTFILES_DIR/config/zellij"]="$CONFIG_DIR/zellij"
    ["$DOTFILES_DIR/config/btop"]="$CONFIG_DIR/btop"
    ["$DOTFILES_DIR/config/atuin"]="$CONFIG_DIR/atuin"
    ["$DOTFILES_DIR/config/wofi"]="$CONFIG_DIR/wofi"
    ["$DOTFILES_DIR/scripts/sessionizer.sh"]="$HOME/.sessionizer.sh"
    ["$DOTFILES_DIR/config/hypr"]="$CONFIG_DIR/hypr"
    ["$DOTFILES_DIR/config/waybar"]="$CONFIG_DIR/waybar"
    ["$DOTFILES_DIR/config/dunst"]="$CONFIG_DIR/dunst"
  )

  for src in "${!symlinks[@]}"; do
    dest="${symlinks[$src]}"
    create_symlink "$src" "$dest"
  done

  log "Dotfiles setup complete!"
}


main() {
    # create_directories
    # setup_git
    # install_packages
    # setup_docker
    # enable_services
    # set_zsh_default
    # install_lazydocker
    # install_yay
    # install_postman
    # install_node
    # install_starship
    # install_atuin
    # remove_ly
    setup_autologin
    fix_fprintd_restart
    autostart_hyprland
    setup_docker_notify
    setup_ssh_services
    setup_dotfiles

    log "Setup complete!"
}

main
