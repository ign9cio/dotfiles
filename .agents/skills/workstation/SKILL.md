---
name: workstation
description: Manage personal Arch and WSL profiles, developer tools, Zsh, Neovim, Zellij, Firefox, Kipp settings, managed links and optional services.
---

# Change the personal environment

1. Choose the [profile or service](../../../docs/profiles.md#profiles-and-phases).
   Follow [selection](../../../install) into [setup](../../../installer/lib/setup.sh).
   Full adds desktop extensions to headless; a service selector alone
   prepares only that service. Keep headless independent of the desktop.
2. Follow the [configuration map](../../../docs/configuration.md#configuration-map)
   for the exact package list, source and destination. Use the [editor map](../../../config/nvim/README.md)
   for plugins, [bundled plugin notes](../../../docs/configuration.md#bundled-zellij-plugins)
   for Zellij and [desktop guide](../../../docs/apps.md) for
   browser and host integration. Keep host rules conditional.
3. Inspect existing links and local files before setup. Link only owned
   defaults alongside mutable app data. Preserve profiles, identities,
   credentials, local overrides and deliberately disabled units.
4. For [optional modules](../../../docs/configuration.md#add-an-optional-service)
   separate preparation from activation. Follow [Docker and SSH](../../../docs/services.md)
   or [remote service instructions](../../../docs/opencode.md)
   only for the selected service. Never activate as a side effect of testing.
5. Compare the two profile dry runs and the affected service-only dry run.
   Verify headless avoids display requirements, repeat setup in temporary
   homes and run `make check-installer`. Report any necessary user action.
