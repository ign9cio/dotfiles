#!/usr/bin/env bash

log() { printf '[INFO] %s\n' "$*"; }

warn() { printf '[WARN] %s\n' "$*" >&2; }

die() { printf '[ERROR] %s\n' "$*" >&2; exit 1; }

run_cmd() {
    if "$DRY_RUN"; then
        printf '[DRY-RUN] '
    else
        printf '[RUN] '
    fi
    printf '%q ' "$@"
    printf '\n'
    if ! "$DRY_RUN"; then
        "$@"
    fi
}

contains() {
    local wanted="$1" value
    shift
    for value in "$@"; do
        [[ "$value" != "$wanted" ]] || return 0
    done
    return 1
}

require_command() {
    command -v "$1" >/dev/null 2>&1 || die "Required command not found: $1"
}
