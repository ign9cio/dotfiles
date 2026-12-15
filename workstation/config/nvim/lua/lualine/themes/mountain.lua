local colors = require("mountain_palette")
local theme = {}

for mode, accent in pairs({
    normal = colors.blue,
    insert = colors.green,
    visual = colors.magenta,
    replace = colors.red,
    command = colors.orange,
    terminal = colors.cyan,
}) do
    theme[mode] = {
        a = { fg = colors.bg, bg = accent, gui = "bold" },
        b = { fg = colors.fg, bg = colors.overlay },
        c = { fg = colors.fg, bg = colors.surface },
    }
end

theme.inactive = {
    a = { fg = colors.muted, bg = colors.bg },
    b = { fg = colors.muted, bg = colors.bg },
    c = { fg = colors.muted, bg = colors.bg },
}

return theme
