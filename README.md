# Dotfiles
Please make my life easier

## Commands
*   Update
    ```bash
    sudo apt update
    sudo apt upgrade
    ```
*   Dependencies
    ```bash
    sudo apt install ansible python3 python3-venv zsh fzf bat ripgrep neovim lua5.1 luarocks kitty golang eza neofetch btop git curl
    ```
*   Git setup
    ```bash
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
    eval $(ssh-agent -s) #this might not work (unluko)
    ssh-add "$HOME/.ssh/github"
    echo "SSH key added successfully"
    cat "$HOME/.ssh/github.pub"
    ```
*   Clone the repo
    ```bash
    git clone git@github.com:ign9cio/dotfiles.git
    ```
*   Ansible playbook
    ```bash
    ansible-playbook --become-user $(whoami) setup.yml
    ```
*   Set ZSH as default shell
    ```bash
    chsh -s $(which zsh)
    ```
*   Build Bat cache
    ```bash
    batcat cache --build
    ```
*   Install starship
    ```bash
    curl -sS https://starship.rs/install.sh | sh
    ```
*   Install Atuin
    ```bash
    bash <(curl --proto '=https' --tlsv1.2 -sSf https://setup.atuin.sh)
    ```

## Links
*   <a href="https://nodejs.org/en/download/package-manager">Node</a>

*   <a href="https://docs.docker.com/engine/install/ubuntu/">Docker</a>

*   <a href="https://github.com/jesseduffield/lazygit?tab=readme-ov-file#ubuntu">Lazygit</a>

*   <a href="https://github.com/jesseduffield/lazydocker?tab=readme-ov-file#go-get">Lazydocker</a>

*   <a href="https://github.com/zellij-org/zellij/releases">Zellij</a>

