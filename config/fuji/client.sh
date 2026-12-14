#!/usr/bin/env bash
# Compile each GTK client into the cache once per source change.
fuji_client() {
	local -a packages=(gtk+-3.0)
	[[ $1 != osd ]] || packages+=(gtk-layer-shell-0)
	local source_file="${XDG_CONFIG_HOME:-$HOME/.config}/fuji/$1.c"
	local bin="${XDG_CACHE_HOME:-$HOME/.cache}/fuji/$1"
	shift
	if [[ ! -x $bin || $source_file -nt $bin ]]; then
		(
			mkdir -p "${bin%/*}" || exit 1
			exec 9>"$bin.lock"
			flock 9 || exit 1
			[[ ! -x $bin || $source_file -nt $bin ]] || exit 0
			flags=$(pkg-config --cflags --libs "${packages[@]}") || exit 1
			cc -O2 "$source_file" -o "$bin.tmp" $flags -lm || exit 1
			mv -f "$bin.tmp" "$bin"
		) || return 1
	fi
	exec "$bin" "$@"
}
