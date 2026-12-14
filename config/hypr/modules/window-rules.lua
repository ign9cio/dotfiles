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

-- A hanging scroll, distinct from regular terminals on workspace 2.
hl.window_rule({
    name = "fuji-scroll",
    match = { class = "^fuji-scroll$" },
    float = true,
    center = true,
    size = { "monitor_w * 0.84", "monitor_h * 0.82" },
    rounding = 0,
    border_size = 2,
})

hl.window_rule({
    name = "fuji-themes",
    match = { class = "^fuji-themes$" },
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

-- Only the solid btop scroll needs a custom border. Reuse its rule by accent.
local scroll_borders, active_scroll = {}, nil
local function apply_theme(accent, highlight)
    local color = "rgb(" .. accent .. ")"
    local border = color
    local scroll
    if highlight == "inlay" then
        border = { colors = { color, "rgb(393939)", "rgb(393939)", "rgb(393939)" }, angle = 0 }
    else
        scroll = scroll_borders[accent] or hl.window_rule({
            name = "fuji-scroll-border-" .. accent,
            match = { class = "^fuji-scroll$" },
            border_color = color .. " rgb(4c4c4c) " .. color .. " 90deg",
        })
        scroll_borders[accent] = scroll
    end
    hl.config({ general = { col = { active_border = border } } })
    if scroll == active_scroll then return end
    if active_scroll then active_scroll:set_enabled(false) end
    if scroll then scroll:set_enabled(true) end
    active_scroll = scroll
end

return { apply_theme = apply_theme }
