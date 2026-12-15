-- Input, per-device config and gestures
-- See https://wiki.hypr.land/Configuring/Basics/Variables/
hl.config({
    input = {
        kb_layout = "latam",
        kb_options = "caps:escape",

        follow_mouse = 1,
        sensitivity = 0,

        touchpad = {
            natural_scroll = false,
            disable_while_typing = true,
        },
    },
})

hl.device({
    name = "beken-2.4g-wireless-device-1",
    sensitivity = 0.25,
    accel_profile = "flat",
    natural_scroll = false,
})

hl.gesture({
    fingers = 3,
    direction = "horizontal",
    action = "workspace",
})
hl.config({
    gestures = {
        workspace_swipe_invert = false,
    },
})
