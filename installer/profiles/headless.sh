#!/usr/bin/env bash

# shellcheck disable=SC2034 # consumed by the installer profile selector
SHARED_MANIFESTS=(terminal development)
# shellcheck disable=SC2034
SHARED_SERVICES=(docker ssh-agent tailscale opencode tailscale-serve)

install_headless() {
    install_terminal
    install_development
}
