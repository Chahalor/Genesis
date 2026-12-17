#!/bin/sh
# Check a release tree from make_tree.py, in a scratch copy: build, install
# under a DESTDIR, link a program against the installed copy, uninstall.
#
# Usage: sh scripts/release/check_tree.sh <tree_dir>
set -eu

[ "$#" -eq 1 ] || { echo 'usage: check_tree.sh <tree_dir>' >&2; exit 2; }
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -a "$1" "$work/tree"

make -C "$work/tree" -j"$(nproc)" build
make -C "$work/tree" install PREFIX=/usr DESTDIR="$work/root"

cat > "$work/app.c" <<'APP'
#include <genesis/genesis.h>
#include <genesis/interface/log/live.h>

int	main(void)
{
	genesis_log_settings.format = "%{MSG}";
	genesis_log_settings.apply();
	glog(GENESIS_LOG_INFO, "genesis %s", "linked");
	genesis_log_close();
	return (0);
}
APP
cc -std=gnu11 -Wall -Wextra -Werror -I"$work/root/usr/include" "$work/app.c" \
	"$work/root/usr/lib/libgenesis.a" -lm -o "$work/app"
[ "$("$work/app" 2>&1)" = "genesis linked" ]
grep -q "^Version: $(sed -n 's/^VERSION[[:space:]]*:= //p' "$work/tree/Makefile")\$" \
	"$work/root/usr/lib/pkgconfig/genesis.pc"

make -C "$work/tree" uninstall PREFIX=/usr DESTDIR="$work/root"
[ -z "$(find "$work/root" -type f)" ]
make -s -C "$work/tree" help
echo "release tree OK"
