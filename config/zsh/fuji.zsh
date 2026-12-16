# The base shell initializes completion and the prompt after these extensions.
zsh_config_dir="${${(%):-%x}:A:h}"
for module in env nvm package_managers aliases completions fzf sessionizer atuin; do
	source "$zsh_config_dir/modules/$module.zsh"
done
unset zsh_config_dir module
