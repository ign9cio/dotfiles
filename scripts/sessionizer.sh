function sessionizer() {
    local workspaces=(${=WORKSPACES})
    local search_dirs=(
        "${workspaces[@]/#/$HOME/}"
    )

    local repo=$(
        find "${search_dirs[@]}" \
            -maxdepth 2 \
            -name ".git" \
            -type d \
            -exec dirname {} \; |
        fzf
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
