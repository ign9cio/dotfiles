---
name: tailscale-routes
description: Add, change, remove, inspect or apply persistent private Tailscale Serve HTTPS routes using the installed tailscale-routes CLI and shared, per-host or local manifests. Use tailscale-preview for temporary development previews.
---

# Persistent Tailscale routes

If the serving machine is remote, follow `tailscale-ssh` for browser approval
and cleanup. Preserve requested persistent routes during cleanup.

1. Work on the intended serving machine. Check `uname -n`, `command -v tailscale-routes`,
   `tailscale-routes status` and `tailscale serve status`. Confirm the local
   HTTP port, intended clients and HTTPS port. For a new route check the
   backend with `curl --noproxy '*' -I http://127.0.0.1:PORT/`. Do not change
   application bindings, SSH settings or tailnet policy to resolve a conflict.
2. Set `cfg="${XDG_CONFIG_HOME:-$HOME/.config}/tailscale"`. Inspect
   `readlink -f "$cfg/routes.conf"` and `readlink -f "$cfg/hosts"` to find the
   actual dotfiles checkout, even when working in another project. Read
   `docs/services/tailscale.md` there. Check all applicable files before editing.
3. Default to `hosts/$(uname -n).conf` for a single host, `local.conf` for
   untracked changes, or `routes.conf` only for an explicitly shared service.
   Edit the resolved source, preserving symlinks, comments and unrelated edits.
   Use a unique label and port, e.g. `music 8443 http://127.0.0.1:8096`.
   Add an optional fourth field like `200:/health` only for a known response.
   Delete just the requested declaration to retire a managed route.
4. Run `tailscale-routes diff`. It covers the entire node. If unrelated changes,
   conflicts or unexpected removals appear, report them before applying. For
   a proposal or inspection stop here. For a requested deployment run
   `tailscale-routes apply` as the normal user; let sudo handle Serve writes.
   Never use Funnel, reset Serve, edit ownership records or take over external
   routes. Keep another connection available if changing your own access path.
5. Check `tailscale-routes status`, `tailscale-routes diff` and the intended
   HTTPS URL. Verify the expected response, including an authentication challenge
   where appropriate. Report the URL, changed file and any pending ports. A
   failure can leave other changes applied. To roll back, revert only your
   declaration, review the diff and apply again. Do not rerun the installer.
