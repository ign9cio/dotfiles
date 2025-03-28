# CREATE DIRECTORIES
mkdir ~/principia
mkdir ~/duoc
mkdir ~/screenshots

# SET UP GIT
git config --global user.name ign9cio
git config --global user.email ig.peralta@proton.me

# INSTALL THINGS
sudo pacman -S ansible zsh fzf ripgrep neovim kitty go eza neofetch btop dbeaver docker docker-compose zellij lazygit ttf-firacode-nerd ttf-font-awesome wofi discord unzip wl-clipboard xdg-desktop-portal xdg-desktop-portal-wlr man tldr ghostty spotify-launcher

# ZSH AS DEFAULT
chsh -s /usr/bin/zsh

# LAZYDOCKER
curl https://raw.githubusercontent.com/jesseduffield/lazydocker/master/scripts/install_update_linux.sh | bash
sudo mv ~/.local/bin/lazydocker /usr/local/bin
sudo rmdir ~/.local/bin

# NODE
curl -o- https://raw.githubusercontent.com/nvm-sh/nvm/v0.40.0/install.sh | bash
export NVM_DIR="$HOME/.nvm"
[ -s "$NVM_DIR/nvm.sh" ] && \. "$NVM_DIR/nvm.sh"
[ -s "$NVM_DIR/bash_completion" ] && \. "$NVM_DIR/bash_completion"
nvm install 22
node -v
npm -v

# STARSHIP
curl -sS https://starship.rs/install.sh | sh

# ATUIN
curl --proto '=https' --tlsv1.2 -LsSf https://setup.atuin.sh | sh
