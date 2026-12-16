# Local development

Use the project's own instructions, pinned runtime files, lockfile and scripts.
For a new checkout confirm the source and destination, preserve existing
changes, and use its documented dependency command. Prefer project-local
tools over system-wide runtime replacements. Verify the requested start,
build or test command. Do not invent secret values or print `.env` files.

- **Port busy:** on the affected host inspect the specific local listener,
  e.g. `ss -ltnp 'sport = :3000'`. Identify the owner and whether the app
  already works. Reuse the running instance, choose another supported port
  or stop the confirmed owner gracefully. Never kill every matching process.
- **Docker:** follow `docs/services/docker.md`. Check daemon, context,
  `docker compose ps` in the correct project and bounded, redacted service
  logs. Distinguish health checks, container ports, host publishing and bind
  mounts. Restart only the affected service. Preserve volumes and data.
- **Keep a server running:** confirm account, lifetime and working directory.
  Prefer a user service for a user-owned foreground application. Check paths
  outside the interactive shell, restart policy, existing process managers
  and logging. Verify the unit, then the application response. Lingering
  affects the whole account; explain before enabling. Private publishing is
  a separate request handled by `tailscale-routes`.
- **Git trouble:** inspect `git status -sb`, staged and unstaged changes and
  recent history. Preserve work before resolving conflicts or restoring a
  specific path. Use the reflog to locate lost local commits; recover on a
  new branch before altering the current one. Never discard work or rewrite
  published history to make an update pass.
