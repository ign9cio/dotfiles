# Desktop configuration

## Personal Hyprland settings

Start at [config/hypr/hyprland.lua](../../../../config/hypr/hyprland.lua).
Both logins load it. Follow the [hierarchy](../../../../docs/development/hyprland.md)
to choose one owner:

- **User:** [applications and modifiers](../../../../config/hypr/applications.lua),
  [keybindings](../../../../config/hypr/keybinds.lua), [input](../../../../config/hypr/input.lua),
  [appearance](../../../../config/hypr/appearance.lua) or [app rules](../../../../config/hypr/window-rules.lua).
- **Host:** `config/hypr/hosts/<uname -n>/init.lua` for a tracked exception.
- **Local:** `${XDG_CONFIG_HOME:-$HOME/.config}/fuji-local/` for untracked
  `keybinds.lua`, `input.lua` or `monitors.lua`.

Check `hyprctl version` and the effective bindings, devices or clients.
For personal overrides of Fuji defaults use the shared layer helper with
the exact chord or rule name. Keep `fuji/hypr/` untouched. Ask before
replacing an occupied chord. Test the command outside the binding; use
an executable available to Hyprland, not a shell alias. For app placement
match the stable class from `hyprctl -j clients` and test a new window.
Follow [verification and recovery](../../../../docs/development/hyprland.md#verify-and-recover).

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
