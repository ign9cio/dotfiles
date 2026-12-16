#!/usr/bin/env bash

# shellcheck disable=SC2034 # consumed by the installer profile selector
GUI_MANIFESTS=(applications fuji)
# shellcheck disable=SC2034
GUI_SERVICES=(audio bluetooth docker-notify)

install_full() {
    install_headless
    install_applications
    prepare_desktop
    install_session
}
