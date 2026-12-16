#!/usr/bin/env bash

OPENCODE_TARGET=http://127.0.0.1:49374

opencode_prepare() {
    # Find the CLI even before the user's shell config is reloaded.
    if [[ -x "$HOME/.local/bin/opencode" ]]; then
        export PATH="$HOME/.local/bin:$PATH"
    fi
    log "Configuring the shared OpenCode server."
    link_user_unit opencode.service
    create_symlink "$REPO/config/systemd/user/opencode-supervise.sh" "$CONFIG_DIR/dotfiles/opencode-supervise.sh"
    opencode_write_environment
    log "Activation offers a hidden password prompt; Enter keeps OpenCode's existing password."
    log "Activation enables lingering and restarts OpenCode only when necessary."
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

opencode_activate() (
    set +x
    if "$DRY_RUN"; then
        log "Prompt for an optional new password, or read OPENCODE_PASSWORD; never print its value."
        run_cmd sudo loginctl enable-linger "$(id -un)"
        log "Stop OpenCode only if its configuration needs to change."
        run_cmd systemctl --user stop opencode.service
        run_cmd opencode service stop
        run_cmd opencode service set hostname 127.0.0.1
        run_cmd opencode service set port 49374
        run_cmd opencode service set remote false
        run_cmd opencode service set disabled false
        log "Set a supplied password through OpenCode's service commands (value hidden)."
        run_cmd systemctl --user enable --now opencode.service
        log "Require HTTP 401 without credentials and HTTP 200 with any supplied password."
        run_cmd systemctl --user is-active --quiet opencode.service
        return
    fi

    local version code key value
    command -v opencode >/dev/null 2>&1 || die "OpenCode V2 CLI required. Check the npm installation."
    version=$(opencode --version)
    [[ "$version" == 'opencode v2.'* ]] || die "OpenCode V2 is required; found: $version"

    # Validate input before stopping anything. Preparation alone never changes auth.
    local password current_password
    password=$(opencode_read_password)
    run_cmd sudo loginctl enable-linger "$(id -un)"
    local restart=false i
    local -a changes=()
    # Use supported service commands; never edit service state, credentials or DBs.
    for key in hostname port remote disabled; do
        case "$key" in
            hostname) value=127.0.0.1 ;;
            port) value=49374 ;;
            remote|disabled) value=false ;;
        esac
        if [[ "$(opencode service get "$key")" != "$value" ]]; then
            changes+=("$key" "$value")
            restart=true
        fi
    done
    if [[ -n "$password" ]]; then
        current_password=$(opencode service get password 2>/dev/null) || die "Cannot read OpenCode's current password configuration."
        if [[ "$password" != "$current_password" ]]; then
            restart=true
        else
            log "OpenCode server password is unchanged."
        fi
    fi
    if "$restart"; then
        warn "Restarting the shared OpenCode server."
        run_cmd systemctl --user stop opencode.service
        run_cmd opencode service stop
        for ((i=0; i<${#changes[@]}; i+=2)); do
            run_cmd opencode service set "${changes[i]}" "${changes[i+1]}"
        done
        if [[ -n "$password" && "$password" != "${current_password:-}" ]]; then
            log "Setting OpenCode server password (value hidden). Existing browser pairings will be invalidated."
            # The supported setter accepts argv only. Do not log its command or output.
            opencode service set password "$password" >/dev/null 2>&1 || die "Failed to set the OpenCode server password."
        fi
        unset current_password
    fi
    run_cmd systemctl --user enable --now opencode.service
    code=$(curl -q --silent --show-error --output /dev/null --write-out '%{http_code}' \
        --max-time 5 --retry 20 --retry-delay 1 --retry-connrefused "$OPENCODE_TARGET/api/info")
    [[ "$code" == 401 ]] || die "Expected an authenticated OpenCode API (HTTP 401), got $code."
    if [[ -n "$password" ]]; then
        # Feed curl's credentials on stdin, never in its process arguments or a file.
        local escaped="${password//\\/\\\\}"
        escaped="${escaped//\"/\\\"}"
        code=$(printf 'user = "opencode:%s"\n' "$escaped" | \
            curl -q --config - --silent --show-error --output /dev/null --write-out '%{http_code}' \
                --max-time 5 "$OPENCODE_TARGET/api/info") || die "Cannot verify the configured OpenCode password."
        [[ "$code" == 200 ]] || die "The configured OpenCode password was rejected (HTTP $code)."
        unset escaped
    fi
    unset password
    run_cmd systemctl --user is-active --quiet opencode.service
)
