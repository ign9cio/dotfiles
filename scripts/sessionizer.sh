function sessionizer() {
    local workspaces=(${=WORKSPACES})
    local search_dirs=(
        "${workspaces[@]/#/$HOME/}"
    )

    local rows cols
    rows=$(tput lines)
    cols=$(tput cols)

    local pad_v
    pad_v=$(( rows / 12 ))
    (( pad_v < 2 )) && pad_v=2
    (( pad_v > 6 )) && pad_v=6

    local pad_h
    if (( cols >= 160 )); then
        pad_h=$(( cols / 6 )) 
    elif (( cols >= 120 )); then
        pad_h=$(( cols / 10 ))
    else
        pad_h=2
    fi

    local repo=$(
        find "${search_dirs[@]}" \
            -maxdepth 2 \
            -name ".git" \
            -type d \
            -exec dirname {} \; 2>/dev/null |
        fzf \
            --border=rounded \
            --layout=reverse \
            --border-label=" Sessionizer " \
            --header=" Select a repository... " \
            --header-first \
            --header-border=rounded \
            --prompt="> " \
            --info=hidden \
            --list-border=rounded \
            --no-separator \
            --padding="$pad_v,$pad_h,$pad_v,$pad_h"
    )

    if [[ -z "$repo" ]]; then
        echo "No repo selected."
        return 0
    fi

    cd "$repo" || return 1

    local session_name
    session_name="$(basename "$repo")"

    if ! zellij options --session-name "$session_name"; then
        clear
        zellij attach "$session_name"
    fi
}

bindkey -s '^a' 'sessionizer\n'





# UTILS

function active_sessions() {
    session=$(zellij list-sessions | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij attach "$session"
    else
        echo "No session selected."
    fi
}
bindkey -s '^s' 'active_sessions\n'

# sessions utils
select-session() {
    session=$(zellij list-sessions | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij attach "$session"
    else
        echo "No session selected."
    fi
}
# list only killable sessions (doesn't include the word "EXITED")
kill-session() {
    session=$(zellij list-sessions | grep -v "EXITED" | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij kill-session "$session"
    else
        echo "No session selected."
    fi
}
delete-session() {
    session=$(zellij list-sessions | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij delete-session "$session"
    else
        echo "No session selected."
    fi
}
attach-session() {
    session=$(zellij list-sessions | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij attach "$session"
    else
        echo "No session selected."
    fi
}
alias list-sessions="zellij list-sessions"
alias kill-sessions="zellij kill-all-sessions"
alias delete-sessions="zellij delete-all-sessions"
