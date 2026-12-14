-- Publish the compositor environment before starting graphical user services.
hl.on("hyprland.start", function()
    hl.exec_cmd("~/.config/scripts/fuji session start")
end)
hl.on("config.reloaded", function()
    hl.exec_cmd("~/.config/scripts/fuji refresh")
end)

-- Queue teardown without blocking the compositor on Wayland clients.
hl.on("hyprland.shutdown", function()
    os.execute("systemctl --user --no-block stop hyprland-session.target")
end)
