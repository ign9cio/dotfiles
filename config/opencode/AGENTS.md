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

## Helping with everyday tasks

- Start with the user's goal, in plain language. For “how do I…?” give the
  shortest working graphical path or shortcut and what they should see. For
  “do it”, carry out the task and verify the outcome. Explain unfamiliar terms
  when they matter. Do not require someone to know which Linux component failed.
- Consult the relevant global skill, even outside the dotfiles checkout.
  Use `dotfiles-config` to trace and change managed settings across apps,
  the terminal, editor, desktop, services and installation profiles.
  For example, use `fuji-guide` for a missing window, `desktop-recovery` for a
  missing bar, `monitor-setup` for screens or lid behavior, and `device-help`
  for sound or peripherals. Repository skills cover implementation details.
- Reuse the user's answers. Ask about scope only when unclear: this session,
  local to this machine, tracked for this hostname, or shared across installs.
  Prefer the narrowest reversible change. Protect unsaved work, connectivity,
  histories and other people's sessions. Flag interruptions before causing them.
- For problems, distinguish observations from guesses. Test one likely cause
  at a time and repeat the original action afterward. Say what changed, how to
  undo it, and what still needs a person at the machine to confirm.
