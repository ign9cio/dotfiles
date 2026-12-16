---
name: dotfiles-config
description: Configure personal Hyprland settings in config/hypr/, host and local overrides, keybindings, input and window rules. Manage Kitty, Neovim, Zellij, Zsh, Starship, Atuin, Glow, Firefox, fontconfig, OpenCode and installer defaults.
---

# Configure the user's setup

1. Find the actual host, account and checkout. Resolve
   `realpath -e "${XDG_CONFIG_HOME:-$HOME/.config}/opencode/AGENTS.md"` and
   strip the exact `/config/opencode/AGENTS.md` suffix. Confirm the result
   contains `install`, `config/` and the root `AGENTS.md`. If not, follow
   the target app's link or ask where the checkout lives. Never assume the
   current project is the dotfiles repo. Read its root instructions and
   `docs/development/configuration.md` before editing.
2. Identify the owner of the behavior, including the active profile, startup
   flags, includes, later overrides and runtime preferences. Check the live
   path with `realpath` or `test -ef`. If the requested setting isn't in
   the map below, trace `install` → `installer/profiles` → `installer/modules`
   or `installer/services` and the program that consumes the setting. Distinguish
   an app installed by this repo from one whose settings it manages.
3. Read only the relevant recipe. Paths inside the recipes start at the
   dotfiles root unless otherwise noted.

   - [Terminal and shell](references/terminal.md): Kitty, Zellij, Zsh, project switching, Starship, Atuin, Glow.
   - [Neovim](references/editor.md): options, mappings, plugins, completion, language servers and formatting.
   - [Desktop](references/desktop.md): [User Hyprland](../../../config/hypr/hyprland.lua), Host and Local overrides, Firefox, fonts and toolkit defaults.
   - [Tools and services](references/services.md): OpenCode, packages, units and private networking.

4. Establish scope: temporary, persistent on one machine, tracked per host,
   project-specific, or shared default. Ask if unclear and the distinction
   matters. Editing a linked directory changes the checkout, **even when
   adding a file**. Use only overrides the reader actually loads. If there
   is no local mechanism, explain the tradeoff before adding one; never
   silently turn a local request into a shared change.
5. Inspect the current diff and effective value. Preserve existing edits,
   comments and links. Edit the owning source, not generated output or
   caches. For conditional settings check both matching and fallback cases.
   Don't commit private state, login data, profiles, histories or local paths.
6. Validate syntax, reload the smallest consumer and test the requested
   interaction. If the user asked for instructions only, give the exact
   location, example and reload step instead. Report the changed file,
   scope, effective result and undo. Don't run the entire installer for a
   linked setting. Follow checkout checks and commit rules if publishing.

## Where does this shortcut belong?

Ask where it should work: everywhere, any terminal, only inside a multiplexer,
the shell prompt, or a specific editor mode. Follow the actual input path:
Hyprland → Kitty → Zellij (if running) → **either** Zsh or the foreground app.
Check the first layer consuming the chord before adding another binding.
For a personal Hyprland binding use the [desktop recipe](references/desktop.md).
Only changes to Fuji's shipped integration belong to [fuji-hyprland](../fuji-hyprland/SKILL.md).
Compare outside Zellij, in its locked mode and inside the target app. For
example, a key that works in plain Neovim but fails inside a pane may be
handled by Zellij before Neovim ever sees it.
