# OpenCode services and preview

## OpenCode over Tailscale

Traffic follows this path:

```text
Your signed-in Tailscale device
  -> https://<host>.<tailnet>.ts.net:443 (Tailscale Serve)
  -> http://127.0.0.1:49374 (authenticated OpenCode V2 shared server)
```

The server never binds to the LAN. Setup uses **Serve**, not public Funnel or
OpenCode's public OpenTunnel remote access. Provider credentials, configuration,
and chat sessions remain local and are reused. A server password is always required;
activation can replace the generated/existing password without changing provider credentials.
Access still permits commands as your Linux user: protect both the tailnet and
your OpenCode pairing links as carefully as shell access.

1. Both profiles include Tailscale in the [shared packages](../../installer/packages/terminal.txt)
   and activate the service during setup. Install Tailscale on your other devices
   and join the same tailnet.

2. Enable **MagicDNS** and **HTTPS Certificates** in the tailnet's
   [DNS settings](https://console.tailscale.com/admin/dns). Serve can also print a
   consent URL when prerequisites are missing. HTTPS certificates publish the
   machine's DNS name in public certificate-transparency logs, not the service itself.

3. If setup reported `opencode-tailscale` as pending, resolve the reported issue
   and rerun your original profile (`./install` or `./install --headless`) outside
   an active agent session. Configuration changes can restart the server.
   If activation succeeded, skip to step 4.

   Activation first runs `sudo systemctl enable --now tailscaled.service`. If the
   client needs login or is disconnected, an interactive run then invokes
   `sudo tailscale up` without reset flags. Follow its browser sign-in link.
   An already-connected client is left signed in; device approval requirements
   are reported separately. OpenCode is not stopped until Tailscale is connected
   and its Serve configuration has passed the preflight.

   For unattended activation, authenticate beforehand from your terminal:

   ```bash
   sudo systemctl enable --now tailscaled.service
   sudo tailscale up
   tailscale status
   ```

   Without a terminal, the installer requires an authenticated Tailscale client.

   After the Tailscale preflight, setup prompts for a new server password with hidden
   input and confirmation. Use at least 8 characters. Press Enter to keep OpenCode's
   generated/existing password. Input is validated before the OpenCode server is stopped.
   Password changes invalidate existing browser/app pairings; unchanged passwords are not reset.

   For unattended runs, supply `OPENCODE_PASSWORD` through your secret manager or
   process environment. An explicitly empty value is rejected. Without a terminal
   or that variable, setup preserves the generated/existing password. Dry runs never change the password or prompt for it.

   The password is saved using OpenCode's supported service commands in its private
   configuration, not this repository or the PATH environment file. Setup does not
   echo it, trace it with `bash -x`, or include it in its command output. However,
   OpenCode's setter accepts the password as a process argument, which can briefly
   be visible to local process inspection; consider that limitation on shared hosts.
   Do not put passwords in shell history, Git, or setup logs.

   This enables `tailscaled`, enables user lingering for boot/logout startup,
   enables `opencode.service` to keep the shared server available, disables OpenTunnel
   remote access, verifies HTTP 401 without credentials and HTTP 200 for any newly
   supplied password, and creates a persistent private HTTPS proxy.
   Existing conflicting :443 Serve/Funnel
   configuration is rejected; unrelated ports are not reset or overwritten.

4. Use the private URL printed by the installer. Generate a short-lived one-time
   browser/app pairing link from the host:

   ```bash
   opencode pair --url https://your-host.your-tailnet.ts.net
   ```

   Do not paste pairing links into Git or public logs. For CLI clients, use
   `opencode --server https://your-host.your-tailnet.ts.net` with `OPENCODE_PASSWORD`
   set securely to your server password. Do not use the V1 password variable names.

## Manage the server

The installer captures your shell's PATH in `~/.config/dotfiles/opencode.env`
(mode 0600), so NVM-installed OpenCode and development tools work under systemd.
If your tool paths change, rerun the same installer profile and restart the unit
with `systemctl --user restart opencode.service` outside an active agent session.

[The user unit](../../config/systemd/user/opencode.service) runs a
[supervisor](../../config/systemd/user/opencode-supervise.sh) that checks
`127.0.0.1:49374` every five seconds. If the
port is free, it asks OpenCode to start its shared server with
`opencode service start`. If a client already started the server, the supervisor
leaves it running. The unit's status tracks the supervisor; check the backend
itself with `opencode service status`. A listening port alone does not confirm
that OpenCode is responding. Stopping only the server lets the supervisor start
it again. For maintenance, stop the unit first, then run `opencode service stop`.

```bash
systemctl --user status opencode.service
journalctl --user -u opencode.service
opencode service status
sudo tailscale serve status
```

Tailnet access rules still apply. On a shared tailnet, restrict TCP 443 on this
host to your own identity/devices. Adding a narrow grant does not override an
existing allow-all rule; review the complete policy. OpenCode authentication
remains enabled as an additional layer. No public router ports need to be opened.

To remove only this endpoint (without resetting unrelated Tailscale services):

```bash
sudo tailscale serve --bg --https=443 http://127.0.0.1:49374 off
systemctl --user disable --now opencode.service
```

Lingering is account-wide; disable it only if no other user service needs it.
Stopping this unit does not prevent a later OpenCode CLI invocation from starting
its normal shared service again, but removing the Serve endpoint removes tailnet access.

## Project preview skill

`config/opencode/skills/tailscale-preview/` is an instruction-only OpenCode skill.
Both profiles link the bundled skills with this directory symlink on a fresh account:

```text
~/.config/opencode/skills -> <checkout>/config/opencode/skills
```

If `skills` is already a local directory, the installer links each bundled
skill inside it so other skills remain available. Installation does not start a preview.

To install only this skill, without rerunning setup or replacing an existing
skills directory, run from the repository root:

```bash
skills_dir="${XDG_CONFIG_HOME:-$HOME/.config}/opencode/skills"
mkdir -p -- "$skills_dir"
ln -sT -- "$PWD/config/opencode/skills/tailscale-preview" "$skills_dir/tailscale-preview"
```

If the destination already exists, inspect it instead of forcing replacement.
Then ask OpenCode, for example:

```text
@tailscale-preview Check whether this project's app is ready for a remote preview. Do not start anything.
@tailscale-preview Give me a private Tailscale preview of the app I am working on.
@tailscale-preview Show the status of this project's preview.
@tailscale-preview Stop only this project's preview.
```

The skill discovers the current project and device rather than hardcoding either.
It preserves existing dev commands, checks browser API URLs and server-side API
addressing, and proposes preparation with the Baas/LazyFinance reference PRs if an
Angular app is not ready. It does not create a special preview entrypoint, patch
Angular, disable SSR, or silently change project configuration.

Serving requires an already-connected Tailscale client, HTTPS/MagicDNS support,
permission to configure Serve, and the project's normal runtime/dependencies.
The skill uses an unused HTTPS port starting at 8443 and a loopback frontend;
OpenCode's 443/49374 endpoints and unrelated services are left alone. Access
still follows tailnet policy. Firebase domains, OAuth/cookies, generated links,
or application-level Origin checks may need separate setup.

Temporary foreground serving belongs to a managed job with a reported lifetime.
Persistent `--bg` serving requires explicit approval and remains configured until
stopped, even across reboots. The agent records ownership outside the checkout
and supplies a matching stop procedure; it never resets all Serve configuration.
Building/installing the skill does not publish apps or alter any live server.
