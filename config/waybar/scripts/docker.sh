#!/bin/sh

if ! docker info >/dev/null 2>&1; then
    jq -nc --arg text "off" --arg tip "Docker daemon is not running" \
        '{text: $text, tooltip: $tip, class: "off"}'
    exit 0
fi

tab=$(printf '\t')
running=$(docker ps --format "{{.Names}}${tab}{{.Status}}" 2>/dev/null)
count=$(printf '%s\n' "$running" | grep -c .)

# Get all exited containers as name|status
all_exited=$(docker ps -a --filter status=exited --format '{{.Names}}|{{.Status}}' 2>/dev/null)

stopped=$(printf '%s\n' "$all_exited" | awk -F'|' '$2 ~ /Exited \(0\)/ { print $1 }')
stopped_count=$(printf '%s\n' "$stopped" | grep -c .)

crashed=$(printf '%s\n' "$all_exited" | awk -F'|' '
    $2 ~ /Exited \([1-9]/ {
        s = $2
        sub(/Exited \(/, "", s)
        sub(/\).*/, "", s)
        printf "  %s  ·  exit %s\n", $1, s
    }
')
crashed_count=$(printf '%s\n' "$crashed" | grep -c .)

if [ "$count" -eq 0 ]; then
    tip="No containers running"
    text="idle"
    class="empty"
else
    list=$(printf '%s\n' "$running" | awk -F"$tab" '{ printf "  %s  ·  %s\n", $1, $2 }')
    tip="Running ($count)
${list}"
    text="$count"
    class="running"
fi

if [ "$crashed_count" -gt 0 ]; then
    tip="${tip}
Crashed ($crashed_count)
${crashed}"
fi

if [ "$stopped_count" -gt 0 ]; then
    stopped_list=$(printf '%s\n' "$stopped" | sed 's/^/  /')
    tip="${tip}
${stopped_list}"
fi

jq -nc --arg text "$text" --arg tip "$tip" --arg class "$class" \
    '{text: $text, tooltip: $tip, class: $class}'
