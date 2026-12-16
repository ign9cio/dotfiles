# Terminal and shell

## Kitty

The graphical installer links the entire `config/kitty` directory. Check the
actual launch command for another config or overrides. Edit `kitty.conf`
for `font_family`, `font_size` in points, tabs, padding, opacity and `map`
entries; `mountain.conf` is the included color palette. Do not change Fuji's
interface font, Neovim's GUI font or Zellij's theme for terminal text size.

For “make text a little bigger”, retain the family and offer a one-point
increase from the actual size. For a new family check `kitty +list-fonts`
and `fc-match 'Requested family'`; compare the returned name, since fallback
can look like success. Check Powerline separators and Nerd Font icons. If
the font is missing, use `app-manager` and distinguish a local installation
from adding a shared dependency. For a temporary preview start a separate
Kitty with `kitty -o font_size=12` if requested.

Validate the candidate including its relative includes from the checkout:

```sh
kitty +runpy 'from kitty.config import load_config; import os; bad=[]; opts=load_config(os.path.abspath("config/kitty/kitty.conf"), accumulate_bad_lines=bad); print(opts.font_family, opts.font_size); assert not bad, bad'
```

Check the reload mapping; the shipped one is **Ctrl+Shift+R** in Kitty.
Otherwise verify in a new window. Preserve running terminals and their jobs.

## Zellij

- `config/zellij/config.kdl`: default shell, mouse/copy behavior, mode
  bindings, plugin aliases and `zjstatus` formatting. Check the current mode,
  built-in bindings and `shared_except` before rebinding. Preserve escape
  routes from locked and other modes. Keep deliberate unbinds for app chords.
- `layouts/mountain.kdl`: new tab template and status pane.
  `layouts/mountain.swap.kdl`: rearrangements. `themes/mountain.kdl`:
  palette. The status plugin also has colors inside `config.kdl`. For binary
  updates follow the bundled plugin notes in `docs/development/configuration.md`.
- Check `zellij --config "$PWD/config/zellij/config.kdl" setup --check`.
  Test the relevant layout, modes and status line in a new disposable session
  outside any existing session. Changes to defaults may only affect new tabs
  or sessions. Never kill all sessions to apply a setting.

## Shell and prompt

`config/zsh/.zshrc` loads `fuji.zsh`, then `fuji-local/environment.zsh`
under the user's config root, then completion and Starship. Read the actual
module order. Use `config/zsh/modules/aliases.zsh` for aliases, `env.zsh`
for shared environment, and the corresponding module for completions, FZF,
NVM, package managers or Atuin. Register new shared modules in `fuji.zsh`.
For local environment values use the existing local hook. A systemd service
does not automatically inherit interactive shell settings.

- **Project picker:** `modules/sessionizer.zsh` sets `WORKSPACES` relative
  to home. `config/zsh/sessionizer.sh` is Zsh despite its extension. Check
  its search and splitting logic before adding paths containing spaces.
- **Starship:** `config/starship/starship.toml` links to `starship.toml`
  at the config root. Check `STARSHIP_CONFIG`, format order and module
  visibility. Test `starship prompt` in a relevant directory.
- **Atuin:** `config/atuin/config.toml` controls history search; the shell
  integration is `modules/atuin.zsh`. Check which widget owns the key with
  `bindkey`. Leave history databases, encryption keys and account state alone.
- **Glow:** `config/glow/glow.yml` controls reading behavior. For color
  changes see `mountain.json` and the Zsh alias passing the stylesheet.
  Check the alias in an interactive shell with a harmless Markdown file.

Check each Zsh file with `zsh -n FILE`. Use a fresh interactive shell and
`whence -v NAME` or `bindkey` to check behavior; avoid re-sourcing all
startup files into a working shell. Check TOML with an available parser
and validate app behavior separately.
