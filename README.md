# Dotfiles
Please make my life easier

## Installation

*   Git setup
    ```bash
    sh git-setup.sh # or whatever name you gave it
    ```
*   Dependencies
    ```bash
    sudo apt update
    sudo apt upgrade
    ```
    ```bash
    sudo apt install ansible curl ca-certificates python3 zsh vim fzf bat ripgrep neovim lua5.1 luarocks kitty golang eza neofetch btop cargo
    ```
*   Zellij
    ```bash
    cargo install --locked zellij
    ```
*   Ansible command
    ```bash
    ansible-playbook --become-user $(whoami) setup.yml
    ```
*   Set ZSH as default shell
    ```bash
    chsh -s $(which zsh)
    ```
*   Npm <br>
https://nodejs.org/en/download/package-manager

*   Docker <br>
https://docs.docker.com/engine/install/ubuntu/

## Extras

*   <a href="https://github.com/Nacho114/harpoon?tab=readme-ov-file#installation">Zellij Harpoon</a>

*   <a href="https://github.com/jesseduffield/lazygit?tab=readme-ov-file#ubuntu">Lazygit</a>

*   <a href="https://github.com/jesseduffield/lazydocker?tab=readme-ov-file#go-get">Lazydocker</a>

*   <a href="https://github.com/ryanoasis/nerd-fonts/releases/download/v3.2.1/FiraCode.zip">FiraCode nerd font</a>
