---
name: workstation
description: Manage personal Arch and WSL profiles, developer tools, Zsh, Neovim, Zellij, Firefox, Kipp settings, managed links and optional services.
---

# Change the personal environment

1. Choose the [profile or service](../../../workstation/README.md#profiles-and-phases).
   Follow [selection](../../../workstation/install) into [setup](../../../workstation/lib/setup.sh).
   Full adds desktop extensions to headless; a service selector alone
   prepares only that service. Keep the shared dependency on Fuji one-way.
2. Follow the [configuration map](../../../workstation/docs/development.md#configuration-map)
   for the exact package list, source and destination. Use the [editor map](../../../workstation/config/nvim/README.md)
   for plugins, [bundled plugin notes](../../../workstation/docs/development.md#bundled-zellij-plugins)
   for Zellij and [desktop guide](../../../workstation/docs/desktop.md) for
   browser and host integration. Keep personal bindings out of Core.
3. Inspect existing links and local files before setup. Link only owned
   defaults alongside mutable app data. Preserve profiles, identities,
   credentials, local overrides and deliberately disabled units.
4. For [optional modules](../../../workstation/docs/development.md#add-an-optional-service)
   separate preparation from activation. Follow [Docker and SSH](../../../workstation/docs/services.md)
   or [remote service instructions](../../../workstation/docs/opencode.md)
   only for the selected service. Never activate as a side effect of testing.
5. Compare the two profile dry runs and the affected service-only dry run.
   Verify headless avoids display requirements, repeat setup in temporary
   homes and run `make check-workstation`. For shared helpers add
   `make check-fuji`. Report changed links and any necessary user action.
