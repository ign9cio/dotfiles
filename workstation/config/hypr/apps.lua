local mainMod = require("modules/settings").mainMod
local config = os.getenv("XDG_CONFIG_HOME") or (os.getenv("HOME") .. "/.config")
local host = assert(io.open("/proc/sys/kernel/hostname"))
if host:read("l") == "kipp" then
    dofile(config .. "/fuji-workstation/kipp/monitors.lua")
    dofile(config .. "/fuji-workstation/kipp/input.lua")
end
host:close()

hl.bind(mainMod .. " + O", hl.dsp.exec_cmd("opencode-desktop"))
hl.bind(mainMod .. " + G", hl.dsp.exec_cmd("~/.config/fuji-workstation/scratch esde es-de"))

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
