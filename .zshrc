export ZSH="$HOME/.oh-my-zsh"

ZSH_THEME="ebisu"
plugins=(git zsh-fzf-history-search)

source $ZSH/oh-my-zsh.sh

zstyle ':completion:*:git-checkout:*' sort false
zstyle ':completion:*:descriptions' format '[%d]'
zstyle ':completion:*' list-colors ${(s.:.)LS_COLORS}
zstyle ':completion:*' menu no

# Aliases
alias ls='eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --group-directories-first'
alias la='eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --all --group-directories-first'
alias lt='eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --tree --level=3 --group-directories-first'
alias cat="batcat"
alias venv="source .venv/bin/activate"
alias ssh="kitten ssh"
alias icat="kitten icat"

export FZF_DEFAULT_COMMAND='rg --files --no-ignore-vcs --hidden'
export FZF_DEFAULT_OPTS="
	--color=fg:#908caa,hl:#ebbcba
	--color=fg+:#e0def4,bg+:#26233a,hl+:#ebbcba
	--color=border:#403d52,header:#31748f,gutter:#191724
	--color=spinner:#f6c177,info:#9ccfd8
	--color=pointer:#c4a7e7,marker:#eb6f92,prompt:#908caa"

export PATH=$PATH:/usr/local/go/bin
export BAT_CONFIG_PATH="$HOME/.config/bat/bat.conf"
export NVM_DIR="$HOME/.nvm"
[ -s "$NVM_DIR/nvm.sh" ] && \. "$NVM_DIR/nvm.sh"  # This loads nvm
[ -s "$NVM_DIR/bash_completion" ] && \. "$NVM_DIR/bash_completion"  # This loads nvm bash_completion
source <(ng completion script)

switch_zellij_session() {
    session=$(zellij list-sessions | sed 's/\x1b\[[0-9;]*m//g' | awk '{print $1}' | fzf)
    if [ -n "$session" ]; then
        zellij attach "$session"
    else
        echo "No session selected."
    fi
}
bindkey -s '^a' 'switch_zellij_session\n'

function fzf_git_cd() {
    local search_dirs=("$HOME/duoc" "$HOME/principia" "$HOME/sarcophagus")
    local repo=$(find "${search_dirs[@]}" -name ".git" -type d -exec dirname {} \; | fzf --height 40% --reverse --preview "eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --all --group-directories-first {}")
    if [[ -n "$repo" ]]; then
        cd "$repo"
        local session_name=$(basename "$repo")
        if ! zellij options --session-name "$session_name" &> /dev/null; then
            zellij attach "$session_name"
        fi
    else
        echo "No repo selected."
    fi
}
bindkey -s '^f' 'fzf_git_cd\n'

