-- Detect output names, preferred modes and scale at runtime.
-- See https://wiki.hypr.land/Configuring/Basics/Monitors/
hl.monitor({ output = "", mode = "preferred", position = "auto", scale = "auto" })

hl.config({
    xwayland = {
        force_zero_scaling = true,
    },
})
