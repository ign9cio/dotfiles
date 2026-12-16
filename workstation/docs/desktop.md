# Personal desktop extensions

## Additional desktop integrations

Install [Fuji](../../fuji/README.md) separately for the graphical desktop.
The full profile links `~/.config/fuji-workstation` to [config/hypr/](../config/hypr/).
Fuji reads personal shortcuts, the scratchpad and workspace assignments from
there, then applies `~/.config/fuji-local/` overrides. Only the machine called
`kipp` loads the [Kipp display and input settings](../config/hypr/kipp/).

Run Firefox once to create a profile before full setup. The installer links
`user.js` and Mountain stylesheets into existing profiles. Restart Firefox
to pick up changes. If the profile was created later, rerun full setup.

Full setup also links the Docker-notification unit and script without
enabling it. Notifications need a graphical session and Docker access.
Opt in manually when the dependencies are available:

```bash
systemctl --user daemon-reload
systemctl --user enable --now docker-notify.service
```
