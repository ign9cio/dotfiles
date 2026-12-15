-- Hyprland config entry point.
-- Split into modules under modules/ and loaded with require().
-- See https://wiki.hypr.land/Configuring/

require("modules/monitors")
require("modules/autostart")
require("modules/env")
require("modules/appearance")
require("modules/input")
require("modules/keybinds")
require("modules/window-rules")

-- Layer user extensions and machine-local overrides over the shipped defaults.
local config = os.getenv("XDG_CONFIG_HOME") or (os.getenv("HOME") .. "/.config")
for _, name in ipairs({ "fuji-workstation/apps", "fuji-local/monitors", "fuji-local/input", "fuji-local/keybinds" }) do
    local path = config .. "/" .. name .. ".lua"
    local file, message, code = io.open(path)
    if file then
        file:close()
        dofile(path)
    elseif code ~= 2 then
        error(message)
    end
end
