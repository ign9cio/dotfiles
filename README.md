# Dotfiles
Please make my life easier

## Commands
* Update
    ```bash
    sudo apt update
    sudo apt upgrade
    ```
* Dependencies
    ```bash
    sudo apt install ansible python3 python3-venv zsh fzf bat ripgrep neovim lua5.1 luarocks kitty golang eza neofetch btop git curl
    ```
* Clone the repo
    ```bash
    git clone git@github.com:ign9cio/dotfiles.git
    ```
* Ansible playbook
    ```bash
    ansible-playbook --become-user $(whoami) setup.yml
    ```
* Run Install script
    ```bash
    sh script/install.sh
    ```
