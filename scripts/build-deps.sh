#!/bin/sh
# Extract the pinned test dependencies from third_party/dist, offline.
# Usage: sh scripts/build-deps.sh   (from any directory)
# Result: build/vendor/probe/ (importable with PYTHONPATH=build/vendor/probe)
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
dist="$root/third_party/dist"
work="$root/build/vendor"

command -v sha256sum >/dev/null || { echo 'missing sha256sum' >&2; exit 1; }
command -v tar >/dev/null || { echo 'missing tar' >&2; exit 1; }

probe_version=50a404c
probe_archive=genesis-probe-$probe_version.tar.gz

cd "$dist"
sha256sum --quiet -c SHA256SUMS
mkdir -p "$work"
if [ ! -f "$work/probe/.from-$probe_archive" ]; then
	rm -rf "$work/probe" "$work/probe-$probe_version"
	tar -xzf "$probe_archive" -C "$work"
	mv "$work/probe-$probe_version" "$work/probe"
	touch "$work/probe/.from-$probe_archive"
fi
