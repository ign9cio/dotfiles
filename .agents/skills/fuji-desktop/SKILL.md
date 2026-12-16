---
name: fuji-desktop
description: Explain Fuji desktop architecture, trace startup or a user action, and locate the right subsystem and files for a change.
---

# Trace a desktop feature

1. Start with the closest [task row](../../../AGENTS.md). For a conceptual
   question use the checkout. For a running-machine question, identify the
   host and user, then resolve `~/.local/share/fuji` and `~/.local/bin/fuji`.
   Compare against the [path contract](../../../docs/development/architecture.md#path-contract).
   A checkout on disk does not prove it supplies the live desktop.
2. Identify the owner: Core for shared defaults and native UI, Workstation
   for personal integration, `fuji-local` for untracked machine preferences.
   Distinguish system services (NetworkManager, BlueZ), user services
   (PipeWire, WirePlumber), compositor behavior and Fuji's presentation.
3. Trace one concrete path. For login follow [session startup](../../../docs/development/architecture.md#from-login-to-a-settings-page).
   For an action follow the binding or widget to [CLI routing](../../../fuji/src/main.c),
   then the [client or panel](../../../fuji/README.md#client-index).
   For a stored value follow its writer, [state location](../../../docs/development/architecture.md#state-and-events),
   notification and consumer. Stop when the owning code is identified.
4. Answer with the short execution chain, exact edit points, what survives
   restart and how to check the result. Distinguish observed behavior from
   intended behavior. For failures use [fuji-doctor](../fuji-doctor/SKILL.md);
   for applying an edit use [fuji-session](../fuji-session/SKILL.md).
