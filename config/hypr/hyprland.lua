-- Personal defaults are shared by the regular and Fuji logins.
local config = os.getenv("XDG_CONFIG_HOME") or (os.getenv("HOME") .. "/.config")
local dir = config .. "/hypr"
local layer = ... or dofile(dir .. "/layers.lua")
local function optional(path, ...)
    local file, message, code = io.open(path)
    if file then
        file:close()
        assert(loadfile(path))(...)
    elseif code ~= 2 then
        error(message)
    end
end

for _, module in ipairs({ "monitors", "environment", "appearance", "input" }) do
    dofile(dir .. "/" .. module .. ".lua")
end
assert(loadfile(dir .. "/keybinds.lua"))(dofile(dir .. "/applications.lua"), layer)
assert(loadfile(dir .. "/window-rules.lua"))(layer)

local host = assert(io.open("/proc/sys/kernel/hostname"))
local name = host:read("l")
host:close()
if name and name:match("^[%w_-][%w_.-]*$") then
    local overrides = dir .. "/hosts/" .. name
    optional(overrides .. "/init.lua", overrides, layer)
end
for _, module in ipairs({ "monitors", "input", "keybinds" }) do
    optional(config .. "/fuji-local/" .. module .. ".lua", layer)
end
