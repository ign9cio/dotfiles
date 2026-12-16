#!/usr/bin/env bash

activate_services() {
    local profile=$1 service status
    shift
    local -a pending=()
    local manager=true
    if ! run_cmd systemctl --user daemon-reload; then
        warn "User systemd unavailable. On WSL, enable systemd and restart the distribution."
        manager=false
    fi
    for service in "$@"; do
        if ! "$manager" && [[ $service != docker && $service != bluetooth && $service != tailscale* ]]; then
            pending+=("$service")
            continue
        fi
        # A conditional around the function itself would suppress errexit inside it.
        set +e
        (set -e; "${service//-/_}_activate")
        status=$?
        set -e
        if (( status )); then pending+=("$service"); fi
    done
    if (( ${#pending[@]} )); then
        warn "Pending: ${pending[*]}"
        warn "Retry: ./install $profile"
        return 2
    fi
}
