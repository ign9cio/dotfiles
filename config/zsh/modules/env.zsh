# Environment
ssh_agent_socket="${XDG_RUNTIME_DIR:-/run/user/$(id -u)}/ssh-agent.socket"
if [[ -S "$ssh_agent_socket" ]]; then
    export SSH_AUTH_SOCK="$ssh_agent_socket"
fi
unset ssh_agent_socket

# editor
export EDITOR='nvim'

# go
export PATH=$PATH:/usr/local/go/bin
