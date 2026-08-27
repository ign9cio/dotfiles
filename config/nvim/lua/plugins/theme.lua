-- Colorscheme: caelestia (see colors/caelestia.lua inside this repo).
-- The colorscheme reads ~/.local/state/caelestia/scheme.json and live-reapplies
-- whenever caelestia's colour scheme changes, so nvim follows the shell.
--
-- vim.g.caelestia_transparent = false  -- opaque background, default true

vim.api.nvim_create_autocmd("VimEnter", {
    once = true,
    callback = function()
        pcall(vim.cmd.colorscheme, "caelestia")
    end,
})

return {}
