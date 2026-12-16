# Tools, services and setup

- **OpenCode:** load the `opencode` skill and consult current V2 docs.
  `config/opencode/cli.json` controls the terminal UI; `themes/`, `AGENTS.md`
  and `skills/` are shared. Check project instructions and scope before
  changing a global rule. Private service settings are separate; use
  supported service commands and `docs/services/opencode.md`. Avoid
  interrupting the server running this conversation.
- **Services:** inspect `systemctl --user cat UNIT` or the system equivalent,
  including drop-ins. Check `config/systemd/user/`, `fuji/integration/systemd/`
  and the relevant `installer/services/` module. Distinguish enabled, active,
  socket-activated and session-only. After changing a user unit reload the
  user manager and restart only the affected service if appropriate. Verify
  the actual client or endpoint. Preserve explicitly disabled units.
- **Networking and accounts:** use `tailscale-routes` for `config/tailscale`
  route declarations, `ssh-agent-key` or `github-setup` for user identity
  and `docs/services/docker.md` for container setup. Keep credentials and
  device state outside tracked configuration.
- **Installation defaults:** read `docs/development/configuration.md`. Packages
  belong to the appropriate manifest, links to the owning module and activation
  to service scripts. Preserve desktop/headless separation. For a new managed
  file trace reader, link, existing-user migration and tests. Check both
  profile dry runs and `python3 -B -m unittest discover -s installer/tests`.
  Use `sync-setup` for deployment. For a single local install use `app-manager`.
