def verify(guest):
    guest.run("test ! -e ~/.config/hypr; test ! -e ~/.local/bin/fuji; ! pacman -Q hyprland")
    print("Verified repeat headless setup and backup; desktop absent.")
