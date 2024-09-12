vim.keymap.set('n', '<leader>e', ':Ex<CR>', {silent=true}, {description='Explorer'})
vim.keymap.set('n', '<leader>nt', ':tabnew<CR>:Ex<CR>', {silent=true}, {description='New tab'})
vim.keymap.set('n', '<leader>h', ':wincmd h<CR>', {silent=true}, {description='Move left'})
vim.keymap.set('n', '<leader>l', ':wincmd l<CR>', {silent=true}, {description='Move right'})
vim.keymap.set('n', '<leader>k', ':wincmd k<CR>', {silent=true}, {description='Move up'})
vim.keymap.set('n', '<leader>j', ':wincmd j<CR>', {silent=true}, {description='Move down'})
vim.keymap.set('n', "<leader>}", ':tabnext<CR>', {silent=true}, {description='Next tab'})
vim.keymap.set('n', '<leader>{', ':tabprevious<CR>', {silent=true}, {description='Previous tab'})
vim.keymap.set('n', '<Tab>', '>>', { noremap = true, silent = true }, {description='Indent'})
vim.keymap.set('n', '<S-Tab>', '<<', { noremap = true, silent = true }, {description='Unindent'})
vim.keymap.set('v', '<Tab>', '>gv', { noremap = true, silent = true }, {description='Indent visual mode'})
vim.keymap.set('v', '<S-Tab>', '<gv', { noremap = true, silent = true }, {description='Unindent visual mode'})


