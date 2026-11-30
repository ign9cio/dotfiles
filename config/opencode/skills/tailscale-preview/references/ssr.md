# SSR readiness

Use for any request-time server-rendered app. Do not apply a CSR-only recipe to
Angular SSR, Next, or another server runtime.

## Trace two separate network paths

```text
Browser -> private HTTPS origin -> frontend -> same-origin API route -> backend
SSR renderer -> explicit trusted internal backend address
```

Inspect the actual route rendering mode, server entry/handler, platform-specific
providers, API clients, authentication, and hosting configuration. Some Angular
apps have server artifacts only for prerendering; others render every request.
Preserve the project's chosen rendering behavior.

- Browser API URLs can be relative. Server requests need a valid, deliberate
  resolution strategy; do not simply make a shared API base empty.
- Prefer existing server-only API configuration/platform-specific DI. Do not
  expose internal addresses or Node environment access through browser modules.
- Verify upstream paths separately. A browser namespace such as `/api/user`
  may correspond to `/user` internally, not `/api/user`.
- Do not derive backend targets from arbitrary `Host`/`X-Forwarded-*` headers.
  Do not send SSR API traffic through the public preview URL as a workaround:
  this risks SSRF, recursion, DNS/TLS dependencies, and credential forwarding errors.
- Angular's development proxy is not automatically included in a compiled
  Express SSR server. Inspect which server command is actually being shared;
  an API route must not fall into the SSR HTML handler.
- Keep hosted development and production destinations unchanged. A command
  named `start` may deliberately select a `local` configuration.

## Identity, HTTPS, and hydration

- Keep cookies, bearer tokens, tenant/school context, and response state scoped
  to the current request. Never introduce module-global authenticated clients
  or indiscriminately forward every incoming cookie/header.
- Match authentication interceptors to the trusted API origin/path boundary,
  for both server and browser forms. An empty `startsWith` prefix is unsafe.
- Inspect secure cookies, redirects, canonical URLs, and separate SSR allowed
  hosts. Exact dev-server allowance does not authorize SSR hosts automatically.
  Trust forwarded headers only through an already-established trusted edge;
  do not enable unrestricted `trust proxy`.
- Preserve hydration/event replay. Do not move legitimate SSR data fetching to
  the browser or turn routes into CSR/static output just to bypass addressing.
- Different server/browser URLs can affect transfer-cache keys. Angular's
  `HTTP_TRANSFER_CACHE_ORIGIN_MAP` maps origins, not arbitrary path-prefix
  rewrites. Do not assume it solves a `/user` versus `/api/user` mismatch.
- Never enable transfer caching of authenticated responses to hide duplicate
  requests. Keep credentials out of serialized state, shared caches, and logs.
- Build/prerender/route extraction may have no incoming request. Providers must
  handle that explicitly without using browser globals or guessing a live origin.

## Evidence before claiming SSR works

Verify a direct deep link's server-rendered response, subsequent browser
hydration/navigation, correct server upstream, and absence of hydration errors.
Where authentication is involved, use authorized isolated fixtures to test two
concurrent sessions for cross-request leakage. Do not contact live providers
or expose real user data just for preview validation.

If the project cannot meet these conditions through existing supported
configuration, stop and propose project preparation. For Angular, include the
reference PRs in [Angular readiness](angular.md), explaining that their CSR/
prerender proxy pattern must be adapted, not copied as an SSR implementation.

Official reference: [Angular server rendering](https://angular.dev/guide/ssr).
