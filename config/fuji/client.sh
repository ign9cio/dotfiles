#!/usr/bin/env bash
# Serialize builds across concurrent shortcuts. Warm launches skip make.
fuji_build() (
	mkdir -p "$cache/build" || exit 1
	exec 9>"$cache/build.lock"
	flock 9 || exit 1
	exec make --no-print-directory -s -C "$art" OUT="$cache/build" "$@"
)

fuji_client() {
	local name=$1 bin="$cache/build/$1" source
	shift
	for source in "$art/Makefile" "$art/$name.c" "$art"/lib/*.[ch]; do
		[[ $name == bar || $source != "$art"/lib/bar* ]] || continue
		[[ $name == xdg-desktop-portal-fuji || $source != "$art"/lib/portal* ]] || continue
		if [[ ! -x $bin || $source -nt $bin ]]; then
			fuji_build "$name" || return 1
			break
		fi
	done
	exec "$bin" "$@"
}
