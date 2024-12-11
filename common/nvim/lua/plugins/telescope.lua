return {
    'nvim-telescope/telescope.nvim',
    tag = '0.1.8',
    dependencies = { 'nvim-lua/plenary.nvim' },
    config = function()
        local actions = require('telescope.actions')
        local telescope = require('telescope.builtin')
        vim.keymap.set('n', '<leader>ff', telescope.find_files, {}, { description = 'Find files' })
        vim.keymap.set('n', '<leader>fg', telescope.git_files, {}, { description = 'Find git files' })
        vim.keymap.set('n', '<leader>fw', telescope.live_grep, {}, { description = 'Find word' })
        vim.keymap.set('n', '<leader>fs', telescope.git_status, {}, { description = 'Find git status' })
        vim.keymap.set('n', '<leader>fr', telescope.lsp_references, {}, { description = 'Find references' })
        vim.keymap.set('n', '<leader>fe', telescope.diagnostics, {}, { description = 'Find diagnostics' })
        vim.keymap.set('n', '<leader>ft', telescope.treesitter, {}, { description = 'Find tree-sitter' })
        require('telescope').setup {
            defaults = {
                mappings = {
                    i = {
                        ["<C-v>"] = actions.select_vertical,
                    },
                    n = {
                        ["<C-v>"] = actions.select_vertical,
                    }
                }
            }
        }
    end
}
