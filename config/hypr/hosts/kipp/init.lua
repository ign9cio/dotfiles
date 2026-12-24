local dir = ...
dofile(dir .. "/monitors.lua")
dofile(dir .. "/input.lua")

-- Let activated apps (such as Firefox handling a terminal URL) take focus.
hl.config({
    misc = {
        focus_on_activate = true,
    },
})
