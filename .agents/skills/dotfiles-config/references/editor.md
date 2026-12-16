# Neovim

Read `config/nvim/README.md` and `init.lua`. Confirm `:echo stdpath('config')`
in the intended editor, especially with `NVIM_APPNAME`. Reproduce with the
correct filetype, working directory and mode before choosing a change.

| Request | Where to look under `config/nvim` |
| --- | --- |
| Line numbers, tabs, wrapping, clipboard, editor defaults | `lua/set.lua`; check filetype or project overrides with `:verbose setlocal OPTION?` |
| Keybinds | `lua/vanilla_keymaps.lua`, `init.lua`, then plugin specs; leader is set in `lua/config/lazy.lua` |
| Add or adjust a plugin | `lua/plugins/*.lua`; return a lazy.nvim spec, keep dependencies, options, triggers and mappings together |
| Language features | `lua/plugins/lsp.lua` for servers, completion and diagnostics; `treesitter.lua` for parsers |
| Colors and status line | `lua/plugins/theme.lua`, `lua/mountain_palette.lua`, `lua/plugins/lualine.lua` and `lua/lualine/themes/mountain.lua` |

For a mapping use `:verbose nmap KEY` or the appropriate insert/visual
equivalent in the affected buffer after lazy loading. Check buffer-local
LSP mappings, mode and leader sequences. Include a description with new
bindings and verify existing prefixes still work. For indentation and
format-on-save check `.editorconfig`, filetype and `:verbose autocmd
BufWritePre` before adding another formatter. Keep project policy local.

For a language request distinguish installing a server, attaching it to a
project root, completion, formatting and syntax highlighting. Inspect
`:Mason`, `:checkhealth vim.lsp` and `:Lazy` as appropriate. Confirm the
specific operation on a sample file, not just plugin installation.

Parse changed Lua without bootstrapping plugins:

```sh
CHECK_FILE=config/nvim/init.lua nvim --headless -u NONE -i NONE -n \
  -c 'lua local f,e=loadfile(vim.env.CHECK_FILE); if not f then print(e); vim.cmd("cquit 1") end' -c qa
```

For runtime checks follow the editor README's isolated copy procedure.
First startup can download plugins and write `lazy-lock.json`. Keep local
locks, undo files, sessions and user buffers intact. Verify in a new editor
instance rather than blindly re-sourcing `init.lua`.
