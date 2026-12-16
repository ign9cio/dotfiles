local layer = ...
local mainMod, shift, control = "SUPER", "SHIFT", "CTRL"

-- Close the focused window without killing the application's process.
layer.bind(mainMod .. " + Q", function()
    if #hl.get_layers({ namespace = "fuji-region" }) > 0 then
        hl.exec_cmd("gapplication action local.fuji.Panels cancel")
    else
        hl.dispatch(hl.dsp.window.close())
    end
end)
local launch_apps = hl.dsp.exec_cmd("~/.local/bin/fuji launcher")
layer.bind(control .. " + space", launch_apps)
layer.bind(mainMod .. " + S", launch_apps)
layer.bind(mainMod .. " + " .. shift .. " + R", hl.dsp.exec_cmd("~/.local/bin/fuji reload"))
local data = os.getenv("XDG_DATA_HOME") or (os.getenv("HOME") .. "/.local/share")
local makefile = io.open(data .. "/fuji/Makefile")
if makefile then
    makefile:close()
    layer.bind(mainMod .. " + " .. control .. " + " .. shift .. " + R",
        hl.dsp.exec_cmd("~/.local/bin/fuji reload --build"))
end

-- Screenshots: region (Print), full screen (SUPER+Print), active window (SHIFT+Print)
layer.bind("Print", hl.dsp.exec_cmd("~/.local/bin/fuji screenshot"))
layer.bind(mainMod .. " + Print", hl.dsp.exec_cmd("~/.local/bin/fuji screenshot full"))
layer.bind(shift .. " + Print", hl.dsp.exec_cmd("~/.local/bin/fuji screenshot window"))

layer.bind(mainMod .. " + " .. shift .. " + T", hl.dsp.exec_cmd("~/.local/bin/fuji settings appearance"))

layer.bind(mainMod .. " + P", hl.dsp.exec_cmd("~/.local/bin/fuji monitor"))
for key, panel in pairs({
    comma = "settings",
    A = "audio", W = "network", ["SHIFT + B"] = "bluetooth", ["SHIFT + P"] = "power",
    ["SHIFT + C"] = "calendar", ["SHIFT + M"] = "media", ["SHIFT + Q"] = "session menu",
    N = "center", ["SHIFT + V"] = "clipboard", ["SHIFT + L"] = "lock",
}) do
    layer.bind(mainMod .. " + " .. key, hl.dsp.exec_cmd("~/.local/bin/fuji " .. panel))
end

-- Laptop multimedia keys for volume and LCD brightness
local function level(key, action, repeats)
    layer.bind(key, hl.dsp.exec_cmd("~/.local/bin/fuji level " .. action), { locked = true, repeating = repeats })
end
level("XF86AudioRaiseVolume", "volume up", true)
level("XF86AudioLowerVolume", "volume down", true)
level("XF86AudioMute", "volume mute", false)
level("XF86AudioMicMute", "mic mute", false)
level("XF86MonBrightnessUp", "brightness up", true)
level("XF86MonBrightnessDown", "brightness down", true)

-- Requires playerctl
layer.bind("XF86AudioNext", hl.dsp.exec_cmd("playerctl next"), { locked = true })
layer.bind("XF86AudioPause", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
layer.bind("XF86AudioPlay", hl.dsp.exec_cmd("playerctl play-pause"), { locked = true })
layer.bind("XF86AudioPrev", hl.dsp.exec_cmd("playerctl previous"), { locked = true })
