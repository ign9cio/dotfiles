require('config.lazy')
require('set')
require('vanilla_keymaps')


-- set copilot workspace on startup
local function set_current_dir_as_copilot_workspace()
    local current_dir = vim.fn.getcwd()
    vim.g.copilot_workspace_folders = { current_dir }
end
vim.api.nvim_create_autocmd("VimEnter", {
    callback = set_current_dir_as_copilot_workspace
})

local function clear_buffers()
    local bufs = vim.api.nvim_list_bufs()
    local current_buf = vim.api.nvim_get_current_buf()
    for _, buf in ipairs(bufs) do
        if buf ~= current_buf and vim.api.nvim_buf_is_valid(buf) and vim.api.nvim_buf_get_option(buf, 'buflisted') then
            vim.api.nvim_buf_delete(buf, {})
        end
    end
    local notify = require('notify')
    local notify_config = { title = 'Neovim', timeout = 1000, animate = false, icon = '' }
    notify('Buffers cleaned', 'info', notify_config)
end

vim.keymap.set('n', '<leader>cb', clear_buffers, { silent = true, desc = 'Clear Buffers' })
