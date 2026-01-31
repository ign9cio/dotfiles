return {
    "rose-pine/neovim", name = "rose-pine",
    config = function ()
        require("rose-pine").setup({
            styles = { transparency = true },
            palette = {
                main = {
                    text = '#ffffff',
                    rose = '#ea9a97',
                }
            }
        })
        vim.cmd("colorscheme rose-pine")
    end
}
