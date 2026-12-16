#!/usr/bin/env bash

activate_services() {
    local service status
    local -a pending=()
    local manager=true
    if ! run_cmd systemctl --user daemon-reload; then
        warn "User systemd unavailable. On WSL, enable systemd and restart the distribution."
        manager=false
    fi
    for service in "${SERVICES[@]}"; do
        contains "$service" "$@" || continue
        if ! "$manager" && [[ $service != docker ]]; then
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
        for service in "${pending[@]}"; do
            warn "Pending: ./install --service $service"
        done
        return 2
    fi
}
