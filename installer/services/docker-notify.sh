#!/usr/bin/env bash

docker_notify_prepare() {
    local legacy="$CONFIG_DIR/systemd/scripts/docker_notify.sh"
    link_user_unit docker-notify.service
    create_symlink "$REPO/config/systemd/user/docker-notify.sh" "$CONFIG_DIR/systemd/user/docker-notify.sh"
    if [[ $(readlink -- "$legacy" || true) == "$REPO/config/systemd/scripts/docker_notify.sh" ]]; then
        run_cmd rm -- "$legacy"
    fi
}

docker_notify_activate() {
    # New Docker group membership takes effect at the next login.
    run_cmd systemctl --user enable docker-notify.service
}
