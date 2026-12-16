def verify(guest, full):
    guest.run("systemctl is-active docker; systemctl is-active tailscaled || { tail -18 ~/install.log; exit 1; }; "
              "systemctl --user is-active ssh-agent; grep -q 'sudo tailscale up' ~/install.log")
    guest.run("pacman -Q docker docker-compose lazydocker openssh tailscale; "
              "for unit in ssh-agent ssh-add opencode; do test -f ~/.config/systemd/user/$unit.service; done; "
              "test -s ~/.config/dotfiles/opencode.env; systemctl --user is-active opencode; "
              "test -x ~/.local/bin/tailscale-routes; test -f ~/.config/tailscale/routes.conf; "
              "test -f ~/.config/opencode/skills/tailscale-routes/SKILL.md")
    if full:
        guest.run("pacman -Q bluez bluez-utils alsa-ucm-conf pipewire-audio pipewire-alsa pipewire-pulse wireplumber; "
                  "systemctl is-enabled bluetooth.service; "
                  "systemctl --user is-active pipewire.socket pipewire-pulse.socket wireplumber.service; "
                  "test -f ~/.config/systemd/user/docker-notify.service; "
                  "test -f ~/.config/systemd/user/docker-notify.sh")
    else:
        guest.run("test ! -L ~/.config/systemd/user/docker-notify.service; "
                  "test ! -L ~/.config/systemd/user/docker-notify.sh")
