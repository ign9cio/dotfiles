#!/usr/bin/env bash

OPENCODE_TARGET=http://127.0.0.1:49374

opencode_tailscale_prepare() {
    # Find the core-installed CLI even before the user's shell config is reloaded.
    if [[ -x "$HOME/.local/bin/opencode" ]]; then
        export PATH="$HOME/.local/bin:$PATH"
    fi
    if ! "$DRY_RUN" && ! command -v opencode >/dev/null 2>&1; then
        die "OpenCode is part of --core. Install it first, or combine --core --service opencode-tailscale."
    fi
    log "Configuring remote serving for the existing core OpenCode CLI."
    install_pacman tailscale curl jq
    link_user_unit opencode.service
    opencode_write_environment
    log "Before activation, start tailscaled and authenticate with sudo tailscale up."
    log "Activation offers a hidden password prompt; Enter keeps OpenCode's existing password."
    log "Activation enables lingering and restarts the shared OpenCode server."
}

opencode_write_environment() {
    local file="$CONFIG_DIR/dotfiles/opencode.env"
    if "$DRY_RUN"; then
        log "Write a private PATH environment file at $file (supports NVM-installed tools)."
        return
    fi
    # Only regenerate our own file. Preserve any unrelated local configuration.
    if [[ -e "$file" || -L "$file" ]]; then
        if [[ -L "$file" ]] || ! grep -Fxq '# Managed by dotfiles: OpenCode service PATH' "$file"; then
            die "Refusing to overwrite unmanaged environment file: $file"
        fi
    fi
    [[ "$PATH" != *$'\n'* && "$PATH" != *$'\r'* ]] || die "PATH must not contain newlines"
    local escaped="${PATH//\\/\\\\}"
    escaped="${escaped//\"/\\\"}"
    (umask 077
        mkdir -p -- "$(dirname -- "$file")"
        printf '# Managed by dotfiles: OpenCode service PATH\nPATH="%s"\n' "$escaped" > "$file"
        chmod 600 "$file"
    )
}

opencode_check_serve_config() {
    local dns="$1" config="$2"
    # Own only HTTPS :443 at /. Do not reset or overwrite someone else's proxy,
    # a foreground Serve session, or a public Funnel endpoint.
    jq -e --arg host "$dns:443" --arg target "$OPENCODE_TARGET" '
        def uses443:
            ((.TCP // {}) | has("443")) or
            ([((.Web // {}) | keys[]) | select(endswith(":443"))] | length > 0);
        (all((.Foreground // {})[]; uses443 | not)) and
        (all((.AllowFunnel // {}) | to_entries[];
            ((.key | endswith(":443")) | not) or (.value != true))) and
        ((uses443 | not) or
            (.TCP["443"] == {"HTTPS": true} and
             [(.Web // {}) | to_entries[] | select(.key | endswith(":443"))] ==
             [{"key": $host, "value": {"Handlers": {"/": {"Proxy": $target}}}}]))
    ' <<< "$config" >/dev/null || die "Tailscale :443 is already configured for another service or Funnel. Inspect sudo tailscale serve status; nothing was overwritten."
}

opencode_read_password() (
    # Keep secrets out of shell tracing, even when setup is run with bash -x.
    set +x
    local password="" confirmation=""
    if [[ -v OPENCODE_PASSWORD ]]; then
        password="$OPENCODE_PASSWORD"
        [[ -n "$password" ]] || die "OPENCODE_PASSWORD must not be empty."
    elif [[ -t 0 ]]; then
        IFS= read -r -s -p "New OpenCode password (8+ characters; Enter keeps existing): " password || die "Password input cancelled."
        printf '\n' >&2
        if [[ -n "$password" ]]; then
            IFS= read -r -s -p "Confirm OpenCode password: " confirmation || die "Password input cancelled."
            printf '\n' >&2
            [[ "$password" == "$confirmation" ]] || die "Passwords do not match."
        fi
    else
        log "No terminal or OPENCODE_PASSWORD supplied; keeping OpenCode's existing/generated password." >&2
    fi
    if [[ -n "$password" ]]; then
        (( ${#password} >= 8 )) || die "Use an OpenCode password with at least 8 characters."
        [[ "$password" != *$'\n'* && "$password" != *$'\r'* ]] || die "OpenCode passwords must not contain newlines."
    fi
    # stdout is captured only by the activation function, never sent to run_cmd.
    printf '%s' "$password"
)

opencode_tailscale_activate() (
    set +x
    if "$DRY_RUN"; then
        run_cmd sudo systemctl enable --now tailscaled.service
        log "Require Tailscale login and a free (or matching) private HTTPS :443 proxy."
        log "Prompt for an optional new password, or read OPENCODE_PASSWORD; never print its value."
        run_cmd sudo loginctl enable-linger "$(id -un)"
        run_cmd systemctl --user stop opencode.service
        run_cmd opencode service stop
        run_cmd opencode service set hostname 127.0.0.1
        run_cmd opencode service set port 49374
        run_cmd opencode service set remote false
        run_cmd opencode service set disabled false
        log "Set a supplied password through OpenCode's service commands (value hidden)."
        run_cmd systemctl --user enable --now opencode.service
        log "Require HTTP 401 without credentials and HTTP 200 with any supplied password before publishing."
        run_cmd systemctl --user is-active --quiet opencode.service
        run_cmd sudo tailscale serve --bg --https=443 "$OPENCODE_TARGET"
        return
    fi

    local version state dns serve_config code key value
    version=$(opencode --version)
    [[ "$version" == 'opencode v2.'* ]] || die "OpenCode V2 is required; found: $version"
    run_cmd sudo systemctl enable --now tailscaled.service
    state=$(tailscale status --json) || die "Cannot read Tailscale status. Run sudo tailscale up, then retry."
    jq -e '.BackendState == "Running"' <<< "$state" >/dev/null || die "Authenticate first: sudo tailscale up. Then rerun with --service opencode-tailscale --activate."
    dns=$(jq -er '.Self.DNSName | strings | select(length > 0) | rtrimstr(".")' <<< "$state") || die "No Tailscale DNS name; enable MagicDNS in the tailnet DNS settings."
    serve_config=$(sudo tailscale serve status --json)
    opencode_check_serve_config "$dns" "$serve_config"

    # Validate input before stopping anything. Preparation alone never changes auth.
    local password current_password
    password=$(opencode_read_password)
    run_cmd sudo loginctl enable-linger "$(id -un)"
    warn "Restarting the shared OpenCode server. Run this activation outside an active agent session."
    run_cmd systemctl --user stop opencode.service
    run_cmd opencode service stop
    # Use supported service commands; never edit service state, credentials or DBs.
    for key in hostname port remote disabled; do
        case "$key" in
            hostname) value=127.0.0.1 ;;
            port) value=49374 ;;
            remote|disabled) value=false ;;
        esac
        if [[ "$(opencode service get "$key")" != "$value" ]]; then
            run_cmd opencode service set "$key" "$value"
        fi
    done
    if [[ -n "$password" ]]; then
        current_password=$(opencode service get password 2>/dev/null) || die "Cannot read OpenCode's current password configuration."
        if [[ "$password" != "$current_password" ]]; then
            log "Setting OpenCode server password (value hidden). Existing browser pairings will be invalidated."
            # The supported setter accepts argv only. Do not log its command or output.
            opencode service set password "$password" >/dev/null 2>&1 || die "Failed to set the OpenCode server password."
        else
            log "OpenCode server password is unchanged."
        fi
        unset current_password
    fi
    run_cmd systemctl --user enable --now opencode.service
    code=$(curl -q --silent --show-error --output /dev/null --write-out '%{http_code}' \
        --max-time 5 --retry 20 --retry-delay 1 --retry-connrefused "$OPENCODE_TARGET/api/info")
    [[ "$code" == 401 ]] || die "Expected an authenticated OpenCode API (HTTP 401), got $code. Tailscale proxy was not changed."
    if [[ -n "$password" ]]; then
        # Feed curl's credentials on stdin, never in its process arguments or a file.
        local escaped="${password//\\/\\\\}"
        escaped="${escaped//\"/\\\"}"
        code=$(printf 'user = "opencode:%s"\n' "$escaped" | \
            curl -q --config - --silent --show-error --output /dev/null --write-out '%{http_code}' \
                --max-time 5 "$OPENCODE_TARGET/api/info") || die "Cannot verify the configured OpenCode password."
        [[ "$code" == 200 ]] || die "The configured OpenCode password was rejected (HTTP $code). Tailscale proxy was not changed."
        unset escaped
    fi
    unset password
    run_cmd systemctl --user is-active --quiet opencode.service
    # --bg persists across tailscaled restarts; Serve is private, unlike Funnel.
    run_cmd sudo tailscale serve --bg --https=443 "$OPENCODE_TARGET"
    log "Private URL: https://$dns"
    log "Pair a browser/app from the host: opencode pair --url https://$dns"
)
