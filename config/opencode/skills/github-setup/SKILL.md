---
name: github-setup
description: Set up Git for a GitHub account by configuring the commit name and email, creating or loading an SSH key, registering its public key with GitHub, and verifying the account over SSH.
---

# Set up GitHub

1. Confirm the GitHub host and account login, the desired Git commit name and
   email, and whether to configure this repository or the user's global defaults.
   The commit name can differ from the GitHub login. Use an email verified on the
   intended account or the exact GitHub-provided `noreply` address from the account's
   email settings. Do not guess it. For multiple accounts, prefer repo-local
   identity unless the user asks for a global default.
2. Inspect the effective `user.name` and `user.email` with `git config --show-origin`.
   Set the confirmed values with `git config --local user.name "$name"` and
   `git config --local user.email "$email"` inside the intended repository.
   Substitute `--global` only for the confirmed global scope. Verify the values
   afterward, and report any repository override. Do not rewrite existing commits.
3. Load `@ssh-agent-key` (skill ID `ssh-agent-key`) to add the user's selected
   private key to the dotfiles SSH agent. If no key path was supplied, consult
   the user before creating one as described in that skill. Identify the matching
   public key and verify its fingerprint before registration. If the `.pub`
   file is missing, derive the public key with `ssh-keygen -y -f "$key"` in a
   user-facing terminal if needed. Never upload the private key.
4. Confirm the intended account and a title for the authentication key. If
   GitHub CLI is available, check `gh auth status --hostname "$host"` and
   `gh api --hostname "$host" user --jq .login`. Only upload if that login matches
   the confirmed account. Check existing authentication keys to avoid duplicate
   registration. Use `GH_HOST="$host" gh ssh-key add "$public_key" --title "$title"`.
   If authorization is missing, let the user sign in or approve the `admin:public_key`
   scope in their terminal, or guide them to **Settings → SSH and GPG keys** on the
   correct GitHub host. Then verify registration before continuing. Never request
   tokens or passphrases in chat, switch accounts silently, or remove existing keys.
5. With the same agent socket, run
   `ssh -T -o IdentitiesOnly=yes -i "$key" "git@$host"`. On first connection,
   verify the host key against GitHub's published fingerprint (or the Enterprise
   administrator's fingerprint). GitHub may return exit status 1 after successful
   authentication because it offers no shell; check that its greeting names the
   expected account. This tests the selected key. If ordinary Git SSH would pick a
   different key, offer a dedicated SSH host alias and repository-specific remote
   URL. Change remotes or SSH configuration only with approval; preserve the
   existing repository owner, name, and fetch/push destinations.

Report the effective commit identity, SSH account, and key fingerprint. Clearly
call out any remaining sign-in, registration, or SSH verification step.
