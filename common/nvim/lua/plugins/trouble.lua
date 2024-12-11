return {
    "folke/trouble.nvim",
    opts = {
    },
    cmd = "Trouble",
    keys = {
        {
            "<leader>LE",
            "<cmd>Trouble diagnostics toggle focus=true auto_close=true<cr>",
            desc = "Diagnostics (Trouble)",
        },
        {
            "<leader>le",
            "<cmd>Trouble diagnostics toggle filter.buf=0 focus=true auto_close=true<cr>",
            desc = "Buffer Diagnostics (Trouble)",
        },
        {
            "<leader>ts",
            "<cmd>Trouble symbols toggle focus=true win.position=left<cr>",
            desc = "Symbols (Trouble)",
        },
        {
            "<leader>ld",
            "<cmd>Trouble lsp_definitions toggle focus=true<cr>",
            desc = "LSP definitions (Trouble)",
        },
        {
            "<leader>lr",
            "<cmd>Trouble lsp_references toggle focus=true<cr>",
            desc = "LSP references (Trouble)",
        },
    },
}
