#!/bin/sh
# Build the host component and install into the selected PDP-10 prefix.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
: "${PDP10_PREFIX:?set PDP10_PREFIX}"
case "$PDP10_PREFIX" in /*) ;; *) PDP10_PREFIX="$PWD/$PDP10_PREFIX" ;; esac
export PDP10_PREFIX
: "${TMPDIR:=$HOME/tmp}"
export TMPDIR
mkdir -p "$TMPDIR"
. "$root/install-priv-v1.sh"
: "${JOBS:=2}"
case "$JOBS" in ''|*[!0-9]*|0) echo "invalid JOBS" >&2; exit 2;; esac
# The existing Makefile owns executable and SIXMD installation.
cd "$root"
make -j"$JOBS" PREFIX="$PDP10_PREFIX" PDP10_PREFIX="$PDP10_PREFIX" all
p10_install_select "$PDP10_PREFIX/bin" "$PDP10_PREFIX/bin/"* "$PDP10_PREFIX/share/daimos/manual"
p10_install_run make PREFIX="$PDP10_PREFIX" PDP10_PREFIX="$PDP10_PREFIX" install-built-v1
