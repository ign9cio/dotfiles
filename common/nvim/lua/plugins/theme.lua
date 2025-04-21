return {
    "rose-pine/neovim", name = "rose-pine",
    config = function ()
        require("rose-pine").setup({
            styles = { transparency = true },
            palette = {
                main = {
                    rose = '#ea9a97',
                    text = '#e5e9f0',
                }
            }
        })
        vim.cmd("colorscheme rose-pine")
    end
}
