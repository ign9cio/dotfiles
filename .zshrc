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

# personal keybindings
bindkey -s '^f' 'nvim $(fzf --preview="batcat --color=always {}")\n'
bindkey -s '^[OP' 'cd ~/principia\n'
bindkey -s '^[OQ' 'cd ~/sarcophagus\n'
bindkey -s '^[OR' 'cd ~/duoc\n'
bindkey -s '^[OS' 'cd ~/.config/nvim\n'

bindkey -s '^[[15~' 'cd ~/principia/Nest\n'
bindkey -s '^[[17~' 'cd ~/sarcophagus/pan\n'
bindkey -s '^[[18~' 'cd ~/sarcophagus/script_scelo\n'
bindkey -s '^[[19~' 'cd ~/duoc/registro-app\n'
bindkey -s '^[[23~' 'nvim ~/.zshrc\n'
bindkey -s '^[[24~' 'nvim ~/.config/kitty/kitty.conf\n'

alias ls='eza --color=always --long --git --icons=always --no-time --no-user --no-permissions --group-directories-first'
alias la='eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --group-directories-first'
alias lt='eza --color=always --long --git --no-filesize --icons=always --no-time --no-user --no-permissions --all --tree --level=3 --group-directories-first'

export FZF_DEFAULT_COMMAND='rg --files --no-ignore-vcs --hidden'

export FZF_DEFAULT_OPTS="$FZF_DEFAULT_OPTS \
  --color=gutter:#1d2021 \
  --color=marker:#665C54 \
"

export PATH=$PATH:$(go env GOPATH)/bin

export BAT_CONFIG_PATH="$HOME/.config/bat/bat.conf"

export NVM_DIR="$HOME/.nvm"
[ -s "$NVM_DIR/nvm.sh" ] && \. "$NVM_DIR/nvm.sh"  # This loads nvm
[ -s "$NVM_DIR/bash_completion" ] && \. "$NVM_DIR/bash_completion"  # This loads nvm bash_completion

alias venv="source .venv/bin/activate"

alias swapgit="source ~/sarcophagus/swap-git/.venv/bin/activate; python3 ~/sarcophagus/swap-git/main.py; deactivate"

alias cat="batcat"

source <(ng completion script)
export BAT_THEME=gruvbox

alias s="kitten ssh"

alias d="docker compose"
