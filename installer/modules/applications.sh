#!/usr/bin/env bash

install_applications() {
    install_pacman_manifest "$REPO/installer/packages/applications.txt"
    create_symlink "$REPO/config/kitty" "$CONFIG_DIR/kitty"
    link_firefox_preferences
}

link_firefox_preferences() {
    local profile config legacy_content
    for profile in "$CONFIG_DIR/mozilla/firefox"/* "$HOME/.mozilla/firefox"/*; do
        [[ -f "$profile/prefs.js" ]] || continue
        create_symlink "$REPO/config/firefox/user.js" "$profile/user.js"
        for config in userChrome.css userContent.css mountain-chrome.css; do
            create_symlink "$REPO/config/firefox/$config" "$profile/chrome/$config"
        done
        legacy_content="$profile/chrome/mountain-content.css"
        if [[ -L "$legacy_content" && "$(readlink -- "$legacy_content")" == "$REPO/config/firefox/mountain-content.css" ]]; then
            run_cmd rm -- "$legacy_content"
        fi
    done
}
