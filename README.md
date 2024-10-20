# Dotfiles
Please make my life easier

## Commands
* Update
    ```bash
    sudo apt update
    sudo apt upgrade
    sudo apt install git
    ```
* Clone the repo (setup SSH key before this)
    ```bash
    git clone git@github.com:ign9cio/dotfiles.git
    ```
* Run Install script (in scripts directory)
    ```bash
    bash install.sh
    ```
* Ansible playbook
    ```bash
    ansible-playbook --become-user $(whoami) setup.yml
    ```
* LOG OUT and install pop shell (in scripts directory)
    ```bash
    bash pop_shell.sh
    ```
* Install gnome extensions
    - <a href="https://extensions.gnome.org/extension/1460/vitals/">Vitals</a>
    - <a href="https://extensions.gnome.org/extension/16/auto-move-windows/">Auto Move Windows</a>
    - <a href="https://extensions.gnome.org/extension/5090/space-bar/">Space Bar</a>
* Load gnome config
    ```bash
    dconf load / < gnome/$(hostname).conf
    ```
* Fira Code Nerd Font
    - <a href="https://www.nerdfonts.com/font-downloads">Nerd fonts</a>

