# Hyprland configuration hierarchy

**Fuji → User → Host → Local.** These are Lua files evaluated in order,
not four copies of the same configuration. **User** is called **Personal**
in the source. It means *your defaults on every machine*, not just this PC.
Host is a tracked exception for one Linux hostname. Local stays on disk
outside the repository and loads last.

```text
Fuji login                                 Regular Hyprland login
    │                                                   │
    ▼                                                   │
1. Fuji   fuji/hypr/hyprland.lua                        │
    │     shell integration, panels, session hooks       │
    ▼                                                   │
2. User   config/hypr/hyprland.lua  ◄─────────────────────┘
    │     applications, appearance, input, workspaces
    ▼
3. Host   config/hypr/hosts/<hostname>/init.lua    optional
    │     e.g. Kipp's display wiring and keyboard
    ▼
4. Local  ~/.config/fuji-local/                    optional
          monitors.lua → input.lua → keybinds.lua
```

The regular login skips **only** layer 1. It is a fallback: it does not
start the Fuji shell or install Fuji's portal environment. Host and Local
are read in **both** logins, not only in Fuji. An unknown hostname still
gets User and Local. These layers describe Hyprland, not Kitty, Zsh or
system-wide power settings.

## Where to make a change

| Desired effect | Owner | Example |
| --- | --- | --- |
| Part of the Fuji desktop, requires Fuji clients | [Fuji](../../fuji/hypr/) | `Super+P` opens Observatory; panel windows float |
| My default on all my desktops, with or without Fuji | [User](../../config/hypr/) | `Super+T` starts Kitty; Firefox goes to workspace 1 |
| Remember this computer's settings after reinstalling | [Host](../../config/hypr/hosts/) | Kipp's HDMI refresh rate, keyboard layout and workspace placement |
| Try something on this account or keep it off Git | Local `fuji-local/` | Temporary desk layout or private shortcut |

Choose the narrowest owner that fits. If an edit seems to do nothing,
follow that setting **backwards** from Local to Host to User to Fuji.
Check the active login and the actual files before editing a lower layer.
Do not copy all the lower-level defaults into an override.

## What loads and in what order

Paths below use `~/.config` and `~/.local/share` as shorthand for
`${XDG_CONFIG_HOME:-$HOME/.config}` and `${XDG_DATA_HOME:-$HOME/.local/share}`.
The [installer](../../installer/modules/session.sh) links `~/.config/hypr`
to `config/hypr` and `~/.local/share/fuji` to `fuji`. **Editing inside either
link edits the checkout.** `fuji-local/` is a sibling of `hypr/`, not inside it.

### 1. Fuji — desktop integration

The [session launcher](../../fuji/integration/session/start-fuji) selects
`~/.local/share/fuji/hypr/hyprland.lua` with `start-hyprland -- --config`.
The [Fuji entry point](../../fuji/hypr/hyprland.lua) creates the shared
[layer helper](../../config/hypr/layers.lua), then passes it to each module:

1. [environment.lua](../../fuji/hypr/environment.lua) — dialog portal variables.
2. [autostart.lua](../../fuji/hypr/autostart.lua) — session startup and teardown,
   refresh on config reload, fullscreen notification behavior.
3. [keybinds.lua](../../fuji/hypr/keybinds.lua) — launcher, panels, screenshots,
   shell reload and media keys.
4. [window-rules.lua](../../fuji/hypr/window-rules.lua) — shell window rules
   and interaction hooks.

Fuji then calls User with that **same** helper. On return it compares
`general.col.active_border` before and after User, Host and Local. If the
final value differs, Fuji leaves that custom border alone on theme changes.
Otherwise the active border follows the theme accent.

### 2. User — personal defaults

The [User entry point](../../config/hypr/hyprland.lua) uses the helper from
Fuji, or creates one itself when started directly. It loads:

1. [monitors.lua](../../config/hypr/monitors.lua) — generic preferred mode,
   automatic placement and scale, and XWayland scaling policy.
2. [environment.lua](../../config/hypr/environment.lua) — cursor environment.
3. [appearance.lua](../../config/hypr/appearance.lua) — layout and animations.
4. [input.lua](../../config/hypr/input.lua) — shared input behavior.
5. [applications.lua](../../config/hypr/applications.lua) returns the settings
   passed to [keybinds.lua](../../config/hypr/keybinds.lua) as
   `local settings, layer = ...`. Changing `settings.mainMod` affects bindings
   that read it, not Fuji's separately defined modifier.
6. [window-rules.lua](../../config/hypr/window-rules.lua) receives `layer`
   and applies app rules such as `firefox-workspace`.

The same entry point now loads Host and Local. Dropping an arbitrary file
into `config/hypr/` does not cause Hyprland to run it.

### 3. Host — tracked machine settings

Hyprland reads `/proc/sys/kernel/hostname` (check `uname -n`), **not** a
Tailscale name, user name or display model. Matching is case-sensitive. The
name must start with a letter, digit, `_` or `-`; later characters can also
include `.`. Only `hosts/<hostname>/init.lua` is loaded automatically.

For example, [Kipp's init.lua](../../config/hypr/hosts/kipp/init.lua)
explicitly loads [monitors.lua](../../config/hypr/hosts/kipp/monitors.lua)
then [input.lua](../../config/hypr/hosts/kipp/input.lua). Those files are
not defaults for other machines.

For another example, [Tars's init.lua](../../config/hypr/hosts/tars/init.lua)
loads its [monitor layout](../../config/hypr/hosts/tars/monitors.lua) and
[host shortcut](../../config/hypr/hosts/tars/keybinds.lua).

When adding a host, start its `init.lua` with `local dir, layer = ...`.
Use its actual output names in `monitors.lua` and load it with
`dofile(dir .. "/monitors.lua")`. `dofile` does not forward arguments.
To pass the shared helper to an existing host `keybinds.lua`, use:

```lua
assert(loadfile(dir .. "/keybinds.lua"))(layer)
```

Start that child file with `local layer = ...`. Don't initialize a second
helper. After a machine rename, check whether the old directory needs
renaming; the loader never falls back to another host's settings.

### 4. Local — untracked overrides

Only these three optional files load, in this order. Each receives `layer`
as its sole argument:

```text
~/.config/fuji-local/monitors.lua
~/.config/fuji-local/input.lua
~/.config/fuji-local/keybinds.lua
```

There is no automatic local `init.lua`, `window-rules.lua` or `*.lua` glob.
`fuji-local/environment.zsh` is a separate Zsh hook. Missing optional files
are skipped; unreadable files, syntax errors and errors inside an existing
file are not ignored. To undo a local change remove only your lines, or
move a dedicated file out of the load path, then reload.

## How overrides work

Load order is **not** a universal “last line wins” rule. Later `hl.config`
calls can change individual settings. Monitor matching, workspace rules,
gestures and event handlers have their own Hyprland semantics. In particular,
adding another event handler does not remove an earlier one.

Hyprland adds bindings and window rules. To deliberately replace one, reuse
the shared [layers.lua](../../config/hypr/layers.lua) helper:

- `layer.bind` unbinds the earlier handle for the **exact chord string**.
  Keep spelling, modifier order, case and spaces identical. Changing a
  chord creates another binding; it does not remove the original one.
- `layer.window_rule` disables the previous handle with the **same name**.
  Supply the complete replacement, not just fields to merge. Different
  names may both match the same app.
- Raw `hl.bind` and `hl.window_rule` calls are not tracked by the helper.
  Handles are scoped to one configuration load.

### Example: add a shortcut

Check `hyprctl binds` and the program first. For a **shared personal**
shortcut, add this after the existing declarations in User `keybinds.lua`:

```lua
layer.bind(mainMod .. " + E", hl.dsp.exec_cmd('xdg-open "$HOME"'))
```

For a **local-only** shortcut use `~/.config/fuji-local/keybinds.lua`
instead. It does not receive `settings` or inherit User's `mainMod` local:

```lua
local layer = ...
layer.bind("SUPER + E", hl.dsp.exec_cmd('xdg-open "$HOME"'))
```

Choose one. `xdg-open` needs a directory handler. For a new Fuji action,
trace `~/.local/bin/fuji COMMAND` through [CLI dispatch](../../fuji/src/main.c)
to the receiver. Match the action name, D-Bus owner and argument type
to the client's registration. For shared bindings update the
[Settings reference](../../fuji/src/panels/settings/shortcuts.c) and
[shortcut guide](../desktop/shortcuts.md); they do not infer overrides.

### Example: replace a workspace rule on one host

In that host's `init.lua`, after `local dir, layer = ...`:

```lua
layer.window_rule({
    name = "firefox-workspace",
    match = { class = "^(firefox)$" },
    workspace = "3",
})
```

This replaces the User rule for Firefox on that host only. Test with a
**new** window; an existing one need not move.

## Verify and recover

From the affected account, check the deployed targets and the two entry
points. `--verify-config` parses configuration without launching a desktop.
It evaluates Lua, so only use trusted files. A check on Kipp exercises
Kipp's host branch, not a new host's.

```sh
cfg=${XDG_CONFIG_HOME:-$HOME/.config}
data=${XDG_DATA_HOME:-$HOME/.local/share}
uname -n
realpath -e "$cfg/hypr" "$data/fuji"
Hyprland --verify-config --config "$data/fuji/hypr/hyprland.lua"
Hyprland --verify-config --config "$cfg/hypr/hyprland.lua"
```

Check each edited file with `luac -p FILE` if available. Keep a usable
display and a way to revert before changing monitor rules. Linked changes
can reload immediately. For Lua alone use `hyprctl reload` if needed, then
`hyprctl configerrors` and the relevant `hyprctl binds`, `hyprctl monitors all`,
`hyprctl devices` or `hyprctl clients`. Test the actual action. From SSH,
identify the correct instance first; no display in that shell does not
mean the desktop failed.

`fuji reload` also restarts shell clients and clears in-memory clipboard
and notification history. `fuji reload --build` builds first; its shortcut
requires the linked Fuji Makefile. Neither is needed just to read Lua.
`hyprland.start` is a login hook, not a reload hook. Verify login-only
changes in a fresh session after saving work.
