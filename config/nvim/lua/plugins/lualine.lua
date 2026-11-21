local config = function()
    require("lualine").setup({
        options = {
            theme = "rose-pine",
            globalstatus = true,
        },
        sections = {
            lualine_c = {
                'filename',
            },
            lualine_x = {
                "hostname",
                "filetype",
            },
        },
    })
end

return {
    "nvim-lualine/lualine.nvim",
    lazy = false,
    config = config,
}
