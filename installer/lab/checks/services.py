def verify(guest, full):
    guest.run("pacman -Q docker docker-compose lazydocker openssh tailscale; "
              "for unit in ssh-agent ssh-add opencode; do test -f ~/.config/systemd/user/$unit.service; done; "
              "test -s ~/.config/dotfiles/opencode.env")
    if full:
        guest.run("test -f ~/.config/systemd/user/docker-notify.service; "
                  "test -f ~/.config/systemd/user/docker-notify.sh")
    else:
        guest.run("test ! -L ~/.config/systemd/user/docker-notify.service; "
                  "test ! -L ~/.config/systemd/user/docker-notify.sh")
