# Dotfiles
Please make my life easier

## Setting up
*   Git stuff and SSH key
    ```bash
    !#/bin/bash
    read -p 'Enter your github username: ' name
    read -p 'Enter your email: ' email
    if [ ! -d "$HOME/.ssh" ]; then
        mkdir "$HOME/.ssh"
    fi
    echo "Setting up git config"
    git config --global user.name "$name"
    git config --global user.email "$email"
    ssh-keygen -t ed25519 -C "$email" -f "$HOME/.ssh/github"
    echo 'SSH key generated successfully'
    echo eval $(ssh-agent -s) #this might not work (unluko)
    ssh-add "$HOME/.ssh/github"
    echo 'SSH key added successfully'
    cat "$HOME/.ssh/github.pub"

*   Update and install packages
    ```bash
    sudo apt update
    sudo apt upgrade
    ```
    ```bash
    sudo apt install ansible curl ca-certificates python3 python3-venv zsh fzf bat ripgrep neovim lua5.1 luarocks kitty golang eza neofetch btop
    ```
    ```bash
    sudo snap install zellij --classic # or something like that :P
    ```
*   Run ansible playbook
    ```bash
    ansible-playbook --become-user $(whoami) setup.yml
    ```
*   Set ZSH as default shell
    ```bash
    chsh -s $(which zsh)
    ```
*   Build Bat cache
    ```bash
    bat cache --build
    ```
*   Npm <br>
https://nodejs.org/en/download/package-manager
*   Docker <br>
https://docs.docker.com/engine/install/ubuntu/

## Extras

*   <a href="https://github.com/jesseduffield/lazygit?tab=readme-ov-file#ubuntu">Lazygit</a>

*   <a href="https://github.com/jesseduffield/lazydocker?tab=readme-ov-file#go-get">Lazydocker</a>

*   <a href="https://github.com/ryanoasis/nerd-fonts/releases/download/v3.2.1/CascadiaCode.zip">Caskaydia Nerd Font Mono</a>
