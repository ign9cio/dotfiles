-- Window rules and workspace assignment
-- See https://wiki.hypr.land/Configuring/Basics/Window-Rules/

hl.window_rule({
    name = "discord-popout-float",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    float = true,
})
hl.window_rule({
    name = "discord-popout-pin",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    pin = true,
})
hl.window_rule({
    name = "discord-popout-move",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    move = "55% 59%",
})
hl.window_rule({
    name = "discord-popout-size",
    match = { class = "^(discord)$", initial_title = "^(Discord Popout)$" },
    size = "640 360",
})

-- Auto move
hl.window_rule({
    name = "firefox-workspace",
    match = { class = "^(firefox)$" },
    workspace = "1",
})
hl.window_rule({
    name = "kitty-workspace",
    match = { class = "^(kitty)$" },
    workspace = "2",
})
hl.window_rule({
    name = "opencode-desktop-workspace",
    match = { class = "^ai[.]opencode[.]desktop$" },
    workspace = "3",
})
hl.window_rule({
    name = "discord-workspace",
    match = { class = "^(discord)$" },
    workspace = "4",
})
hl.window_rule({
    name = "whatsapp-workspace",
    match = { initial_title = "^(WhatsApp.*)$" },
    workspace = "4",
})
hl.window_rule({
    name = "youtube-music-workspace",
    match = { initial_title = "^(YouTube Music)$" },
    workspace = "5",
})
hl.window_rule({
    name = "youtube-workspace",
    match = { initial_title = "^(YouTube.*)$" },
    workspace = "5",
})

-- Ignore maximize requests from apps. You'll probably like this.
hl.window_rule({
    name = "suppress-maximize",
    match = { class = ".*" },
    suppress_event = "maximize",
})

-- Fix some dragging issues with XWayland
hl.window_rule({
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

hl.window_rule({
    name = "fuji-windows",
    match = { class = "^fuji-(monitor|launcher|controls|portal|clipboard|auth)$" },
    float = true,
    pin = true,
    center = true,
    dim_around = true,
    animation = "popin 96%",
})

hl.window_rule({
    name = "fuji-calendar",
    match = { class = "^fuji-controls$", initial_title = "^Calendar$" },
    animation = "slide top",
})

hl.window_rule({
    name = "fuji-inbox",
    match = { class = "^fuji-notifications$" },
    float = true,
    move = "(monitor_w-window_w-15) (monitor_h-window_h-15)",
    border_size = 0,
    no_shadow = true,
    animation = "slide bottom",
})

-- Focus follows the pointer, so dismiss history on workspace changes instead.
hl.on("workspace.active", function()
    local inbox = hl.get_window("class:^fuji-notifications$")
    if inbox and inbox.mapped then
        hl.dispatch(hl.dsp.window.close({ window = "address:" .. inbox.address }))
    end
end)

hl.layer_rule({
    name = "fuji-toast",
    match = { namespace = "^fuji-notifications$" },
    animation = "slide right",
})

hl.layer_rule({
    name = "fuji-level",
    match = { namespace = "^fuji-osd$" },
    animation = "fade",
})

hl.layer_rule({
    name = "fuji-capture",
    match = { namespace = "^fuji-region$" },
    no_anim = true,
})

hl.window_rule({
    name = "scratchpad-anim",
    match = { workspace = "s[true]" },
    animation = "slide top",
})

local function apply_theme(accent)
    hl.config({ general = { col = { active_border = "rgb(" .. accent .. ")" } } })
end

return { apply_theme = apply_theme }
