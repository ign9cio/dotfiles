---
name: fuji-guide
description: Teach someone to use Fuji, find a window or recent download, navigate workspaces, take screenshots, use clipboard history, find settings and discover shortcuts without Linux vocabulary.
---

# Help someone find their way

Use `docs/desktop/overview.md`, `shortcuts.md` and `apps.md` in the linked
dotfiles checkout. Give one short route first. Super means the Windows or
Command key. Say what to look for, and how to close a panel (`Esc`). For a
changed binding check the live `hyprctl binds` and personal overrides.

- Start an app: `Super+S`, type a few letters, Enter. Settings: click the
  mountain or `Super+,`, then `Ctrl+K` to search. Settings → Shortcuts
  is searchable. Right-click the speaker for the mixer; left-click mutes.
- “Nothing opened”: check for an existing window before relaunching. The
  usual destinations are browser, terminal, editor, chat and video on 1–5.
  `Super+Z/X/C/V/B` switches in that order; adding Ctrl **moves** a window.
  Inspect `hyprctl -j clients | jq 'map({class,workspace:.workspace.name,monitor})'`
  on the correct instance. Focus the requested workspace if asked. Avoid
  collecting document titles. If no window exists use `app-manager`.
- `Print` selects a region; `Super+Print` captures the screen; `Shift+Print`
  captures the window. Check Settings → Shell for the screenshot folder;
  default `~/screenshots`. `Super+Shift+V` opens clipboard history, `Super+N`
  notifications. Teach these without reading the user's private histories.
- For “yesterday's PDF”, ask which app or folder if ambiguous. Use the
  configured download directory (`xdg-user-dir DOWNLOAD` if available), local
  calendar dates, type and approximate name. Search only plausible locations
  by metadata, e.g. `find "$dir" -maxdepth 2 -type f -iname '*.pdf' -mtime -2`.
  Distinguish modified time from download time. Offer the few closest matches;
  confirm which one before opening or moving it.

If a documented control is missing, distinguish the stock Hyprland login
from Fuji before treating the problem as a broken desktop.
