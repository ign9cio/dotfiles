-- Shared constants used across modules
local settings = {
    -- Programs
    terminal    = "kitty",
    fileManager = "dolphin",
    browser     = "firefox",

    -- Modifiers
    mainMod = "SUPER",
    shift   = "SHIFT",
    control = "CTRL",

    -- Movement keys
    left  = "h",
    right = "l",
    up    = "k",
    down  = "j",

    -- Workspace keys
    w1 = "z",
    w2 = "x",
    w3 = "c",
    w4 = "v",
    w5 = "b",

    accents = {},
}

local config = os.getenv("XDG_CONFIG_HOME") or os.getenv("HOME") .. "/.config"
for line in io.lines(config .. "/fuji/themes") do
    local id, color = line:match("^(%S+) (%x+)")
    settings.accents[id] = color
end

function settings.view(monitor)
    if settings.fixed then return settings.fixed end
    monitor = monitor or hl.get_active_monitor()
    local workspace = monitor and monitor.active_workspace
    local id = tostring(workspace and workspace.id)
    return settings.accents[id] and id or "1"
end

return settings
