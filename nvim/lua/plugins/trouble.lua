return {
  "folke/trouble.nvim",
  opts = {
    auto_close = true,
    focus = true,
  }, -- for default options, refer to the configuration section for custom setup.
  cmd = "Trouble",
  keys = {
    {
      "<leader>le",
      "<cmd>Trouble diagnostics toggle <cr>",
      desc = "Diagnostics (Trouble)",
    },
    {
      "<leader>lE",
      "<cmd>Trouble diagnostics toggle filter.buf=0<cr>",
      desc = "Buffer Diagnostics (Trouble)",
    },
    {
      "<leader>lr",
      "<cmd>Trouble lsp_references toggle <cr>",
      desc = "LSP references (Trouble)",
    },
    {
      "<leader>ld",
      "<cmd>Trouble lsp_definitions toggle <cr>",
      desc = "LSP definitions (Trouble)",
    },
  },
}
