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
