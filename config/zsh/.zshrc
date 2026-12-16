# Shared terminal defaults. A fresh desktop needs only Zsh and Starship.
typeset -U path
path=("$HOME/.local/bin" $path)
export EDITOR="${EDITOR:-nano}"
HISTFILE="${XDG_STATE_HOME:-$HOME/.local/state}/zsh/history"
[[ -d ${HISTFILE:h} ]] || mkdir -p -- "${HISTFILE:h}"
HISTSIZE=10000
SAVEHIST=10000
setopt append_history hist_ignore_dups
bindkey -e

config_home=${XDG_CONFIG_HOME:-$HOME/.config}
[[ ! -f $config_home/zsh/fuji.zsh ]] || source "$config_home/zsh/fuji.zsh"
[[ ! -f $config_home/fuji-local/environment.zsh ]] || source "$config_home/fuji-local/environment.zsh"
unset config_home

autoload -Uz compinit
compinit
eval "$(starship init zsh)"
