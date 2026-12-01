# Serving and cleanup

These are operational instructions for an explicitly requested preview, not
commands to execute while merely installing or inspecting this skill.

## Read-only preflight

- Require `tailscale`, an HTTP checker such as curl, a JSON parser such as jq,
  a listener inspector such as `ss`, and the project's existing runtime.
  Do not install missing tools or start/sign into Tailscale automatically.
- Read `tailscale status --json`. Require `BackendState: Running`; obtain only
  the needed self DNS/tailnet fields rather than displaying the entire peer list.
  Trim the trailing dot from `Self.DNSName`, validate it as a DNS hostname, and
  use it verbatim for the HTTPS certificate name. Never substitute `HostName`.
- Read `tailscale serve --help` for installed syntax and
  `tailscale serve status --json` for configuration. Inspect TCP, Web, Funnel,
  and nested foreground/session configuration, not just OS listeners.
  If configuration cannot be inspected reliably, stop rather than overwrite it.
- Require the tailnet's HTTPS certificate/MagicDNS prerequisites and appropriate
  access to the chosen port. If consent, privilege, or ACL setup is needed,
  explain it to the user. Never reset the node, change operator permissions,
  edit ACLs/grants, force consent, or use Funnel.

## Operator permission preflight

For Linux automation, check whether the account actually running the agent is
Tailscale's configured operator. Do this read-only, before starting the app or
attempting any Serve mutation:

```bash
id -un
tailscale get --json operator
```

Compare the JSON `operator` value with `id -un`, not `$USER` or `$SUDO_USER`.
On versions without `tailscale get`, use the filtered read-only fallback:

```bash
tailscale debug prefs | jq '{OperatorUser}'
```

Do not display the rest of the preferences. A matching operator passes this
prerequisite; it does not guarantee every Serve operation is permitted. A
successful read-only status command alone does not prove mutation permission.
Never create a test mapping or change preferences to probe access.

If the operator is empty, names another account, or cannot be read/verified,
stop automated startup/publication and explain the result. Do not replace an
existing different operator silently. If running as root, recommend running
the agent as an ordinary account; do not suggest `--operator=root`.

Give the user both choices:

1. **Enable future automation once**, from a terminal as the same ordinary
   account that runs OpenCode:

   ```bash
   sudo tailscale set --operator="$(id -un)"
   ```

   Explain that this delegates local Tailscale administration, not just preview
   ports. It is broader than Serve access and does not bypass tailnet policy.
   Recommend it, but do not run it or claim access was enabled.

2. **Run this preview manually without granting operator access.** Finish only
   the safe read-only planning needed to identify the app command, loopback
   target, free HTTPS port, and URL. Return copy-paste commands with those actual
   values and shell quoting, not unresolved placeholders. Include:
   - The project directory and existing frontend command, with any already-
     supported host/port/API overrides; no sudo for the application.
   - The exact privileged foreground Serve command, following this template:

     ```bash
     sudo tailscale serve --https="$https_port" "$target"
     ```

     Tell the user to keep that terminal open and use Ctrl+C there to remove
     the foreground share, then stop their frontend in its own terminal.
   - Only if a persistent lifetime was requested/approved, provide the matching
     start and stop commands instead:

     ```bash
     sudo tailscale serve --bg --https="$https_port" "$target"
     sudo tailscale serve --bg --https="$https_port" "$target" off
     ```

     Explain that the background share persists until removed, including across
     reboots. For an existing preview needing privileged cleanup, provide only
     the appropriate verified removal command, not a new startup command.

Never execute these sudo commands from the skill, change sudoers, collect a
password, or grant operator access automatically. If Serve configuration cannot
be inspected safely, do not guess a free port or output an unsafe publication
command: give the read-only `sudo tailscale serve status --json` command for the
user to run first, then finish the concrete plan from that result.

For a startup request, state that the agent did not start a preview. If the user
runs the commands and asks for verification, recheck actual state; do not claim
ownership of their manually started processes. Keep the port-conflict and cleanup
safeguards below.

## Allocate without disrupting other services

Reserve external HTTPS 443 and local 49374 for OpenCode even if they appear free.
Starting at 8443, choose a valid unused external HTTPS port supported by the
installed Serve version. Avoid every existing configured TCP/Web/Funnel port,
foreground session, other preview's reservation, and conflicting OS listener.
Do not assume a port absent from `ss` is free in Tailscale's userspace network.

Use a free, non-OpenCode frontend port on `127.0.0.1`. Reuse an existing listener
only after verifying project identity, configuration, and readiness. Never
kill an occupied port or silently share a different application's process.
Prefer one frontend per external port over path-prefix hosting that can break
assets, routers, API paths, and HMR.

Recheck current configuration immediately before adding a mapping. Do not use
force/confirmation flags to bypass a conflict. Never modify 443, OpenCode's
service/configuration/CORS, or unrelated Serve handlers.

## Ownership and lifetime

Before starting resources, create a private per-preview JSON record outside
the checkout under `${XDG_STATE_HOME:-$HOME/.local/state}/opencode/tailscale-preview/`.
Use a unique ID for the canonical project/worktree and app; directory mode 0700
and record mode 0600. Update it as resources start or stop.

Record the project/app, exact non-secret command and working directory, local
target, DNS name, external port/URL, Serve mode, baseline port configuration,
and which processes/mapping were created versus reused. Store owned job/unit
handles or PID plus process-start identity, not just a PID. Never store secrets,
source `.env`, or execute state content as shell code.

On repeated start, inspect the record and actual resources first. Reuse only
a matching healthy preview; a matching URL alone does not establish ownership.
Treat stale state, recycled PIDs, or changed mappings/listeners as a conflict.
Do not remove or adopt them automatically.

Prefer foreground Serve in an owned managed long-running job. Its mapping is
tied to that job rather than intentionally persisted across reboots. Use a
known job lifetime and report it; a two-minute tool timeout is not a durable
preview. If that facility is unavailable, offer an external terminal or ask
approval for persistent background serving.

`--bg` persists until explicitly disabled, including across Tailscale restarts
and machine reboots. Use it only when that lifetime was requested/approved.
Record it durably and always provide its exact removal command. Do not promise
automatic expiry or secretly install a timer, systemd unit, or lingering.

## Publish only the planned private frontend

After defining and validating `https_port` and `target` from the inspected plan
(`target` is the loopback frontend URL, not its API), use:

```bash
# Temporary: run through an owned long-running job, not a short blocking call.
tailscale serve --https="$https_port" "$target"

# Only for an explicitly approved persistent lifetime.
tailscale serve --bg --https="$https_port" "$target"
```

Use only one mode. Do not serve a filesystem path, add a public Funnel mapping,
create a new Tailscale Service, or expose an API/private dependency separately
as a workaround for missing application proxy support.

Read status after publication. Confirm the exact HTTPS frontend handler, no
Funnel permission for that hostname/port, and no changes to pre-existing
handlers. Inspect any partial effect even if the command failed.

Check the real HTTPS URL with normal certificate verification, an explicit
request timeout, and no environment HTTP proxy (for curl, `--noproxy '*'`).
Do not use `-k` or substitute localhost for the certificate hostname.
Tailnet reachability from this host is not proof of access from the user's
other device; report that distinction.

## Rollback, status, and stop

On failure after publication, remove this preview's still-matching owned
mapping/job before releasing its local port. Stop only processes started by
this preview. Report cleanup failures; do not silently leave a broken share.

For foreground mode, cancel only the verified owned Serve job, then confirm
its mapping disappeared. For a background mapping whose port/target/handlers
still exactly match the owned record, use the original flags:

```bash
tailscale serve --bg --https="$https_port" "$target" off
```

Never use `tailscale serve reset`, broad config replacement, `pkill`, or
`fuser -k`. If another actor changed the port's mapping or added handlers,
stop and ask instead of removing their work. A supplied target in an `off`
command is not a substitute for checking ownership first.

Remove the mapping before stopping an owned frontend so it cannot accidentally
publish a different application that reuses the local port. Leave reused
frontends, APIs, infrastructure, and OpenCode running. Mark the record stopped;
do not claim success until the owned mapping/job is absent.

## Visibility caveats

Serve is private to tailnet policy, not automatically limited to the requesting
device. A narrow grant does not override an existing allow-all rule.
Certificate provisioning publishes the hostname in certificate-transparency
logs, not the service's contents.

Different ports create different browser origins but do not isolate cookies on
the same hostname. Check cookie names/paths and OAuth assumptions before running
multiple cookie-authenticated apps on one device. Do not rewrite cookies or
change authentication policy without a separately approved project change.

Official reference: [Tailscale Serve](https://tailscale.com/kb/1242/tailscale-serve).
