-- Keybindings
-- See https://wiki.hypr.land/Configuring/Basics/Binds/

local settings = require("modules/settings")

local mainMod    = settings.mainMod
local shift      = settings.shift
local control    = settings.control
local left       = settings.left
local right      = settings.right
local up         = settings.up
local down       = settings.down
local w1         = settings.w1
local w2         = settings.w2
local w3         = settings.w3
local w4         = settings.w4
local w5         = settings.w5

hl.bind(mainMod .. " + T", hl.dsp.exec_cmd(settings.terminal))
hl.bind(mainMod .. " + F", hl.dsp.exec_cmd(settings.browser))
-- Close the focused window without killing the application's process.
hl.bind(mainMod .. " + Q", function()
    if #hl.get_layers({ namespace = "fuji-region" }) > 0 then
        hl.exec_cmd("gapplication action local.fuji.Panels cancel")
    else
        hl.dispatch(hl.dsp.window.close())
    end
end)
local launch_apps = hl.dsp.exec_cmd("~/.config/scripts/fuji launcher")
hl.bind(control .. " + space", launch_apps)
hl.bind(mainMod .. " + S", launch_apps)
hl.bind(mainMod .. " + " .. shift .. " + E", hl.dsp.exit())
hl.bind(mainMod .. " + " .. shift .. " + R", hl.dsp.exec_cmd("~/.config/scripts/reload"))
local config = os.getenv("XDG_CONFIG_HOME") or (os.getenv("HOME") .. "/.config")
local makefile = io.open(config .. "/fuji/Makefile")
if makefile then
    makefile:close()
    hl.bind(mainMod .. " + " .. control .. " + " .. shift .. " + R",
        hl.dsp.exec_cmd("~/.config/scripts/reload --build"))
end
hl.bind(mainMod .. " + M", hl.dsp.window.fullscreen())

-- Screenshots: region (Print), full screen (SUPER+Print), active window (SHIFT+Print)
hl.bind("Print", hl.dsp.exec_cmd("~/.config/scripts/fuji screenshot"))
hl.bind(mainMod .. " + Print", hl.dsp.exec_cmd("~/.config/scripts/fuji screenshot full"))
hl.bind(shift .. " + Print", hl.dsp.exec_cmd("~/.config/scripts/fuji screenshot window"))

hl.bind(mainMod .. " + " .. shift .. " + T", hl.dsp.exec_cmd("~/.config/scripts/fuji settings appearance"))

hl.bind(mainMod .. " + P", hl.dsp.exec_cmd("~/.config/scripts/fuji monitor"))
for key, panel in pairs({
    comma = "settings",
    A = "audio", W = "network", ["SHIFT + B"] = "bluetooth", ["SHIFT + P"] = "power",
    ["SHIFT + C"] = "calendar", ["SHIFT + M"] = "media", ["SHIFT + Q"] = "session menu",
    N = "center", ["SHIFT + V"] = "clipboard", ["SHIFT + L"] = "lock",
}) do
    hl.bind(mainMod .. " + " .. key, hl.dsp.exec_cmd("~/.config/scripts/fuji " .. panel))
end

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
local function level(key, action, repeats)
    hl.bind(key, hl.dsp.exec_cmd("~/.config/scripts/level " .. action), { locked = true, repeating = repeats })
end
level("XF86AudioRaiseVolume", "volume up", true)
level("XF86AudioLowerVolume", "volume down", true)
level("XF86AudioMute", "volume mute", false)
level("XF86AudioMicMute", "mic mute", false)
level("XF86MonBrightnessUp", "brightness up", true)
level("XF86MonBrightnessDown", "brightness down", true)

-- Requires playerctl
hl.bind("XF86AudioNext", hl.dsp.exec_cmd("playerctl next"), { locked = true })
hl.bind("XF86AudioPause", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
hl.bind("XF86AudioPlay", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
hl.bind("XF86AudioPrev", hl.dsp.exec_cmd("playerctl previous"), { locked = true })
