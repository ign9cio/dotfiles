# Personal desktop extensions

## Additional desktop integrations

The full profile links `~/.config/hypr` to [config/hypr/](../../config/hypr).
Fuji reads personal shortcuts, the scratchpad and workspace assignments from
there, then applies `~/.config/fuji-local/` overrides. Only the machine called
`kipp` loads the [Kipp display and input settings](../../config/hypr/kipp).

Run Firefox once to create a profile before full setup. The installer links
`user.js` and Mountain stylesheets into existing profiles. Restart Firefox
to pick up changes. If the profile was created later, rerun full setup.

Full setup includes Docker notifications. `./install --activate` enables them
for the next graphical login. With Docker already configured, use
`./install --service docker-notify --activate` to enable just the notifier.
