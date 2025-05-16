#!/bin/bash

cpu=$(lscpu | grep "Model name" | awk -F ':' '{print $2}' | xargs)
os=$(source /etc/os-release && echo "$PRETTY_NAME")
kernel=$(uname -r)
uptime=$(uptime -p | sed 's/up //')

read mem_total mem_used <<< $(free -k | awk '/Mem:/ {print $2, $3}')
mem_total_gb=$(awk "BEGIN {printf \"%.1f\", $mem_total / 1000000}")

tooltip="OS: $os\\nKernel: $kernel\\nCPU: $cpu\\nRAM: ${mem_total_gb} GB\\nUptime: $uptime"

echo "{\"tooltip\": \"$tooltip\"}"
