return {
    "ThePrimeagen/harpoon",
    branch = "harpoon2",
    dependencies = {
        "nvim-lua/plenary.nvim",
    },
    lazy = false,
    opts = {},
    config = function()
        local harpoon = require("harpoon")
        local notify = require("notify")

        harpoon:setup()

        local notify_opts = { title = "Harpoon", timeout = 1500, animate = false }

        vim.keymap.set("n", "<leader>a", function()
            harpoon:list():add()
            notify('File added', 'info', notify_opts)
        end, { noremap = true, silent = true }, {desc='Add file to harpoon'})

        vim.keymap.set("n", "<leader>lh", function()
            harpoon.ui:toggle_quick_menu(harpoon:list())
        end, { noremap = true, silent = true }, {desc='Toggle harpoon menu'})

        vim.keymap.set("n", "<leader>1", function()
            harpoon:list():select(1)
        end, { noremap = true, silent = true }, {desc='Select harpoon file 1'})

        vim.keymap.set("n", "<leader>2", function()
            harpoon:list():select(2)
        end, { noremap = true, silent = true }, {desc='Select harpoon file 2'})

        vim.keymap.set("n", "<leader>3", function()
            harpoon:list():select(3)
        end, { noremap = true, silent = true }, {desc='Select harpoon file 3'})

        vim.keymap.set("n", "<leader>4", function()
            harpoon:list():select(4)
        end, { noremap = true, silent = true }, {desc='Select harpoon file 4'})

        vim.keymap.set("n", "<leader>h1", function()
            harpoon:list():replace_at(1)
            notify('Setted as file 1', 'info', notify_opts)
        end, { noremap = true, silent = true }, {desc='Setted as file 1'})

        vim.keymap.set("n", "<leader>h2", function()
            harpoon:list():replace_at(2)
            notify('Setted as file 2', 'info', notify_opts)
        end, { noremap = true, silent = true }, {desc='Setted as file 2'})

        vim.keymap.set("n", "<leader>h3", function()
            harpoon:list():replace_at(3)
            notify('Setted as file 3', 'info', notify_opts)
        end, { noremap = true, silent = true }, {desc='Setted as file 3'})

        vim.keymap.set("n", "<leader>h4", function()
            harpoon:list():replace_at(4)
            notify('Setted as file 4', 'info', notify_opts)
        end, { noremap = true, silent = true, desc='Setted as file 4' })

        vim.keymap.set("n", "<leader>hr", function()
            harpoon.data = require("harpoon.data").Data:new(harpoon.config)
            harpoon.lists = {}
            notify('Harpoon marks reloaded from disk', 'info', notify_opts)
        end, { noremap = true, silent = true, desc='Reload Harpoon data from disk' })
    end
}

