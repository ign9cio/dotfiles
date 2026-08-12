-- This is an example Hyprland Lua config file.
-- Refer to the wiki for more information.
-- https://wiki.hypr.land/Configuring/

-- You can split this configuration into multiple files with require().


------------------
---- MONITORS ----
------------------

-- See https://wiki.hypr.land/Configuring/Basics/Monitors/
hl.monitor({
    output = "eDP-1",
    mode = "preferred",
    position = "auto",
    scale = "1.3333",
})

hl.monitor({
    output = "HDMI-A-1",
    mode = "1920x1080@120",
    position = "0x0",
    scale = "auto",
})

hl.monitor({
    output = "DP-1",
    mode = "1920x1080@120",
    position = "auto",
    scale = "auto",
})

-- workspace = 4, monitor:eDP-1
-- workspace = 5, monitor:eDP-1
hl.workspace_rule({ workspace = "4", monitor = "eDP-1" })
hl.workspace_rule({ workspace = "5", monitor = "eDP-1" })

-- workspace = 1, monitor:HDMI-A-1
-- workspace = 2, monitor:HDMI-A-1
-- workspace = 3, monitor:HDMI-A-1
hl.workspace_rule({ workspace = "1", monitor = "HDMI-A-1" })
hl.workspace_rule({ workspace = "2", monitor = "HDMI-A-1" })
hl.workspace_rule({ workspace = "3", monitor = "HDMI-A-1" })

hl.config({
    xwayland = {
        force_zero_scaling = true,
    },
})


---------------------
---- MY PROGRAMS ----
---------------------

-- Set programs that you use
local terminal = "kitty"
local fileManager = "dolphin"
local menu = "wofi --show drun"
local browser = "brave"


-------------------
---- AUTOSTART ----
-------------------

-- Equivalent to exec-once = waybar & hyprpaper
hl.on("hyprland.start", function()
    hl.exec_cmd("waybar & hyprpaper")
end)


-------------------------------
---- ENVIRONMENT VARIABLES ----
-------------------------------

-- See https://wiki.hypr.land/Configuring/Advanced-and-Cool/Environment-variables/
hl.env("XCURSOR_SIZE", "24")
hl.env("HYPRCURSOR_SIZE", "24")


-----------------------
----- LOOK AND FEEL -----
-----------------------

-- Refer to https://wiki.hypr.land/Configuring/Basics/Variables/
hl.config({
    general = {
        gaps_in = 8,
        gaps_out = 8,

        border_size = 2,

        col = {
            active_border = {
                colors = { "rgba(e0def4ee)", "rgba(e0def4ee)" },
                angle = 45,
            },
            inactive_border = "rgba(6e6a86aa)",
        },

        resize_on_border = true,
        allow_tearing = false,
        layout = "dwindle",
    },

    decoration = {
        rounding = 12,
        rounding_power = 2,

        active_opacity = 1.0,
        inactive_opacity = 1.0,

        shadow = {
            enabled = false,
            range = 4,
            render_power = 3,
            color = "rgba(1a1a1aee)",
        },

        blur = {
            enabled = true,
            size = 5,
            passes = 2,
            vibrancy = 0.1696,
        },
    },

    animations = {
        enabled = true,
    },
})

-- Default animations, see https://wiki.hypr.land/Configuring/Advanced-and-Cool/Animations/
hl.curve("easeOutQuint", {
    type = "bezier",
    points = { { 0.23, 1 }, { 0.32, 1 } },
})
hl.curve("easeInOutCubic", {
    type = "bezier",
    points = { { 0.65, 0.05 }, { 0.36, 1 } },
})
hl.curve("linear", {
    type = "bezier",
    points = { { 0, 0 }, { 1, 1 } },
})
hl.curve("almostLinear", {
    type = "bezier",
    points = { { 0.5, 0.5 }, { 0.75, 1.0 } },
})
hl.curve("quick", {
    type = "bezier",
    points = { { 0.15, 0 }, { 0.1, 1 } },
})

hl.animation({ leaf = "global", enabled = true, speed = 10, bezier = "default" })
hl.animation({ leaf = "border", enabled = true, speed = 5.39, bezier = "easeOutQuint" })
hl.animation({ leaf = "windows", enabled = true, speed = 4.79, bezier = "easeOutQuint" })
hl.animation({ leaf = "windowsIn", enabled = true, speed = 4.1, bezier = "easeOutQuint", style = "popin 87%" })
hl.animation({ leaf = "windowsOut", enabled = true, speed = 1.49, bezier = "linear", style = "popin 87%" })
hl.animation({ leaf = "fadeIn", enabled = true, speed = 1.73, bezier = "almostLinear" })
hl.animation({ leaf = "fadeOut", enabled = true, speed = 1.46, bezier = "almostLinear" })
hl.animation({ leaf = "fade", enabled = true, speed = 3.03, bezier = "quick" })
hl.animation({ leaf = "layers", enabled = true, speed = 3.81, bezier = "easeOutQuint" })
hl.animation({ leaf = "layersIn", enabled = true, speed = 4, bezier = "easeOutQuint", style = "fade" })
hl.animation({ leaf = "layersOut", enabled = true, speed = 1.5, bezier = "linear", style = "fade" })
hl.animation({ leaf = "fadeLayersIn", enabled = true, speed = 1.79, bezier = "almostLinear" })
hl.animation({ leaf = "fadeLayersOut", enabled = true, speed = 1.39, bezier = "almostLinear" })
hl.animation({ leaf = "workspaces", enabled = true, speed = 1.94, bezier = "almostLinear", style = "slide" })
hl.animation({ leaf = "workspacesIn", enabled = true, speed = 1.21, bezier = "almostLinear", style = "slide" })
hl.animation({ leaf = "workspacesOut", enabled = true, speed = 1.94, bezier = "almostLinear", style = "slide" })

-- No border when only one window on a workspace
hl.window_rule({
    name = "no-borders-wtv1",
    match = { float = false, workspace = "w[tv1]" },
    border_size = 0,
})
hl.window_rule({
    name = "no-borders-f1",
    match = { float = false, workspace = "f[1]" },
    border_size = 0,
})

-- See https://wiki.hypr.land/Configuring/Layouts/Dwindle-Layout/
hl.config({
    dwindle = {
        preserve_split = true,
    },
})

-- See https://wiki.hypr.land/Configuring/Layouts/Master-Layout/
hl.config({
    master = {
        new_status = "master",
    },
})


----------------
----  MISC  ----
----------------

hl.config({
    misc = {
        force_default_wallpaper = 0,
        disable_hyprland_logo = true,
    },
})


---------------
---- INPUT ----
---------------

-- See https://wiki.hypr.land/Configuring/Basics/Variables/
hl.config({
    input = {
        kb_layout = "latam",
        kb_options = "caps:escape",

        follow_mouse = 1,
        sensitivity = 0,

        touchpad = {
            natural_scroll = false,
            disable_while_typing = true,
        },
    },
})

hl.device({
    name = "beken-2.4g-wireless-device-1",
    sensitivity = 0.25,
    accel_profile = "flat",
    natural_scroll = false,
})

hl.gesture({
    fingers = 3,
    direction = "horizontal",
    action = "workspace",
})
hl.config({
    gestures = {
        workspace_swipe_invert = false,
    },
})

-- Example per-device config
-- hl.device({
--     name = "epic-mouse-v1",
--     sensitivity = -0.5,
-- })


---------------------
---- KEYBINDINGS ----
---------------------

local mainMod = "SUPER"
local shift = "SHIFT"
local control = "CTRL"
local left = "h"
local right = "l"
local up = "k"
local down = "j"
local w1 = "z"
local w2 = "x"
local w3 = "c"
local w4 = "v"
local w5 = "b"

-- Example binds, see https://wiki.hypr.land/Configuring/Basics/Binds/
hl.bind(mainMod .. " + T", hl.dsp.exec_cmd(terminal))
hl.bind(mainMod .. " + F", hl.dsp.exec_cmd(browser))
hl.bind(mainMod .. " + Q", hl.dsp.window.kill())
hl.bind(mainMod .. " + E", hl.dsp.exec_cmd(fileManager))
hl.bind(control .. " + space", hl.dsp.exec_cmd(menu))
hl.bind(mainMod .. " + " .. shift .. " + E", hl.dsp.exit())
hl.bind(mainMod .. " + " .. shift .. " + R", hl.dsp.exec_cmd("hyprctl reload"))
hl.bind(mainMod .. " + M", hl.dsp.window.fullscreen())

hl.bind("Print", hl.dsp.exec_cmd([[grim -g "$(slurp)" ~/screenshots/screenshot-$(date +'%Y-%m-%d_%H-%M-%S').png && cat ~/screenshots/screenshot-$(date +'%Y-%m-%d_%H-%M-%S').png | wl-copy]]))

-- Move focus with mainMod + hjkl
hl.bind(mainMod .. " + " .. left, hl.dsp.focus({ direction = "left" }))
hl.bind(mainMod .. " + " .. right, hl.dsp.focus({ direction = "right" }))
hl.bind(mainMod .. " + " .. up, hl.dsp.focus({ direction = "up" }))
hl.bind(mainMod .. " + " .. down, hl.dsp.focus({ direction = "down" }))

-- Move windows
hl.bind(mainMod .. " + " .. control .. " + " .. left, hl.dsp.window.move({ direction = "left" }))
hl.bind(mainMod .. " + " .. control .. " + " .. right, hl.dsp.window.move({ direction = "right" }))
hl.bind(mainMod .. " + " .. control .. " + " .. up, hl.dsp.window.move({ direction = "up" }))
hl.bind(mainMod .. " + " .. control .. " + " .. down, hl.dsp.window.move({ direction = "down" }))

-- Switch workspaces with mainMod + [0-9]
hl.bind(mainMod .. " + " .. w1, hl.dsp.focus({ workspace = 1 }))
hl.bind(mainMod .. " + " .. w2, hl.dsp.focus({ workspace = 2 }))
hl.bind(mainMod .. " + " .. w3, hl.dsp.focus({ workspace = 3 }))
hl.bind(mainMod .. " + " .. w4, hl.dsp.focus({ workspace = 4 }))
hl.bind(mainMod .. " + " .. w5, hl.dsp.focus({ workspace = 5 }))

-- Move active window to a workspace with mainMod + CONTROL + [0-9]
hl.bind(mainMod .. " + " .. control .. " + " .. w1, hl.dsp.window.move({ workspace = 1 }))
hl.bind(mainMod .. " + " .. control .. " + " .. w2, hl.dsp.window.move({ workspace = 2 }))
hl.bind(mainMod .. " + " .. control .. " + " .. w3, hl.dsp.window.move({ workspace = 3 }))
hl.bind(mainMod .. " + " .. control .. " + " .. w4, hl.dsp.window.move({ workspace = 4 }))
hl.bind(mainMod .. " + " .. control .. " + " .. w5, hl.dsp.window.move({ workspace = 5 }))

-- Example special workspace (scratchpad)
-- hl.bind(mainMod .. " + S", hl.dsp.workspace.toggle_special("magic"))
-- hl.bind(mainMod .. " + " .. shift .. " + S", hl.dsp.window.move({ workspace = "special:magic" }))

-- Move/resize windows with mainMod + LMB/RMB and dragging
hl.bind(mainMod .. " + mouse:272", hl.dsp.window.drag(), { mouse = true })
hl.bind(mainMod .. " + mouse:273", hl.dsp.window.resize(), { mouse = true })

-- Laptop multimedia keys for volume and LCD brightness
hl.bind("XF86AudioRaiseVolume", hl.dsp.exec_cmd("wpctl set-volume -l 1 @DEFAULT_AUDIO_SINK@ 5%+"), { locked = true, repeating = true })
hl.bind("XF86AudioLowerVolume", hl.dsp.exec_cmd("wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%-"), { locked = true, repeating = true })
hl.bind("XF86AudioMute", hl.dsp.exec_cmd("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle"), { locked = true, repeating = true })
hl.bind("XF86AudioMicMute", hl.dsp.exec_cmd("wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle"), { locked = true, repeating = true })
hl.bind("XF86MonBrightnessUp", hl.dsp.exec_cmd("brightnessctl s 10%+"), { locked = true, repeating = true })
hl.bind("XF86MonBrightnessDown", hl.dsp.exec_cmd("brightnessctl s 10%-"), { locked = true, repeating = true })

-- Requires playerctl
hl.bind("XF86AudioNext", hl.dsp.exec_cmd("playerctl next"), { locked = true })
hl.bind("XF86AudioPause", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
hl.bind("XF86AudioPlay", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
hl.bind("XF86AudioPrev", hl.dsp.exec_cmd("playerctl previous"), { locked = true })


--------------------------------
---- WINDOWS AND WORKSPACES ----
--------------------------------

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
    name = "brave-workspace",
    match = { class = "^(brave-browser)$" },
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

-- more floating
hl.window_rule({
    name = "nmgui-float",
    match = { class = "^(com.network.manager)$" },
    float = true,
    size = "480 720",
})
hl.window_rule({
    name = "pavucontrol-float",
    match = { class = "^(org.pulseaudio.pavucontrol)$" },
    float = true,
    size = "720 480",
})
