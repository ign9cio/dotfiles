#!/usr/bin/env bash
set -eu

host=$1 port=$2
while true; do
    if ! (true > "/dev/tcp/$host/$port") 2>/dev/null; then
        if ! opencode service start; then
            echo "OpenCode service start failed; retrying if the port stays free." >&2
        fi
    fi
    sleep 5
done
