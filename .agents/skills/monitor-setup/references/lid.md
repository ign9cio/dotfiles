# Closing and opening a laptop

Ask in everyday terms: “With an external screen connected, should closing
the lid keep that screen working? Without it, should the laptop sleep?
Should plugging in power change that?” Confirm reopen behavior and whether
the user needs remote access. Treat a machine in a bag differently from a
docked workstation. Keep locking and sleep as distinct choices.

1. Check `systemd-analyze cat-config systemd/logind.conf`, `systemd-inhibit --list`,
   `journalctl -b -u systemd-logind`, `hyprctl devices`, switch bindings,
   active outputs and, when present, `/proc/acpi/button/lid/*/state`.
   Inspect relevant user units and their journals, including
   `lid-close-ignore.service` **if present**. A failed or merely installed
   inhibitor isn't active. Check for Hypridle actions and local scripts too.
2. Identify the owner. A low-level `handle-lid-switch` inhibitor takes
   handling away from logind. Check its actual owner and purpose first.
   [Fuji Bar's Stay Awake](../../../../docs/desktop/overview.md#system-controls)
   can hold one even on battery; the cup tooltip shows whether it has it.
   Otherwise consult the installed `logind.conf` manual: docked/multiple
   displays take precedence, followed by an explicitly configured external
   power action, then the general lid action. Commented defaults are not
   overrides. Allow for the dock detection holdoff after boot/resume.
3. If logind already keeps the machine awake when docked but windows disappear,
   fix output/workspace behavior instead. An output rule alone cannot prevent
   suspend. For dynamic layouts use verified switch and monitor events on
   this Hyprland version. Cover login with lid closed, hotplug, unplug and
   reopening; restore the panel before losing the final external screen.
4. If system policy must change, explain the effect on all users first.
   Prefer a narrow, separately named `/etc/systemd/logind.conf.d/*.conf`
   drop-in under `[Login]`, e.g. `HandleLidSwitchDocked=ignore` and
   `HandleLidSwitch=suspend` **only** for that requested policy. Avoid
   permanent blanket inhibitors. Preserve existing drop-ins and document
   exactly how to revert. Use a supported reload if available, otherwise
   defer to a planned reboot. Never restart logind under a live desktop.
5. Have someone on site test close, reopen and unplug with work saved.
   Check actual suspend events and screen state afterward. Do not trigger
   sleep or strand a remote user as a test.
