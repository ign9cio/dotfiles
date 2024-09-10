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
alias dcud="docker compose up -d"
alias dcd="docker compose down"
alias trs="turbo run start"
alias zshrc="nvim ~/.zshrc"
alias dotfiles="cd ~/dotfiles && nvim ."
alias nvimconfig="cd ~/.config/nvim/ && nvim ."
alias kittyconfig="nvim ~/.config/kitty/kitty.conf"

export FZF_DEFAULT_COMMAND='rg --files --no-ignore-vcs --hidden'

export FZF_DEFAULT_OPTS="$FZF_DEFAULT_OPTS \
  --color=gutter:#1d2021 \
  --color=marker:#665C54 \
"

export PATH=$PATH:/usr/local/go/bin
export BAT_CONFIG_PATH="$HOME/.config/bat/bat.conf"
export NVM_DIR="$HOME/.nvm"
[ -s "$NVM_DIR/nvm.sh" ] && \. "$NVM_DIR/nvm.sh"  # This loads nvm
[ -s "$NVM_DIR/bash_completion" ] && \. "$NVM_DIR/bash_completion"  # This loads nvm bash_completion
source <(ng completion script)
export BAT_THEME=gruvbox

