-- Autostart (equivalent to exec-once)
hl.on("hyprland.start", function()
    hl.exec_cmd("waybar & hyprpaper")
end)
