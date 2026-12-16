# Layout and recovery

Capture current effective outputs, including disabled ones, and preserve the
exact pre-edit files outside the checkout. Check existing unsaved changes.
For a risky change, arrange a tested recovery path first: a second accessible
session or a timed restore of just the edited file and reload on the correct
instance. Cancel the timer only after the user confirms a usable display.
Never disable the last usable output or rely on an unverified new one.

Use the installed Hyprland version's Lua API. Read `docs/development/fuji.md`
and follow `fuji/hypr/hyprland.lua` → `config/hypr/hyprland.lua` →
`config/hypr/hosts/<uname -n>/init.lua` → `$XDG_CONFIG_HOME/fuji-local/monitors.lua`
(default config root `~/.config`). For a tracked host, ensure `init.lua`
loads the new file, preserving its other imports. For a local layout use the
last layer. Keep the shared preferred-mode fallback for unknown screens.
Use Kipp's files as syntax examples, never as another computer's wiring.

- Use `hl.monitor` with the actual connector, advertised mode, scale and
  position. Start with preferred mode; try a lower advertised refresh to
  isolate bandwidth problems. Account for rotation **before** scaling.
  A 3840×2160 screen at 2× occupies 1920×1080 logical units; a screen directly
  right of it starts at `1920x0` when the first starts at `0x0`.
- Use `hl.workspace_rule` for numbered workspace placement. Check where
  existing windows went before moving anything. Avoid pinning everything to
  a removable output. For mirrors, check common modes and aspect ratio.
- Stage Lua safely; linked edits may reload immediately. Check each candidate
  with `luac -p` if installed, then apply and use `hyprctl reload` if needed.
  Check `hyprctl configerrors` and compare `hyprctl -j monitors` with the plan.
  On failure restore the original content (or remove only the newly created
  override), reload and verify. No full shell restart is needed.
