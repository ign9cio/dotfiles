return {
    "mountain-theme/Mountain",
    name = "mountain",
    branch = "master",
    commit = "4bd729ea9fc7521f0d3c10725bb12efc67f3334f",
    lazy = false,
    priority = 1000,
    init = function(plugin)
        -- The official Lua port has mismatched module paths. The official Vim
        -- port is self-contained and also supports Neovim.
        vim.opt.rtp:append(plugin.dir .. "/vim")
    end,
    config = function()
        local palette = require("mountain_palette")
        local function highlights()
            local colors = {
                CursorLineNr = palette.yellow,
                DiagnosticError = palette.red,
                DiagnosticWarn = palette.orange,
                DiagnosticInfo = palette.blue,
                DiagnosticHint = palette.cyan,
                GitSignsAdd = palette.green,
                GitSignsChange = palette.yellow,
                GitSignsDelete = palette.red,
                FloatBorder = palette.border,
            }
            for group, color in pairs(colors) do
                vim.api.nvim_set_hl(0, group, { fg = color })
            end
            vim.api.nvim_set_hl(0, "SignColumn", { fg = palette.border, bg = palette.bg })
        end
        vim.api.nvim_create_autocmd("ColorScheme", {
            group = vim.api.nvim_create_augroup("MountainHighlights", { clear = true }),
            pattern = "mountain",
            callback = highlights,
        })
        vim.opt.background = "dark"
        vim.cmd("colorscheme mountain")
    end,
}
