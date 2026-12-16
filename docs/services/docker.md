# Docker and desktop notifications

Both [profiles](../installation/profiles.md) install Docker Engine, Compose
and lazydocker. To enable Docker on either profile:

```sh
./install --service docker --activate
```

This starts the system `docker.service`, enables it at boot and adds your
account to the `docker` group. Membership grants **root-equivalent access**.
Sign out and back in, then run `docker ps` to check access.

## Container notifications

Full setup also links the [notification service](../../config/systemd/user/docker-notify.service).
If Docker is already running and your account has access, enable it with:

```sh
./install --service docker-notify --activate
```

The notifier starts at the next graphical login. It reports container starts,
clean exits and failures through Fuji notifications. Check it with
`systemctl --user status docker-notify.service` or disable it with
`systemctl --user disable --now docker-notify.service`. Docker keeps running.
