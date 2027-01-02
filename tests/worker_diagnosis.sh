#!/bin/sh
# One observer pass; normal benchmark evidence remains separate.
set -eu
make -j2 native
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-worker-observer.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
git archive HEAD | tar -x -C "$work"
node tests/experiments/worker_cost/prepare.cjs "$work"
make -C "$work" -j2 build/vm/panack-vm
PANACK_WORKER_DIAGNOSTIC_VM="$work/build/vm/panack-vm" node tests/developer_worker_benchmark.cjs --diagnostic
