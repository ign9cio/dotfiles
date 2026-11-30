# Angular readiness

Use this checklist against the current checkout and installed dependency version,
not just a README or a previously merged PR.

## Before serving

1. Trace the existing workspace command to its `angular.json` serve/build target
   and environment file replacements. `local` and `development` can select
   different APIs. A shell `API_URL=...` does not change a compiled environment
   import unless the project explicitly implements that interface.
2. Trace API clients and authentication interceptors. Browser loopback addresses
   refer to the viewing device; Docker-only names are not browser destinations.
   An absolute HTTP API also conflicts with an HTTPS page.
3. For a local split UI/API, verify relative browser API URLs and a proxy enabled
   by the **ordinary** dev command. Audit actual prefixes, queries, rewrites,
   and frontend-route collisions; do not assume every API uses `/api`.
4. Inspect the upstream override, commonly `API_PROXY_TARGET`, and ensure it is
   read by the dev server, not embedded into the browser. Check Turbo's actual
   task/environment pass-through. Do not export an API's `PORT` into a combined
   frontend/backend command indiscriminately.
5. Ensure headers, cancellation, uploads/downloads, and streams survive the
   proxy. Do not spoof a localhost Origin to bypass the backend's admission rules.
6. Check [SSR readiness](ssr.md) if the route renders per request. A dev proxy is
   not a substitute for an SSR backend address.

**Credential trap:** replacing an API base with `""` while leaving
`request.url.startsWith(apiBase)` makes every request match. Verify origin/path
boundaries before declaring the project ready; credentials must not reach
third-party URLs, lookalike hosts, or unrelated paths.

## Exact-host allowance without framework patches

Inspect the installed builder/Vite version and project documentation. Where
supported, add one hostname to Vite's allowlist for the existing command:

```bash
__VITE_ADDITIONAL_SERVER_ALLOWED_HOSTS="$dns" \
  pnpm --filter "$workspace" start --host 127.0.0.1 --port "$local_port"
```

This is a template, not a universal command: resolve `dns`, `workspace`, the
actual script (`start`, `dev`, etc.), and port first. Use a hostname without a
scheme, path, or port. Existing local defaults should remain available.
Verify that the environment variable reaches Vite.

Some Angular CLI versions expose `--allowed-hosts` incorrectly as a boolean
even though the configuration supports a list. Do not use a bare boolean flag,
`allowedHosts: true`, `--disable-host-check`, or a wildcard as a workaround.
Use an existing supported exact-host option. If none is available, propose a
small normal configuration change and wait for approval. Never patch Angular,
add `patchedDependencies`, or upgrade frameworks just to share a preview.

Dev-server hostname allowance and Angular SSR's `security.allowedHosts` are
different checks. One passing does not prove the other accepts the hostname.

## Preparation references

When an Angular app is not ready, link **both** examples in the proposal:

- [Baas PR #129 — default development API proxy](https://github.com/PrincipiaLab/Backoffice-as-a-Service/pull/129):
  normal development commands, relative browser `/api` requests, and a
  server-side upstream override. That PR also contains a version-specific Angular
  patch; **do not copy that patch**. Use supported exact-host configuration.
- [LazyFinance PR #60 — default same-origin development proxy](https://github.com/ig-peralta/LazyFinance/pull/60):
  `/trpc`, `/assistant`, and selected MCP/OAuth routes, preserving streaming,
  original Origin, and cookie-bound interactions without a new entrypoint.

They demonstrate a pattern, not identical API topology or an SSR recipe.
Read the relevant PR/files if accessible; if private repository access is
unavailable, keep the links and explain that limitation. Do not invent PR details,
assume a checkout contains the changes, or automatically pull/cherry-pick them.

The proposal should identify:

- Current configuration/files and which browser or server request would fail.
- Relative browser API base and exact proxy routes/rewrites to add to normal dev.
- Required SSR provider/addressing and interceptor changes, if applicable.
- Supported exact-host allowance; no new `dev:preview` script or preview environment.
- Tests for routing, authentication boundaries, errors, hydration, and streams.
- Production/hosted-development behavior to preserve and external setup still needed.

Wait for explicit preparation approval. Do not silently patch the project and
continue publishing.

## Application-level caveats

- Firebase may require authorizing the actual browser hostname. Do not change
  `authDomain` to the preview hostname or edit provider console settings blindly.
- Generated invitation/action links may use a configured public URL such as
  `WEB_PUBLIC_URL`; an existing backend may need an approved restart to change it.
- A backend may check Origin independently of browser CORS. LazyFinance voice
  does this through `CORS_ORIGINS`; preserve existing entries when proposing an
  additional exact origin, including the preview port.
- OAuth issuer, UI origin, callback URLs, HTTPS detection, and cookie paths must
  match the intended topology. Do not enable broad proxy trust to make cookies work.
- Keep optional live voice, banking automation, and paid providers disabled unless
  separately authorized. Route verification does not require using them.

Official references:
[Angular dev proxy](https://angular.dev/tools/cli/serve),
[Vite host allowance](https://vite.dev/config/server-options#server-allowedhosts).
