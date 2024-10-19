# completions
zstyle ':completion:*:git-checkout:*' sort false
zstyle ':completion:*:descriptions' format '[%d]'
zstyle ':completion:*' list-colors ${(s.:.)LS_COLORS}
zstyle ':completion:*' menu no

# aliases
alias ls='eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --group-directories-first'
alias la='eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --all --group-directories-first'
alias lt='eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --tree --level=3 --group-directories-first'
alias bat="batcat"
alias venv="source .venv/bin/activate"
alias icat="kitten icat"
alias kill-sessions="zellij kill-all-sessions"
alias delete-sessions="zellij delete-all-sessions"

# fzf config
export FZF_DEFAULT_COMMAND='rg --files --no-ignore-vcs --hidden'
export FZF_DEFAULT_OPTS="
	--color=fg:#908caa,hl:#ebbcba
	--color=fg+:#e0def4,bg+:#26233a,hl+:#ebbcba
	--color=border:#403d52,header:#31748f,gutter:#1b1b1f
	--color=spinner:#f6c177,info:#9ccfd8
	--color=pointer:#c4a7e7,marker:#eb6f92,prompt:#908caa"

# path
export PATH=$PATH:/usr/local/go/bin
export BAT_CONFIG_PATH="$HOME/.config/bat/bat.conf"
export NVM_DIR="$HOME/.nvm"
[ -s "$NVM_DIR/nvm.sh" ] && \. "$NVM_DIR/nvm.sh"  # This loads nvm
[ -s "$NVM_DIR/bash_completion" ] && \. "$NVM_DIR/bash_completion"  # This loads nvm bash_completion

# list zellij sessions
zellij_sessions() {
    session=$(zellij list-sessions | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij attach "$session"
    else
        echo "No session selected."
    fi
}
bindkey -s '^s' 'zellij_sessions\n'

function attach_repo_session() {
    python3 $HOME/sarcophagus/dotfiles/custom/update_repos.py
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

eval "$(starship init zsh)"
