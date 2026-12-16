# Workstation services

Both profiles install these dependencies and prepare the units. Use `--activate`
to enable them. See [profiles](../installation/profiles.md) for targeted activation and
[OpenCode](opencode.md) for Tailscale sign-in and server setup.

## Docker

Activation enables the **system** Docker service and adds the actual invoking user
(`id -un`, not a hardcoded name or `$USER`) to the Docker group. That group gives
root-equivalent privileges. Log out and back in to use the new membership.
No Docker group changes are made during preparation alone.

Docker is available on both profiles. Only the full profile adds the [notification unit](../../config/systemd/user/docker-notify.service). See also [SSH agent](../services/ssh.md).
