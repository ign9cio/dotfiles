#!/usr/bin/env bash

audio_activate() {
    run_cmd systemctl --user enable --now pipewire.socket pipewire-pulse.socket wireplumber.service
}
