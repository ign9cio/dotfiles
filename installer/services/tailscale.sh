#!/usr/bin/env bash

tailscale_activate() {
    if "$DRY_RUN"; then
        run_cmd sudo systemctl enable --now tailscaled.service
        log "If login/reconnection is needed, run sudo tailscale up in an interactive terminal."
        run_cmd sudo tailscale set --ssh=true
        return
    fi
    local state backend
    require_command tailscale
    require_command tailscaled
    run_cmd sudo systemctl enable --now tailscaled.service
    # A disconnected client can return useful JSON with a nonzero exit status.
    state=$(tailscale status --json) || true
    backend=$(jq -er '.BackendState | strings | select(length > 0)' <<< "$state") || die "Cannot read Tailscale status. Check systemctl status tailscaled.service and tailscale status."
    case "$backend" in
        Running) ;;
        NeedsLogin|Stopped)
            [[ -t 0 ]] || die "Connect from an interactive terminal first: sudo tailscale up. Then rerun the same installation profile."
            log "Complete Tailscale sign-in in your browser if prompted. Existing node settings will not be reset."
            run_cmd sudo tailscale up || die "Tailscale sign-in/reconnection failed."
            state=$(tailscale status --json) || true
            jq -e '.BackendState == "Running"' <<< "$state" >/dev/null || die "Tailscale is not connected after tailscale up. Check tailscale status and any pending device approval before retrying."
            ;;
        NeedsMachineAuth)
            die "Approve this device in the Tailscale admin console, then retry."
            ;;
        *) die "Tailscale is not ready ($backend). Check tailscale status and retry once connected." ;;
    esac
    run_cmd sudo tailscale set --ssh=true || die "Could not enable Tailscale SSH. Check your tailnet SSH policy before retrying."
}
