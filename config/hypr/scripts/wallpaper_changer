#!/usr/bin/env bash
#
# Wallpaper picker for hyprpaper with an fzf + kitty icat preview.
# Intended to run in a scratchpad (scratch.sh wall).

set_wallpaper() {
    local wallpaper_directory="${DOTFILES_REPO:+$DOTFILES_REPO/theme/wallpapers}"
    if [[ -z "$wallpaper_directory" && -n "${BASH_SOURCE:-}" ]]; then
        local script_directory
        script_directory="$(cd "$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")" && pwd)"
        wallpaper_directory="$(cd "$script_directory/../../.." && pwd)/theme/wallpapers"
    fi
    if [[ -z "$wallpaper_directory" || ! -d "$wallpaper_directory" ]]; then
        echo "Unable to locate wallpapers directory" >&2
        return 1
    fi

    local COLOR_TITLE="\e[1;36m"       # bold cyan
    local COLOR_WALLPAPER="\e[1;32m"   # bold green
    local COLOR_ERROR="\e[1;31m"       # bold red
    local COLOR_RESET="\e[0m"          # reset

    # Get all files (with .png or .jpg extensions)
    local wallpapers
    wallpapers=$(find "$wallpaper_directory" -maxdepth 1 -type f \( -name '*.png' -o -name '*.jpg' \) \
                  -exec basename {} \; | sort)

    if [[ "$1" == "list" ]]; then
        echo -e "${COLOR_TITLE}Available wallpapers:${COLOR_RESET}"
        echo "$wallpapers" | while read -r wallpaper; do
            echo -e "  ${COLOR_WALLPAPER}${wallpaper}${COLOR_RESET}"
        done
        return
    fi

    local name="$1"
    if [[ -z "$name" ]]; then
        # FZF with Kitty icat horizontal preview (scaled down)
        name=$(echo "$wallpapers" | fzf \
            --preview "kitty +kitten icat --transfer-mode=memory --silent --clear --stdin no --place 60x20@0x0 '$wallpaper_directory/{}'" \
            --preview-window=down:60%:wrap)
        [[ -z "$name" ]] && echo -e "${COLOR_ERROR}No wallpaper selected.${COLOR_RESET}" && return 1
    fi

    local path="$wallpaper_directory/$name"
    if [[ ! -f "$path" ]]; then
        echo -e "${COLOR_ERROR}Wallpaper '$name' not found in $wallpaper_directory${COLOR_RESET}"
        return 1
    fi

    /usr/bin/hyprctl hyprpaper wallpaper eDP-1,"$path"
    echo -e "${COLOR_TITLE}Wallpaper set to:${COLOR_WALLPAPER} $name${COLOR_RESET}"
}

set_wallpaper "$@"
