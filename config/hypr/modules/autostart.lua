-- Autostart: user services, session daemons caelestia relies on, and the shell.
hl.on("hyprland.start", function()
    hl.exec_cmd("systemctl --user start hyprland-session.target")

    -- Auth / keyring
    hl.exec_cmd("gnome-keyring-daemon --start --components=secrets")
    hl.exec_cmd("/usr/lib/polkit-gnome/polkit-gnome-authentication-agent-1")

    -- Clipboard history (caelestia's clipboard picker needs this)
    hl.exec_cmd("wl-paste --type text --watch cliphist store")
    hl.exec_cmd("wl-paste --type image --watch cliphist store")

    -- Location (caelestia weather) and bluetooth media keys
    hl.exec_cmd("/usr/lib/geoclue-2.0/demos/agent")
    hl.exec_cmd("mpris-proxy")

    -- The shell
    hl.exec_cmd("caelestia shell -d")
end)

-- Stop the session on shutdown so bound services don't linger.
hl.on("hyprland.shutdown", function()
    os.execute("systemctl --user stop hyprland-session.target && sleep 0.1")
end)
