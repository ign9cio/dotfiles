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
    name = "dbeaver-workspace",
    match = { class = "^(DBeaver)$" },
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

-- DBeaver loading screen fix
hl.window_rule({
    name = "dbeaver-loading-workspace",
    match = { title = "^(Dbeaver)$" },
    workspace = "3",
})
hl.window_rule({
    name = "dbeaver-loading-float",
    match = { title = "^(Dbeaver)$" },
    float = true,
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

-- Fixed themes override the workspace rules for every window on every output.
local settings = require("modules/settings")
local workspace_inlays, fixed_borders, scroll_borders = {}, {}, {}
local style = "solid"

-- A narrow accent on the left fades into the same charcoal as the picker frame.
local function borders(accent, rule)
    local color = "rgb(" .. accent .. ")"
    rule.border_color = rule.border_color or color .. " rgba(4c4c4caa)"
    local solid = hl.window_rule(rule)
    local inlay = hl.window_rule({
        name = rule.name .. "-inlay",
        match = rule.match,
        enabled = false,
        border_color = color .. " rgb(393939) rgb(393939) rgb(393939) 0deg rgba(4c4c4caa)",
    })
    return { solid = solid, inlay = inlay }
end

for workspace = 1, 5 do
    local view = tostring(workspace)
    workspace_inlays[workspace] = borders(settings.accents[view], {
        name = "fuji-border-" .. view,
        match = { workspace = view },
    }).inlay
end
for view, accent in pairs(settings.accents) do
    fixed_borders[view] = borders(accent, {
        name = "fuji-fixed-" .. view,
        match = { class = ".*" },
        enabled = false,
    })
end
for view, accent in pairs(settings.accents) do
    scroll_borders[view] = borders(accent, {
        name = "fuji-scroll-border-" .. view,
        match = { class = "^fuji-scroll$" },
        enabled = false,
        border_color = ("rgb(%s) rgb(4c4c4c) rgb(%s) 90deg"):format(accent, accent),
    })
end

-- Special workspaces inherit the print of the desktop below them.
local current_border
local function color_scroll(monitor)
    local border = scroll_borders[settings.view(monitor)][style]
    if border == current_border then return end
    if current_border then current_border:set_enabled(false) end
    border:set_enabled(true)
    current_border = border
end

-- Called by `fuji` on theme or style changes, login, reload and calendar rollover.
function settings.pin(view, highlight)
    local fixed = settings.accents[view] and view or nil
    local next_style = highlight == "inlay" and "inlay" or "solid"
    if fixed == settings.fixed and style == next_style then return end
    if settings.fixed then fixed_borders[settings.fixed][style]:set_enabled(false) end
    if style ~= next_style then
        style = next_style
        for _, rule in ipairs(workspace_inlays) do
            rule:set_enabled(style == "inlay")
        end
    end
    settings.fixed = fixed
    if fixed then fixed_borders[fixed][style]:set_enabled(true) end
    color_scroll(hl.get_active_monitor())
end

hl.on("workspace.special_active", function(workspace, monitor)
    if workspace then color_scroll(monitor) end
end)
hl.on("monitor.focused", function(monitor)
    if monitor.active_special_workspace then color_scroll(monitor) end
end)

-- A hanging scroll, distinct from regular terminals on workspace 02.
hl.window_rule({
    name = "fuji-scroll",
    match = { class = "^fuji-scroll$" },
    float = true,
    center = true,
    size = { "monitor_w * 0.84", "monitor_h * 0.82" },
    rounding = 0,
    border_size = 2,
})

hl.layer_rule({
    name = "fuji-launcher",
    match = { namespace = "^(rofi|fuji-themes)$" },
    dim_around = true,
})

hl.window_rule({
    name = "scratchpad-anim",
    match = { workspace = "s[true]" },
    animation = "slide top",
})
