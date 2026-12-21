local layer = ...
-- Window rules and workspace assignment
-- See https://wiki.hypr.land/Configuring/Basics/Window-Rules/

-- Ignore maximize requests from apps. You'll probably like this.
layer.window_rule({
    name = "suppress-maximize",
    match = { class = ".*" },
    suppress_event = "maximize",
})

-- Fix some dragging issues with XWayland
layer.window_rule({
    name = "xwayland-dragging",
    match = {
        class = "^$",
        title = "^$",
        xwayland = true,
        float = true,
        fullscreen = false,
        pin = false,
    },
    no_focus = true,
})

layer.window_rule({
    name = "discord-popout-float",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    float = true,
})
layer.window_rule({
    name = "discord-popout-pin",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    pin = true,
})
layer.window_rule({
    name = "discord-popout-move",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    move = "55% 59%",
})
layer.window_rule({
    name = "discord-popout-size",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    size = "640 360",
})

layer.window_rule({
    name = "firefox-pip-float",
    match = { class = "^(firefox)$", initial_title = "^(Picture-in-Picture)$" },
    float = true,
})
layer.window_rule({
    name = "firefox-pip-pin",
    match = { class = "^(firefox)$", initial_title = "^(Picture-in-Picture)$" },
    pin = true,
})
layer.window_rule({
    name = "firefox-pip-move",
    match = { class = "^(firefox)$", initial_title = "^(Picture-in-Picture)$" },
    move = "(monitor_w-window_w-15) (monitor_h-window_h-15)",
})
layer.window_rule({
    name = "firefox-pip-size",
    match = { class = "^(firefox)$", initial_title = "^(Picture-in-Picture)$" },
    size = "640 360",
})

layer.window_rule({
    name = "firefox-workspace",
    match = { class = "^(firefox)$" },
    workspace = "1",
})
layer.window_rule({
    name = "kitty-workspace",
    match = { class = "^(kitty)$" },
    workspace = "3",
})
layer.window_rule({
    name = "opencode-desktop-workspace",
    match = { class = "^ai[.]opencode[.]desktop$" },
    workspace = "2",
})
layer.window_rule({
    name = "discord-workspace",
    match = { class = "^(discord)$" },
    workspace = "5",
})
layer.window_rule({
    name = "whatsapp-workspace",
    match = { initial_title = "^(WhatsApp.*)$" },
    workspace = "4",
})
layer.window_rule({
    name = "youtube-music-workspace",
    match = { initial_title = "^(YouTube Music)$" },
    workspace = "5",
})
layer.window_rule({
    name = "youtube-workspace",
    match = { initial_title = "^(YouTube.*)$" },
    workspace = "5",
})
