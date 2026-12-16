#!/usr/bin/env bash

docker_notify_prepare() {
    link_user_unit docker-notify.service
    create_symlink "$SOURCE/config/systemd/scripts/docker_notify.sh" "$CONFIG_DIR/systemd/scripts/docker_notify.sh"
}

docker_notify_activate() {
    # New Docker group membership takes effect at the next login.
    run_cmd systemctl --user enable docker-notify.service
}
