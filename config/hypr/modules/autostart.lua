local settings = require("modules/settings")

-- Autostart: start the systemd graphical session (which pulls in user
-- services such as waybar.service) and the wallpaper daemon.
hl.on("hyprland.start", function()
    hl.exec_cmd("systemctl --user start hyprland-session.target")
    hl.exec_cmd("hyprpaper")
    hl.exec_cmd("~/.config/scripts/fuji refresh")
end)
hl.on("config.reloaded", function()
    hl.exec_cmd("~/.config/scripts/fuji refresh")
end)

hl.on("monitor.added", function()
    hl.exec_cmd("~/.config/scripts/fuji sync")
end)
local function sync_views()
    if not settings.fixed then hl.exec_cmd("~/.config/scripts/fuji sync") end
end
for _, event in ipairs({ "workspace.active", "workspace.move_to_monitor" }) do
    hl.on(event, sync_views)
end

-- Stop the session on shutdown so bound services (waybar) don't linger.
hl.on("hyprland.shutdown", function()
    os.execute("systemctl --user stop hyprland-session.target && sleep 0.1")
end)
