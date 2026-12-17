local data = os.getenv("XDG_DATA_HOME") or (os.getenv("HOME") .. "/.local/share")
local config = os.getenv("XDG_CONFIG_HOME") or (os.getenv("HOME") .. "/.config")
local layer = dofile(config .. "/hypr/layers.lua")
-- Fuji intentionally sets XDG_CURRENT_DESKTOP=Fuji:Hyprland.
hl.config({ misc = { disable_xdg_env_checks = true } })
for _, module in ipairs({ "environment", "autostart", "keybinds", "window-rules" }) do
    assert(loadfile(data .. "/fuji/hypr/" .. module .. ".lua"))(layer)
end

-- Only follow theme changes when Personal and Host leave the border alone.
local function border()
    local value = hl.get_config("general.col.active_border")
    if type(value) == "table" then return table.concat(value.colors, ",") .. tostring(value.angle) end
    return value
end
local initial = border()
assert(loadfile(config .. "/hypr/hyprland.lua"))(layer)
local follow = border() == initial
function fuji_apply_theme(accent)
    if follow then
        hl.config({ general = { col = { active_border = "rgb(" .. accent .. ")" } } })
    end
end
