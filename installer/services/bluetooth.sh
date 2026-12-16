#!/usr/bin/env bash

bluetooth_activate() {
    run_cmd sudo systemctl enable --now bluetooth.service
}
