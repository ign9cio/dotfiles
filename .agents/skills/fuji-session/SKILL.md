---
name: fuji-session
description: Apply Fuji changes to a running desktop, rebuild development binaries, restart individual services or recover from a failed reload.
---

# Apply the smallest live change

1. Check the [installation paths](../../../fuji/docs/architecture.md#path-contract)
   and `systemctl --user is-active hyprland-session.target` as the desktop
   owner. Confirm the linked checkout matches the edited tree. On SSH or WSL,
   distinguish an unavailable display from a failed unit. Never launch a second
   session to diagnose the first.
2. Use the [reload table](../../../fuji/docs/development.md#which-changes-go-live)
   and [unit index](../../../fuji/shell/README.md#client-index). Apply catalog
   values with `fuji refresh`, inspect `hyprctl configerrors` after Lua reload,
   and use `systemctl --user daemon-reload` for changed unit definitions.
   For a packaged system use [fuji-package](../fuji-package/SKILL.md).
3. For development C edits run `fuji build`. On failure **stop before
   restarting**; inspect the first compiler or initialization error. Test fixes
   with `make check-shell` before rebuilding the live cache. A successful
   isolated check alone never updates the running executable.
4. Restart only affected services, e.g. `fuji session restart fuji-panels`.
   Wait for dialogs to close before replacing the portal backend. A full
   `Super+Shift+R` loses clipboard and notification history; `Super+Ctrl+Shift+R`
   builds first. Reserve these for intentional shell-wide changes.
5. Check `systemctl --user show fuji-panels.service -p MainPID -p ActiveState`
   with the actual unit. Compare `/proc/PID/exe` and the expected executable
   by inode (`test /proc/PID/exe -ef PATH`). Repeat the original action and
   inspect the current boot's unit journal if it fails. Report the client
   replaced and any changes still waiting for a new session.
