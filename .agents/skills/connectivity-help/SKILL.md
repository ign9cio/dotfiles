---
name: connectivity-help
description: Fix Wi-Fi, Ethernet, internet, DNS, captive portals, VPN interference and access to known Tailscale services. Diagnose what still works before changing connections.
---

# Find where connectivity stops

Ask whether other apps, devices, websites and the private network work.
For Tailscale SSH, follow `remote-assist` for browser approval and cleanup.
If connected remotely, identify the link carrying this conversation before
changing anything. Never cycle that link, NetworkManager, Tailscale or DNS
under the only remote session. Arrange local recovery first.

1. `Super+W` → Nearby, Saved or Interfaces. Check `nmcli device status`,
   `nmcli radio`, `rfkill list wifi` and `systemctl is-active NetworkManager`.
   Missing device → `device-help`. Blocked radio → check the switch. An
   unmanaged tunnel is not necessarily broken. Enter passwords in Settings,
   never in chat or shell history. Preserve saved profiles.
2. For a connected device check `ip -br address`, `ip route show default`
   and the selected gateway. Check IPv6 too when applicable. No lease, a
   missing route and failure to resolve a name are distinct. For DNS compare
   `getent ahosts` for a known working hostname and the affected one with
   NetworkManager's DNS settings. Use `resolvectl` only if resolved is in use.
3. Try the requested site in the affected app. Compare `nmcli networking
   connectivity check` with a short HTTPS request to the intended site.
   A captive portal, proxy, wrong clock, browser DNS or certificate failure
   can affect web access despite a working link. Avoid replacing system DNS
   or disabling certificate checks as a diagnostic shortcut.
4. For a private URL, confirm the intended tailnet and authorized device,
   MagicDNS resolution, backend on its own host and `tailscale-routes status`
   there. HTTP 401 may be a working authentication challenge. Use
   `tailscale-routes` for persistent route changes, `tailscale-preview` for
   temporary previews. Never make a private service public to test it.
5. Change only the failing layer. Record the old setting, repeat the original
   request and confirm the remote connection still works. Summarize results
   without listing private network names or addresses unnecessarily.
