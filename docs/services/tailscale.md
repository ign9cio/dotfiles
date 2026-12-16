# Tailscale SSH and private HTTPS routes

Both installer profiles enable `tailscaled`, offer sign-in, enable Tailscale SSH
and run `tailscale-routes apply`. After setup, edit the configuration and run
the CLI directly. Tailscale keeps background routes across reboots. There is
no extra route daemon and no dependency on an editor or desktop session.

## Manage routes

For example, to publish a music server **only on Tars**, first verify `uname -n`
prints `tars` on that machine. Add this line to `config/tailscale/hosts/tars.conf`:

```text
# name   HTTPS port   local HTTP server
music    8443         http://127.0.0.1:8096
```

Run these on Tars as your usual user:

```bash
curl -I http://127.0.0.1:8096/
tailscale-routes diff
tailscale-routes apply
tailscale-routes status
```

`diff` previews **all** changes for this node. Check the ports and any removals.
`apply` invokes `sudo` for individual Serve changes. `status` shows configured
routes and their private URLs. Open the printed `https://…:8443` address from
another signed-in device. The URL uses the node's MagicDNS name; the route name
is a label, not a subdomain. Port 443 is omitted from URLs.

Change the target on the same line to update a managed proxy. Delete the line
to retire it. Review `diff`, apply again and verify `diff` is empty. Revert
the edit and apply to undo a change. Neither Git pulls nor edits alter live
Serve state on their own. Apply on each affected machine.

### Choose the scope

The [CLI](../../bin/tailscale-routes) combines these files under
`${XDG_CONFIG_HOME:-$HOME/.config}/tailscale/`:

| File | Scope |
| --- | --- |
| [routes.conf](../../config/tailscale/routes.conf) | Required shared list. It may be empty. The shipped entry is a personal default; replace it with any set of routes. |
| [hosts/](../../config/tailscale/hosts/README.md)`<hostname>.conf` | Optional tracked additions for the exact Linux `uname -n`, independent of the Tailscale device name. |
| `local.conf` | Optional additions on this machine, outside Git. |

The installer links `routes.conf` and `hosts` individually. Edit their tracked
sources. Keep `local.conf` beside those links. Before renaming a machine, move
its host file too: a missing entry can schedule removal of a managed proxy.

Use whitespace-separated fields. `#` starts a comment. Files are data, never
sourced as shell scripts. Names (letters, digits, `_` and `-`) and HTTPS
ports must each be unique across all three files. Ports are decimal 1–65535.
Each port serves `/` from one `http://127.0.0.1:PORT` target.

An optional fourth field requires a specific HTTP response **before adding or
changing** a proxy. For example:

```text
metrics  9443  http://127.0.0.1:3000  200:/health
```

This sends a local GET with a five-second timeout. `401:/api/info` checks that
an anonymous request receives an authentication challenge. Without a check,
the proxy can be configured before the application starts. `status` reports
Serve configuration, not application health. Checks never stop existing routes.

### Ownership and troubleshooting

| Result | Meaning |
| --- | --- |
| `add`, `update`, `remove` | Proposed changes on an unused or previously managed port. |
| `active` | The managed route matches. |
| `external` | A matching proxy already existed, including on older installations. It stays unmanaged. Removing its declaration leaves it running. |
| `forget` | Both declaration and live route are gone. Apply clears the stale record. |
| `conflict` | The port differs from the last managed value, has extra handlers, or is used by another proxy, foreground session, TCP forwarder or Funnel. Inspect `tailscale serve status --json` and resolve ownership or pick a different port. |

Only routes created by this user through the CLI have records under
`${XDG_STATE_HOME:-$HOME/.local/state}/tailscale-routes/<node-id>/`.
Keep these out of Git. Losing a record makes a matching route external.
To migrate an external route, first verify its exact owner and target, then
retire it using its original management method and run `apply` to recreate it.
This briefly interrupts access; use a different connection for that operation.
Never reset all Serve configuration to fix one port.

Malformed declarations abort before any changes. An individual port conflict,
failed check or Serve error returns nonzero but other ports can still succeed.
Inspect `diff` and retry after correcting the issue. The installer reports
`tailscale-serve` pending on failure. Other modules report their own results.

## Sign-in and access

On an unattended install, connect in a terminal first:

```bash
sudo systemctl enable --now tailscaled.service
sudo tailscale up
tailscale status
sudo tailscale set --ssh=true
```

Approve the node in the admin console if required. The installer skips `up`
when already connected. `set --ssh=true` preserves unrelated preferences.
[Tailscale SSH policy](https://tailscale.com/kb/1193/tailscale-ssh) determines
which identities can sign in as which users. This is independent of the
[local SSH agent](ssh.md). SSH failure does not disable HTTPS.

Enable MagicDNS and HTTPS Certificates in the [DNS settings](https://console.tailscale.com/admin/dns).
Serve may print a consent URL. Certificates put the machine's DNS name in
public certificate transparency logs. [Serve](https://tailscale.com/kb/1312/serve)
is private to the tailnet. Restrict access to the intended identities and TCP
ports in tailnet policy and keep application authentication enabled.

## Standalone use

With Bash, `jq`, `flock` (util-linux), `curl`, `sudo` and a connected Tailscale
client, you can use the CLI without running the installer. From a checkout
with no existing route files or links:

```bash
cfg="${XDG_CONFIG_HOME:-$HOME/.config}/tailscale"
mkdir -p "$HOME/.local/bin" "$cfg"
ln -sT "$PWD/bin/tailscale-routes" "$HOME/.local/bin/tailscale-routes"
ln -sT "$PWD/config/tailscale/routes.conf" "$cfg/routes.conf"
ln -sT "$PWD/config/tailscale/hosts" "$cfg/hosts"
tailscale-routes diff
```

Alternatively create a regular `routes.conf` and `hosts/` there for independent
configuration. See the [bundled agent skill](../../config/opencode/skills/tailscale-routes/SKILL.md)
for persistent routes. For temporary development previews use the
[preview workflow](opencode.md#project-preview-skill).
