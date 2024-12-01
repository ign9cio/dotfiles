# Dotfiles
Please make my life easier

## Commands
* Setup Pacman
    ```bash
    sudo pacman -Sy
    sudo pacman-key --init
    sudo pacman-key --populate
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
