#!/usr/bin/env bash

tailscale_serve_prepare() {
    create_symlink "$REPO/bin/tailscale-routes" "$HOME/.local/bin/tailscale-routes"
    create_symlink "$REPO/config/tailscale/routes.conf" "$CONFIG_DIR/tailscale/routes.conf"
    create_symlink "$REPO/config/tailscale/hosts" "$CONFIG_DIR/tailscale/hosts"
}

tailscale_serve_activate() {
    run_cmd "$HOME/.local/bin/tailscale-routes" apply
}
