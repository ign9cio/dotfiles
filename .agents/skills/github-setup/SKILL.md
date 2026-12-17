---
name: github-setup
description: Set up Git for a GitHub account by configuring the commit identity, loading the chosen SSH key into the managed agent, registering it with GitHub CLI, and verifying SSH access.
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
3. Ask whether to use an existing key or create one. Unless already supplied,
   ask **“What filename should the SSH key use under `~/.ssh/`, or what full
   path should I use?”** Wait for the answer. Never silently choose a default
   or use the GitHub key title as the filename.

   Load `@ssh-agent-key` (skill ID `ssh-agent-key`) and pass it the chosen
   path and whether to create or load the key. Use the user's `ssh-agent.service`
   throughout. In **each** shell invocation that uses the agent, set:

   ```bash
   export SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket"
   ```

   The skill must also configure login-time loading through `ssh-add.service`,
   adding a `ssh-add.service.d` drop-in when the key uses a custom filename under
   `~/.ssh/` rather than an OpenSSH default name, and verify that the unit is
   enabled and succeeded. Do not finish with only a key loaded into the running
   agent: that key vanishes when the agent restarts. If the key is
   passphrase-protected or the unit is blocked by host policy, report that it
   remains interactive-only.

   Set `public_key="$key.pub"`. If missing, derive the public key with
   `ssh-keygen -y -f "$key"` in a user-facing terminal and save only the
   public output to a new file. Match `ssh-keygen -lf "$public_key"` against
   `ssh-add -l` on that socket before registration. Never upload the private key.
4. Use GitHub CLI (`gh`, installed by both profiles) for sign-in and key
   registration. Check `gh auth status --hostname "$host"`. If sign-in is
   required, have the user complete browser authentication from a user-facing
   terminal on the target host:

   ```bash
   gh auth login --hostname "$host" --web --skip-ssh-key --scopes admin:public_key
   ```

   Keep `--skip-ssh-key` even if the user chooses SSH as their Git protocol.
   Only the key selected in step 3 should be registered. Verify the active
   account with `gh api --hostname "$host" user --jq .login` before listing
   or uploading keys. If the matching account lacks permission to upload,
   have the user approve `gh auth refresh --hostname "$host" --scopes admin:public_key`
   in their terminal, then verify the login again.

   Compare the key type and public key data (the first two fields of the
   `.pub` file) with the `key` fields returned by
   `gh api --hostname "$host" --paginate user/keys --jq '.[].key'`.
   If the key is absent, confirm its title and run
   `GH_HOST="$host" gh ssh-key add "$public_key" --title "$title" --type authentication`.
   Check the list again to confirm registration. Never request tokens or
   passphrases in chat, switch accounts silently, or remove existing keys.
5. On first connection, verify the host key against GitHub's published
   fingerprint (or the Enterprise administrator's fingerprint). Test with the
   public key so the service agent supplies the signature:

   ```bash
   export SSH_AUTH_SOCK="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket"
   ssh -T -o IdentityAgent="$SSH_AUTH_SOCK" -o IdentitiesOnly=yes -i "$public_key" "git@$host"
   ```

   GitHub may return exit status 1 after successful
   authentication because it offers no shell; check that its greeting names the
   expected account. This tests the selected key. If ordinary Git SSH would pick a
   different key, offer a dedicated SSH host alias and repository-specific remote
   URL. Change remotes or SSH configuration only with approval; preserve the
   existing repository owner, name, and fetch/push destinations.

Report the effective commit identity, SSH account, key fingerprint, and
whether `ssh-add.service` is enabled for login-time loading. Clearly call out
any remaining sign-in, registration, persistence, or SSH verification step.
