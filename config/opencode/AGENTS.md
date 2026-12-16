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

For machine setup, desktop help or managed app settings, resolve
`realpath -e "${XDG_CONFIG_HOME:-$HOME/.config}/opencode/AGENTS.md"` on the
target host. Strip `/config/opencode/AGENTS.md` to find the dotfiles checkout.
Read its `AGENTS.md`, then use `.agents/README.md` to open the relevant
`SKILL.md` directly, even when working in another project.
