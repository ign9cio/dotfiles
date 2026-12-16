# Desktop configuration

## Hyprland shortcuts

Follow “Shortcuts and Hyprland” in `docs/development/fuji.md`. Decide if this is a shell command
specific to Fuji, a personal application, a machine exception or a local
binding. Check `hyprctl version`, `hyprctl binds`, the source files and
the active session. Test the program separately; use an executable available
to the compositor, not a Zsh alias. Ask before replacing an occupied chord.

For example, if `Super+E` is free and the user wants to open the home
directory with the default file manager, inside `config/hypr/keybinds.lua`
after its existing declarations:

```lua
layer.bind(mainMod .. " + E", hl.dsp.exec_cmd('xdg-open "$HOME"'))
```

For the local override file the arguments are different:

```lua
local layer = ...
layer.bind("SUPER + E", hl.dsp.exec_cmd('xdg-open "$HOME"'))
```

Choose one layer only. Verify a directory handler exists, and check the
action as well as the chord. Follow the shared shortcut documentation and
testing steps in that guide.

## Fuji, fonts and browsers

- Use `desktop-customize` for a user preference, `monitor-setup` for physical
  layouts and lid policy. `docs/development/architecture.md` identifies
  persistent preferences vs generated state. Source changes belong in
  `fuji/`; consult the repository's Settings, appearance or shell skill.
- Separate terminal, interface, icon and fallback fonts. Check `fc-match`
  and the active toolkit link. `config/fontconfig/60-fuji.conf` supplies
  defaults, but a saved Fuji font may own the live link. Mountain GTK/icons
  are pinned by `installer/modules/appearance.sh`; don't edit cached assets.
- For Firefox use `about:profiles` to identify the right profile. Inspect
  `installer/modules/applications.sh` for links to `config/firefox/user.js`,
  browser UI `userChrome.css`, page `userContent.css` and imported styles.
  These defaults may affect multiple profiles. Preserve `prefs.js`, user
  data and personal styles. Try a fresh launch after the user closes Firefox.
  Removing a `user.js` preference does not necessarily reset the saved value;
  check the effective preference and restore the old value when undoing.
