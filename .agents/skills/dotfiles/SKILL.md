---
name: dotfiles
description: Change the Arch installer, full and headless profiles, application dotfiles, managed links, machine overrides and service setup.
---

# Change dotfiles and installation profiles

1. Choose the [profile or service](../../../docs/installation/profiles.md#profiles-and-phases).
   Follow [selection](../../../install) into the [profiles](../../../installer/profiles/)
   and their [setup modules](../../../installer/modules/).
   Full includes headless plus Fuji and desktop apps. A service selector
   alone prepares only that service. Keep headless independent of the desktop.
2. Follow the [configuration map](../../../docs/development/configuration.md#configuration-map)
   for the exact package list, source and destination. Use the [editor map](../../../config/nvim/README.md)
   for plugins, [bundled plugin notes](../../../docs/development/configuration.md#bundled-zellij-plugins)
   for Zellij and [desktop guide](../../../docs/desktop/apps.md) for
   browser and host integration. Keep host rules conditional.
3. Inspect existing links and local files before setup. Link only owned
   defaults alongside mutable app data. Preserve profiles, identities,
   credentials, local overrides and deliberately disabled units.
4. For [service modules](../../../docs/development/configuration.md#add-a-service)
   separate preparation from activation. Follow [Docker](../../../docs/services/docker.md),
   [SSH](../../../docs/services/ssh.md)
   or [remote service instructions](../../../docs/services/opencode.md)
   only for the selected service. Never activate as a side effect of testing.
5. Compare the two profile dry runs and the affected service-only dry run.
   Verify headless avoids display requirements, repeat setup in temporary
   homes and run `python3 -B -m unittest discover -s installer/tests`. Report any necessary user action.
