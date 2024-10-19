export WORKSPACES="principia sarcophagus duoc"

function attach_repo_session() {
    python3 $HOME/.sessionizer/update_repos.py
    local file="$HOME/.repos"
    if [ ! -f "$file" ]; then
        echo "file not found"
        exit 1
    fi
    local repo=$(cat "$file" | fzf --preview "eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --all --group-directories-first {}")
    if [[ -n "$repo" ]]; then
        cd "$repo"
        local session_name=$(basename "$repo")
        if ! zellij options --session-name "$session_name"; then
            clear
            zellij attach "$session_name"
        fi
    else
        echo "no repo selected"
    fi
}
bindkey -s '^a' 'attach_repo_session\n'

