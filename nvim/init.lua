require('config.lazy')
require('set')
require('vanilla_keymaps')


-- set copilot workspace on startup
local function set_current_dir_as_copilot_workspace()
    local current_dir = vim.fn.getcwd()
    vim.g.copilot_workspace_folders = {current_dir}
end
vim.api.nvim_create_autocmd("VimEnter", {
    callback = set_current_dir_as_copilot_workspace
})
