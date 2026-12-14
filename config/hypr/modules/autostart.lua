-- Publish the compositor environment before starting graphical user services.
hl.on("hyprland.start", function()
    hl.exec_cmd("~/.config/scripts/fuji session start")
end)
hl.on("config.reloaded", function()
    hl.exec_cmd("~/.config/scripts/fuji refresh")
end)

-- Defer low-priority toasts only on the active fullscreen workspace.
local fullscreen = false
local function notification_mode()
    local workspace = hl.get_active_workspace()
    local active = workspace ~= nil and workspace.has_fullscreen
    if active == fullscreen then return end
    fullscreen = active
    hl.exec_cmd("gapplication action local.fuji.Notifications fullscreen " .. tostring(active))
end
hl.on("window.fullscreen", notification_mode)
hl.on("workspace.active", notification_mode)
hl.on("window.active", notification_mode)
hl.on("monitor.focused", notification_mode)

-- Queue teardown without blocking the compositor on Wayland clients.
hl.on("hyprland.shutdown", function()
    os.execute("systemctl --user --no-block stop hyprland-session.target")
end)
