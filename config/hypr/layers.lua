-- Hyprland adds bindings and rules rather than replacing earlier definitions.
-- Keep the handles for this config load only; later layers can override by name.
local bindings, rules = {}, {}
local function bind(key, action, options)
    if bindings[key] then bindings[key]:unbind() end
    bindings[key] = hl.bind(key, action, options)
end

local function window_rule(spec)
    local previous = rules[spec.name]
    if previous then previous:set_enabled(false) end
    rules[spec.name] = hl.window_rule(spec)
end

return { bind = bind, window_rule = window_rule }
