local config = function()
    require("lualine").setup({
        options = {
            theme = "mountain",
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
