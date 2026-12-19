---
name: sync-setup
description: Install the dotfiles on an existing Arch system or sync an installed checkout with upstream and deploy its changes for desktop or headless use.
---

# Bring a machine up to date

For remote work over Tailscale, follow `remote-assist` for sign-in and cleanup.
Keep requested profile packages separate from temporary troubleshooting tools.
For a new installation read [first setup](references/first-setup.md).
For a running system first identify the host, desktop owner, active login,
linked checkout and whether a remote connection or agent depends on it.
Never run a desktop install just because a shell cannot reach the display.

1. In that checkout read `AGENTS.md`. Check `git status -sb`, the current
   branch, expected upstream and local overrides. Fetch the confirmed remote.
   Compare `git rev-list --left-right --count 'HEAD...@{upstream}'` and
   `git diff --name-status HEAD '@{upstream}'`. For diverged history, missing
   upstream, a detached checkout or overlapping edits, stop and explain.
   Never reset, auto-stash or clean a user's work. For a preview do not pull.
2. Check impact **before** updating: linked config may apply immediately,
   including monitor changes. Record the old revision, preserve a recovery
   path and use a fast-forward only on the intended branch. Do not assume
   Git can undo package, preference or database changes.
3. Apply just the relevant rows below, using the updated repository guides.
   Also check for incomplete earlier deployments even if Git is current.

| Change | Action |
| --- | --- |
| Linked files, docs, skills | Check resolved targets. Only global utilities need installation links. Keep `.agents/skills` in the checkout. Preserve unrelated skills. |
| Hyprland Lua | Use `fuji-hyprland` for `fuji/hypr/`, `dotfiles-config` for `config/hypr/` and local overrides, and `monitor-setup` for physical layouts. |
| Fuji C, resources, Makefile | Follow [fuji-session](../fuji-session/SKILL.md) for targeted deployment. |
| User units | Check linked paths and enabled targets. `systemctl --user daemon-reload`, then restart only affected units if needed. Avoid interrupting live dialogs or the current agent. |
| Routes | Review `tailscale-routes diff` and use `tailscale-routes` for requested changes. A Git pull alone doesn't apply routes. |
| Package lists, links or install migrations | Read the owning module and preview the matching profile with `--dry-run`. Explain the system upgrade and service effects before applying. Never include `--cleanup` as part of sync. |

4. Verify target revision, deployed links, affected service and the original
   workflow. Report applied, already current and deferred items, especially
   what requires a fresh login. Preserve machine-only `fuji-local` overrides.
