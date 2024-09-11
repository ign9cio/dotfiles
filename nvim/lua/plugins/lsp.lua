local mason_opts = {
  ui = {
    icons = {
      package_installed = "✓",
      package_pending = "➜",
      package_uninstalled = "✗",
    },
    border = "rounded",
  },
}

local ensure_installed = {
  "cssls",
  "html",
  "lua_ls",
  "ts_ls",
  "pyright",
  "gopls",
  "dockerls",
  "sqls",
  "phpactor",
  "angularls",
  "tailwindcss"
}

local config = function()
  local lspconfig = require("lspconfig")
  local capabilities = require("cmp_nvim_lsp").default_capabilities()
  local mason = require("mason")
  local mason_lspconfig = require("mason-lspconfig")

  require("lspconfig.ui.windows").default_options.border = "rounded"

  mason.setup(mason_opts)
  mason_lspconfig.setup({ ensure_installed, automatic_installation = true })

  lspconfig.lua_ls.setup({
    capabilities = capabilities,
    settings = {
      Lua = {
        diagnostics = {
          globals = { "vim", "describe", "it", "before_each", "after_each" },
        },
      },
    },
  })

  lspconfig.tailwindcss.setup({
    capabilities = capabilities
  })

  lspconfig.lua_ls.setup({
    capabilities = capabilities,
  })

  lspconfig.angularls.setup({
    capabilities = capabilities
  })

  lspconfig.gopls.setup({
   capabilities = capabilities,
  })

  lspconfig.cssls.setup({
    capabilities = capabilities,
  })

  lspconfig.html.setup({
    capabilities = capabilities,
  })

  lspconfig.ts_ls.setup({
    capabilities = capabilities,
  })

  lspconfig.pyright.setup({
    capabilities = capabilities,
  })

  lspconfig.dockerls.setup({
    capabilities = capabilities,
  })

  lspconfig.sqls.setup({
    capabilities = capabilities,
  })

  lspconfig.phpactor.setup({
    capabilities = capabilities,
  })

  local cmp = require("cmp")
  cmp.setup({
    sources = {
      { name = "nvim_lsp" },
    },
    mapping = cmp.mapping.preset.insert({
      ["<CR>"] = cmp.mapping.confirm({ select = true }),
      ["<C-Space>"] = cmp.mapping.complete(),
    }),
    snippet = {
      expand = function(args)
        require("luasnip").lsp_expand(args.body)
      end,
    },
  })

  vim.keymap.set('n', '<leader>rl', ':LspRestart<CR>', {silent=true}, {description='Restart LSP'})
  vim.keymap.set('n', '<leader>ca', ':lua vim.lsp.buf.code_action()<CR>', {silent=true}, {description='Code action'})
  vim.keymap.set('n', '<leader>d', ':tab split | lua vim.lsp.buf.definition()<CR>', {silent=true}, {description='Definition'})
  vim.keymap.set('n', '<leader>i', ':lua vim.lsp.buf.hover()<CR>', {silent=true}, {description='Hover'})
  vim.keymap.set('n', '<leader>rn', ':lua vim.lsp.buf.rename()<CR>', {silent=true}, {description='Rename'})
end

return {
  {
    "williamboman/mason.nvim",
    dependencies = {
      "williamboman/mason-lspconfig.nvim",
      "neovim/nvim-lspconfig",
      "hrsh7th/nvim-cmp",
      "hrsh7th/cmp-nvim-lsp",
      "L3MON4D3/LuaSnip",
    },
    lazy = false,
    config = config,
  },
}
