return {
    "rose-pine/neovim", name = "rose-pine",
    config = function ()
        require("rose-pine").setup({
            -- variant = "moon",
            styles = { transparency = true },
            palette = {
                main = {
                    rose = '#ea9a97',
                }
            }
        })
        vim.cmd("colorscheme rose-pine")
    end
}
