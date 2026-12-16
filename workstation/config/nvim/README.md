# Neovim

Both [Workstation profiles](../../README.md#profiles-and-phases) install
Neovim and link this directory to `~/.config/nvim`. From the repository
root, `./workstation/install --headless` includes the editor and CLI tools.
First launch requires network access for lazy.nvim and plugins.

## Startup and file map

[init.lua](init.lua) loads [config.lazy](lua/config/lazy.lua) first. It
bootstraps lazy.nvim under `stdpath("data")`, sets Space as leader and
imports [lua/plugins/](lua/plugins/). Then `init.lua` loads the options and
base maps and registers buffer cleanup, `:Love` and `gf`.

| Change | Edit |
| --- | --- |
| Options and general mappings | [set.lua](lua/set.lua), [vanilla_keymaps.lua](lua/vanilla_keymaps.lua) |
| Server installation, completion, diagnostics | [lsp.lua](lua/plugins/lsp.lua); add Mason server names to `ensure_installed` |
| Parsers and highlighting | [treesitter.lua](lua/plugins/treesitter.lua) |
| Theme and status line | [theme.lua](lua/plugins/theme.lua) loads the pinned Mountain Vim port; [mountain_palette.lua](lua/mountain_palette.lua) provides colors for overrides and [lualine](lua/plugins/lualine.lua) |
| Find files, jump to marks, list problems | [telescope.lua](lua/plugins/telescope.lua), [harpoon.lua](lua/plugins/harpoon.lua), [trouble.lua](lua/plugins/trouble.lua) |
| Editing and history | [comment.lua](lua/plugins/comment.lua), [surroundings.lua](lua/plugins/surroundings.lua), [undotree.lua](lua/plugins/undotree.lua), [gitsigns.lua](lua/plugins/gitsigns.lua) |
| UI details | [icons.lua](lua/plugins/icons.lua), [notify.lua](lua/plugins/notify.lua) |

## Add or update a plugin

Return a lazy.nvim spec from a new `lua/plugins/name.lua`. Keep plugin
keymaps and dependencies with that spec. The directory import discovers it
automatically. Use `:Lazy` to inspect loading and `:checkhealth` to diagnose
missing dependencies. For server changes open a matching file, check `:Mason`
and `:checkhealth vim.lsp`, and try the mapped action.

The live link means plugin updates can rewrite the tracked
[lazy-lock.json](lazy-lock.json). Review its diff and keep only intended
changes. For an isolated trial, copy the config before launching:

```bash
home=$(mktemp -d)
mkdir -p "$home/.config"
cp -R workstation/config/nvim "$home/.config/nvim"
HOME="$home" XDG_CONFIG_HOME="$home/.config" XDG_DATA_HOME="$home/data" \
  XDG_STATE_HOME="$home/state" XDG_CACHE_HOME="$home/cache" nvim
```

Run `make check-workstation` for the [tool regression suite](../../tests/test_tools.py).
