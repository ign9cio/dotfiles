# CREATE DIRECTORIES
mkdir ~/principia
mkdir ~/duoc
mkdir ~/screenshots

# SET UP GIT
git config --global user.name ign9cio
git config --global user.email ig.peralta@proton.me

# INSTALL THINGS
sudo pacman -S ansible \
    zsh \
    fzf \
    pavucontrol \
    ripgrep \
    neovim \
    eza \
    neofetch \
    btop \
    dbeaver \
    docker \
    docker-compose \
    zellij \
    lazygit \
    noto-fonts-cjk \
    ttf-firacode-nerd \
    ttf-font-awesome \
    wofi \
    bluez \
    bluez-utils \
    bluetui \
    discord \
    unzip \
    wl-clipboard \
    spotify-launcher \
    power-profiles-daemon \
    brightnessctl \
    hyprpaper \
    inotify-tools \
    waybar \
    hyprlock \
    fprintd

# DOCKER THINGY
sudo usermod -aG docker $USER

# ENABLE SERVICE
sudo systemctl enable docker
sudo systemctl enable bluetooth

# ZSH AS DEFAULT
chsh -s /usr/bin/zsh

# LAZYDOCKER
curl https://raw.githubusercontent.com/jesseduffield/lazydocker/master/scripts/install_update_linux.sh | bash
sudo mv ~/.local/bin/lazydocker /usr/local/bin
sudo rmdir ~/.local/bin

# YAY
git clone https://aur.archlinux.org/yay-bin.git
cd yay-bin
makepkg -si
cd ..
rm -rf yay-bin

# NODE
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.3/install.sh | bash
\. "$HOME/.nvm/nvm.sh"
nvm install 22
node -v

# STARSHIP
curl -sS https://starship.rs/install.sh | sh

# ATUIN
curl --proto '=https' --tlsv1.2 -LsSf https://setup.atuin.sh | sh
