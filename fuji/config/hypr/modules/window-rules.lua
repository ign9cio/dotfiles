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

-- Observe button presses without swallowing the click or changing focus policy.
-- A picker or a region selection can be part of an open Settings session.
local dismissible = {
    ["fuji-controls"] = true,
    ["fuji-monitor"] = true,
    ["fuji-launcher"] = true,
    ["fuji-clipboard"] = true,
    ["fuji-notifications"] = true,
}

local function over_bar(cursor)
    for _, bar in ipairs(hl.get_layers({ namespace = "fuji-bar" })) do
        if cursor.x >= bar.x and cursor.x < bar.x + bar.w
            and cursor.y >= bar.y and cursor.y < bar.y + bar.h then return true end
    end
    return false
end

local function dismiss_panel(w, cursor)
    local at, size = w.at, w.size
    local x, y = cursor.x - at.x, cursor.y - at.y
    if x >= 0 and y >= 0 and x < size.x and y < size.y then return end

    local target = "address:" .. w.address
    local function close()
        hl.dispatch(hl.dsp.window.close({ window = target }))
    end
    -- The bell and date already toggle history on press. Give them first
    -- chance to hide it; closing it before the toggle would reopen it.
    if w.class == "fuji-notifications" and over_bar(cursor) then
        hl.timer(function()
            local inbox = hl.get_window(target)
            if inbox and inbox.mapped and inbox.class == "fuji-notifications" then close() end
        end, { timeout = 100, type = "oneshot" })
    else
        close()
    end
end

local function dismiss_outside()
    local cursor = hl.get_cursor_pos()
    if not cursor or #hl.get_layers({ namespace = "fuji-region" }) > 0 then return end
    local windows = hl.get_windows({ floating = true, mapped = true })
    for _, w in ipairs(windows) do
        if w.visible and w.class == "fuji-portal" then return end
    end
    for _, w in ipairs(windows) do
        if w.visible and dismissible[w.class] then dismiss_panel(w, cursor) end
    end
end

for _, button in ipairs({ "mouse:272", "mouse:273", "mouse:274" }) do
    hl.bind(button, dismiss_outside, { non_consuming = true })
end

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
