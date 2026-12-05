local config = function()
    require("lualine").setup({
        options = {
            theme = "mountain",
            globalstatus = true,
        },
        sections = {
            lualine_c = {
            },
            lualine_x = {
                'filename',
            },
        },
    })
end

return {
    "nvim-lualine/lualine.nvim",
    lazy = false,
    config = config,
}
