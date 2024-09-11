export ZSH="$HOME/.oh-my-zsh"

ZSH_THEME="ebisu"
plugins=(git fzf-tab zsh-fzf-history-search)

source $ZSH/oh-my-zsh.sh

zstyle ':completion:*:git-checkout:*' sort false
zstyle ':completion:*:descriptions' format '[%d]'
zstyle ':completion:*' list-colors ${(s.:.)LS_COLORS}
zstyle ':completion:*' menu no
zstyle ':fzf-tab:complete:cd:*' fzf-preview 'eza -1 --color=always $realpath'
zstyle ':fzf-tab:complete:vim:*' fzf-preview 'batcat --color=always $realpath'
zstyle ':fzf-tab:*' switch-group '<' '>'

# aliases
alias ls='eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --group-directories-first'
alias la='eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --group-directories-first'
alias lt='eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --tree --level=3 --group-directories-first'
alias cat="batcat"
alias venv="source .venv/bin/activate"
alias ssh="kitten ssh"
alias icat="kitten icat"
alias dcud="docker compose up -d"
alias dcd="docker compose down"
alias trs="turbo run start"
alias zshrc="nvim ~/.zshrc"
alias dotfiles="cd ~/dotfiles && nvim ."
alias nvimconfig="cd ~/.config/nvim/ && nvim ."
alias kittyconfig="nvim ~/.config/kitty/kitty.conf"

# Function to list git repositories, pipe to fzf, and cd into selection
list_and_select_repo() {
  local repo=$(find ~/principia ~/sarcophagus ~/duoc -type d -name .git | xargs -n1 dirname | fzf --preview 'eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --group-directories-first {}')
  if [[ -n $repo ]]; then
    clear
    cd "$repo"
    la
    zle reset-prompt
  fi
}

# Create a widget from the function
zle -N list_and_select_repo

# Bind the widget to Ctrl+F
bindkey '^F' list_and_select_repo

export FZF_DEFAULT_COMMAND='rg --files --no-ignore-vcs --hidden'
export FZF_DEFAULT_OPTS="
	--color=fg:#908caa,bg:#191724,hl:#ebbcba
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

