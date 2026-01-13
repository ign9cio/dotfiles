setwall() {
    local wpdir="$DOTFILES_REPO/theme/wallpapers"

    local COLOR_TITLE="\e[1;36m"   # bold cyan
    local COLOR_WALL="\e[1;32m"    # bold green
    local COLOR_ERROR="\e[1;31m"   # bold red
    local COLOR_RESET="\e[0m"      # reset

    # Get all files (any extension)
    local wallpapers
    wallpapers=$(find "$wpdir" -maxdepth 1 -type f \( -name '*.png' -o -name '*.jpg' \) \
                  -exec basename {} \; | sort)

    if [[ "$1" == "list" ]]; then
        echo -e "${COLOR_TITLE}Available wallpapers:${COLOR_RESET}"
        echo "$wallpapers" | while read -r wp; do
            echo -e "  ${COLOR_WALL}${wp}${COLOR_RESET}"
        done
        return
    fi

    local name="$1"
    if [[ -z "$name" ]]; then
        # FZF with Kitty icat horizontal preview (scaled down)
        name=$(echo "$wallpapers" | fzf \
            --preview "kitty +kitten icat --transfer-mode=memory --silent --clear --stdin no --place 60x20@0x0 '$wpdir/{}'" \
            --preview-window=down:60%:wrap)
        [[ -z "$name" ]] && echo -e "${COLOR_ERROR}No wallpaper selected.${COLOR_RESET}" && return 1
    fi

    local path="$wpdir/$name"
    if [[ ! -f "$path" ]]; then
        echo -e "${COLOR_ERROR}Wallpaper '$name' not found in $wpdir${COLOR_RESET}"
        return 1
    fi

    /usr/bin/hyprctl hyprpaper wallpaper eDP-1,"$path"
    echo -e "${COLOR_TITLE}Wallpaper set to:${COLOR_WALL} $name${COLOR_RESET}"
}

alias wall='setwall'

