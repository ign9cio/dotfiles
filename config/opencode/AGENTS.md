# Git commits

- Keep each commit focused and understandable on its own. Split unrelated
  changes into separate commits. Keep moves and renames separate from
  unrelated behavior changes. Preserve existing user work.
- Before committing, inspect the staged diff, run `git diff --cached --check`
  and follow the repository's required checks, including lint where configured.
- Write a single short conventional subject: `type(scope): concise description`.
  Use `feat`, `fix`, `refactor`, `test`, `docs` or `chore` as appropriate.
  Include a specific scope when it helps locate the change. Keep the subject
  readable in `git log --oneline`, e.g. `fix(web): preserve invoice filters after save`.
- Use **no commit body or footers**. Put rationale, issue links and verification
  in the pull request. Never append test reports, file inventories or generated
  attribution to a commit message.
- Do not rewrite shared history, force-push, merge or publish changes without
  authorization.

# Machine-specific setup

My Arch Linux setup lives in the [dotfiles repository](https://github.com/ign9cio/dotfiles).
Consult it when a task depends on how this machine is configured, even if you're
working in another project. This includes Fuji and Hyprland behavior (bindings,
displays and inputs), shell and application defaults, installer packages,
systemd services, the SSH agent and persistent Tailscale routes. For ordinary
project work, use that project's own guides.

On a configured machine, run
`realpath -e "${XDG_CONFIG_HOME:-$HOME/.config}/opencode/AGENTS.md"`.
If it resolves into a checkout at `config/opencode/AGENTS.md`, use that
checkout and start with its root `AGENTS.md` for the relevant guide and skill.
If there is no linked checkout, the remote repository can explain shared
defaults; inspect the host before treating those defaults as live settings.

Identify the intended host with `uname -n` on that machine. Trace the effective
configuration from shared defaults through hostname-specific and local
overrides, and check the live state when diagnosing a problem. For a persistent
change, edit the owning source or the appropriate host override after checking
where the live file points. Keep private keys, credentials and untracked local
overrides outside Git.
