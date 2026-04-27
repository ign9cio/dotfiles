local config = function()

    vim.api.nvim_create_autocmd("FileType", {
      pattern = "markdown",
      callback = function()
        vim.treesitter.stop(0)
      end,
    })

    local treesitter = require("nvim-treesitter.configs")

    treesitter.setup({
        indent = {
            -- enable = true,
        },
        highlight = {
            enable = true,
            additional_vim_regex_highlighting = false,
            disable = {
                "markdown",
                "markdown_inline",
            }
        },
        textobjects = {
            select = {
                enable = true,
                lookahead = true,
                keymaps = {
                    ["af"] = { query = "@function.outer", desc = "outer function" },
                    ["if"] = { query = "@function.inner", desc = "inner function" },
                    ["aa"] = { query = "@parameter.outer", desc = "outer argument/parameter" },
                    ["ia"] = { query = "@parameter.inner", desc = "inner argument/parameter" },
                    ["ac"] = { query = "@class.outer", desc = "outer class" },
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
    branch = "master",
    dependencies = {
        "nvim-treesitter/nvim-treesitter-textobjects",
    },
    lazy = false,
    build = ":TSUpdate",
    event = { "BufReadPre", "BufNewFile" },
    config = config,
}
