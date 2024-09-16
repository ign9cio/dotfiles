local config = function()
  local treesitter = require("nvim-treesitter.configs")

  treesitter.setup({
    indent = {
      enable = true,
    },
    highlight = {
      enable = true,
      additional_vim_regex_highlighting = false,
    },
    textobjects = {
      select = {
        enable = true,
        lookahead = true,
        keymaps = {
          ["of"] = { query = "@function.outer", desc = "outer function" },
          ["if"] = { query = "@function.inner", desc = "inner function" },
          ["oa"] = { query = "@parameter.outer", desc = "outer argument/parameter" },
          ["ia"] = { query = "@parameter.inner", desc = "inner argument/parameter" },
          ["oc"] = { query = "@class.outer", desc = "outer class" },
          ["ic"] = { query = "@class.inner", desc = "inner class" },
        },
      },
    },
    ensure_installed = {
      "angular",
      "comment",
      "bash",
      "css",
      "dockerfile",
      "gitignore",
      "html",
      "javascript",
      "json",
      "lua",
      "markdown",
      "python",
      "typescript",
      "lua",
      "yaml",
      "go",
    },
    auto_install = true,
  })
end

return {
  "nvim-treesitter/nvim-treesitter",
  dependencies = {
    "nvim-treesitter/nvim-treesitter-textobjects",
  },
  lazy = false,
  build = ":TSUpdate",
  event = { "BufReadPre", "BufNewFile" },
  config = config,
}
