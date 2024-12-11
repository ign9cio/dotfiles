return {
    "folke/trouble.nvim",
    opts = {
    },
    cmd = "Trouble",
    keys = {
        {
            "<leader>TD",
            "<cmd>Trouble diagnostics toggle focus=true auto_close=true<cr>",
            desc = "Diagnostics (Trouble)",
        },
        {
            "<leader>td",
            "<cmd>Trouble diagnostics toggle filter.buf=0 focus=true auto_close=true<cr>",
            desc = "Buffer Diagnostics (Trouble)",
        },
        {
            "<leader>ts",
            "<cmd>Trouble symbols toggle focus=true win.position=left<cr>",
            desc = "Symbols (Trouble)",
        },
        {
            "<leader>tl",
            "<cmd>Trouble lsp toggle focus=true<cr>",
            desc = "LSP Definitions / references / ... (Trouble)",
        },
    },
}
