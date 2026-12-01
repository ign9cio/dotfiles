---
name: tailscale-preview
description: Provide, inspect, and stop private Tailscale HTTPS previews of the current project's app using its existing development commands. Check API routing, Angular readiness, SSR, authentication, and safe cleanup; propose missing project preparation before editing.
---

# Tailscale previews

Provide a browser preview of the project being worked on, not a new deployment
system. Use the project's ordinary development command and private Tailscale
Serve. Discover the device and tailnet; never hardcode a machine or project path.

## Boundaries

- Publish only when the user asks for a remote/private preview. A request to
  inspect readiness or propose preparation is read-only.
- Keep OpenCode's HTTPS **443** and local **49374** endpoint untouched. Never
  restart/reconfigure OpenCode, reset Serve, enable Funnel, or change tailnet policy.
- Do not create `dev:preview` entrypoints, special preview build environments,
  ad-hoc API URL rewrites, framework patches, or a separate proxy service.
- Do not install dependencies, edit `.env` files, start infrastructure, migrate,
  seed/reset databases, enable paid providers, or weaken authentication as an
  incidental part of sharing a preview. Ask about missing prerequisites.
- Never publish a repository directory, database, broker, private RPC endpoint,
  or arbitrary occupied port. A dev server can expose source even when the app
  has a login screen; tailnet access policy remains important.

## 1. Inspect the active project

Read applicable `AGENTS.md`, project/app documentation, Git status, package
scripts, and framework configuration. In a monorepo, identify the requested app;
ask only if the choice is ambiguous. Do not assume the script is named `dev`
or start every workspace when only one frontend is needed.

Identify the actual command/configuration, browser API destinations, backend
dependencies, proxy routes, rendering mode, and running processes. Distinguish
local, hosted development, and production; do not accidentally contact a
production API while trying to preview local changes.

Read [Angular readiness](references/angular.md) for Angular projects.
Read [SSR readiness](references/ssr.md) for any request-time SSR application,
including Angular, Next, or another server-rendered framework. A server bundle
alone does not prove that a particular route performs SSR.

For other frameworks, inspect their equivalent dev-server proxy, hostname
allowlist, browser/server environment boundaries, and WebSocket configuration.
Use their installed version's supported options, not Angular flags.

## 2. Decide whether the app is ready

The browser must reach the intended API from the remote device. Prefer the
project's existing same-origin development proxy. A frontend-only app or an
intentionally remote HTTPS API can also be valid; do not mandate a proxy blindly.

If API routing, SSR addressing, or safe hostname allowance needs source/config
changes, **stop before launching or publishing**. Show the relevant files and
explain the failure. Propose a minimal change to the ordinary development setup,
keeping production behavior and existing entrypoints. For Angular, include both
reference PR links from [Angular readiness](references/angular.md).
Wait for approval before making project changes; a preview request alone is not
approval to prepare the application.

Separate optional feature limitations from blockers. The user can explicitly
choose a UI-only preview with an unavailable backend or unconfigured sign-in;
label it accordingly rather than claiming the app is fully working.

## 3. Plan the listener and lifetime

Read [Serving and cleanup](references/serving.md) before starting processes or
changing Serve. Require an already-connected Tailscale client. Inspect existing
Serve/Funnel configuration and OS listeners before allocating ports.

Perform its [operator permission preflight](references/serving.md#operator-permission-preflight)
before starting the app or publishing. If this account is not the operator, or
permission cannot be verified, do not run sudo or grant access. Recommend the
one-time operator setup and also provide concrete commands for the user to
start the ordinary app and manage this preview manually without granting it.

Discover the self DNS name, select a free external HTTPS port starting at
**8443**, and select/reuse a verified frontend loopback listener. Keep backend
ports consistent with the project's existing proxy override, if supported.
Check both ports; changing the UI port does not resolve a backend collision.

Explain the intended URL, app command, API target, visibility, and lifetime.
Prefer an owned, managed foreground Serve job for a temporary preview. Persistent
`--bg` serving requires an explicit request/approval and a durable cleanup record.
Respect a plan-only request; do not launch anything.

## 4. Start or reuse the ordinary app

Reuse a running frontend only after verifying its project/worktree, port,
configuration, API target, and exact-host acceptance. Otherwise start the
existing app command on `127.0.0.1`, with only supported process-local overrides.
Do not restart a user's existing process to change flags without permission.

Allow the exact discovered hostname, not a wildcard or all hosts. Preserve
`Origin`, credentials, streaming, and WebSocket upgrades. For Angular/Vite,
prefer a supported exact-host environment setting over patching Angular.
Verify SSR's separate host restrictions as well.

Keep credentials out of argv, displayed logs, and preview state. Use the
harness's managed long-running process facility with a known lifetime; do not
assume a bare `&` or a default tool timeout keeps a server alive. If no suitable
facility exists, ask the user to run the ordinary command in an external terminal.

Verify the local listener and an appropriate safe/read-only API route before
publishing. Do not exercise mutations, paid providers, or microphone capture
just to prove routing works.

## 5. Publish and verify

Record ownership, recheck the chosen port immediately before publication, and
create only the planned private HTTPS mapping. Follow the foreground/background
and rollback instructions in [Serving and cleanup](references/serving.md).
If prerequisites or permissions are missing, report them; do not sign in,
change operator permissions, force a conflicting mapping, or fall back to Funnel.
If Serve still denies access after preflight, stop and provide the same manual
instructions rather than retrying with sudo automatically.

Verify the actual HTTPS URL with normal certificate validation. Check a deep
link and a safe API route: API errors must not become HTTP 200 HTML fallbacks.
With browser tooling, inspect destinations for loopback/container names, mixed
content, unintended production requests, hydration errors, WSS live reload, and
streaming where applicable. A host-side curl is not proof of client-device access.

Check only features already authorized/configured. Report Firebase domains,
OAuth callbacks/cookies, generated links, and explicit API Origin gates that
still need setup. Same-origin proxying does not disable those application checks.
Never claim authentication, SSR, or streaming works without relevant evidence.

## 6. Report, inspect, or stop

Return the URL, project/app, local target, lifecycle/ownership record, exact stop
procedure, verification performed, and outstanding limitations. Say whether the
preview is temporary or persistent and whether dependencies were reused.

For a status request, inspect the record, process identity, actual Serve mapping,
and health without starting/restarting anything. For a stop request, remove only
this preview's verified mapping/job, then stop only processes it owns. Revalidate
ownership rather than trusting an old PID or port. Leave reused services alone.
