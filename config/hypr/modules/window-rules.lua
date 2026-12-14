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

-- Waybar's terminal controls
hl.window_rule({
    name = "desktop-controls-float",
    match = { class = "^(wlctl|bluetui|wiremix)$" },
    float = true,
    center = true,
    size = "820 520",
})

hl.window_rule({
    name = "fuji-windows",
    match = { class = "^fuji-(themes|monitor)$" },
    float = true,
    center = true,
    dim_around = true,
})

hl.layer_rule({
    name = "fuji-launcher",
    match = { namespace = "^rofi$" },
    dim_around = true,
})

hl.window_rule({
    name = "scratchpad-anim",
    match = { workspace = "s[true]" },
    animation = "slide top",
})

local function apply_theme(accent, highlight)
    local color = "rgb(" .. accent .. ")"
    local border = color
    if highlight == "inlay" then
        border = { colors = { color, "rgb(393939)", "rgb(393939)", "rgb(393939)" }, angle = 0 }
    end
    hl.config({ general = { col = { active_border = border } } })
end

return { apply_theme = apply_theme }
