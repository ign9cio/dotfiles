# First setup on an existing Arch system

Read the checkout README, `./install --help`, `installer/profiles/` and
`docs/development/configuration.md`. Confirm the intended user and profile.
Arch handles partitions, boot, graphics drivers and greeter. Check network,
Git, sudo and OpenSSH for the local SSH agent. Full setup expects working
Hyprland and uses the audio and Bluetooth services set up during Arch
installation. Headless is for terminal-only hosts and Arch WSL with systemd.

Preview `./install --dry-run` or `./install --headless --dry-run`. Explain
package updates, managed links, existing Hyprland files, services, Tailscale
sign-in and the optional server password. Have the user handle private input
in their terminal. Run the selected profile as the regular user. Exit 2
means incomplete activation, not a failed installation of everything:
read the pending list, resolve the cause and retry the same profile.

Verify the links, shell, `systemctl --user --failed`, requested services
and private routes separately. For full installs verify the Fuji login,
audio, display, launcher and network before considering optional cleanup.
Point out `Super+,` and `Super+S`. For Git identity use `github-setup`.
