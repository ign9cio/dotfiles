---
name: app-manager
description: Install, update, remove or fix a specific app on this machine, set file associations or manage app startup, project dependencies, local ports, Docker and app services.
---

# Manage an application

Identify the exact app, host, desired result and scope. Check `command -v`,
the launcher entry, `pacman -Qo` on the resolved executable and `pacman -Qi`.
Check Flatpak, npm or a standalone install only if applicable. Avoid duplicate
copies and use the original package manager.

- **Install:** prefer official Arch packages (`pacman -Si NAME`). Explain
  that `sudo pacman -Syu --needed NAME` includes system updates. Review
  conflicts, provider choices and transaction size. Never refresh databases
  alone for a partial upgrade. For AUR review the source and build instructions
  before using a helper as the normal user. If requested for future installs,
  use `dotfiles-config` for the manifest. For a system-wide upgrade use
  `system-maintenance`.
- **Remove:** inspect reverse dependencies and proposed removals. Start with
  the named package only. Distinguish uninstalling an app from deleting its
  profiles, documents or saved logins. Explain if setup will reinstall it.
- **Won't launch:** check existing windows with `fuji-guide`, desktop entry
  executable and environment, launch once in the right graphical session and
  inspect relevant errors. Try a temporary profile only if supported. Preserve
  the real profile. Verify through the launcher, not just a version command.
- **Open with:** determine the MIME type via `xdg-mime query filetype FILE`,
  record `xdg-mime query default TYPE`, verify the installed desktop ID, then
  use `xdg-mime default ID.desktop TYPE`. Use `xdg-settings` for browser
  defaults. Verify the association and test with a harmless sample.
- **At login:** distinguish a graphical app from an always-on service.
  Check existing startup hooks and user units before adding one. Use an
  existing login mechanism, not a config-reloaded callback. Check for a
  single instance after the next login.

For development projects, containers and persistent services read
[local development](references/development.md).
