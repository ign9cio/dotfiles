return {
  "lewis6991/gitsigns.nvim",
  event = { "BufReadPre", "BufNewFile" },
  opts = {
    signs = {
      add = { text = "▎" },
      change = { text = "▎" },
      delete = { text = "" },
      topdelete = { text = "" },
      changedelete = { text = "▎" },
      untracked = { text = "▎" },
    },
    on_attach = function(bufnr)
      local gs = package.loaded.gitsigns
      local function map(mode, l, r, opts)
        opts = opts or {}
        opts.buffer = bufnr
        vim.keymap.set(mode, l, r, opts)
      end
      map('n', '<leader>gs', gs.stage_hunk, { silent = true, desc = 'Stage hunk' })
      map('n', '<leader>gu', gs.undo_stage_hunk, { silent = true, desc = 'Undo stage hunk' })
      map('n', '<leader>gr', gs.reset_hunk, { silent = true, desc = 'Reset hunk' })
      map('n', '<leader>gp', gs.preview_hunk, { silent = true, desc = 'Preview hunk' })
      map('n', '<leader>gd', gs.diffthis, { silent = true, desc = 'Diff this' })
      map('n', '<leader>gb', gs.toggle_current_line_blame, { silent = true, desc = 'Toggle inline blame' })
    end,
  },
}

