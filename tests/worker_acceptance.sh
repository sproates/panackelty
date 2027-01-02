#!/bin/sh
set -eu
# Unchanged runtime/compiler reuse #1051 evidence. Exercise new complete programs
# through the ordinary installed launcher and report bounded map measurements.
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-worker-acceptance.XXXXXX")
trap 'rm -rf "$work"' 0
make -j2 install PREFIX="$work/toolchain"
PANACK_PW6_INSTALL="$work/toolchain" node tests/public_worker_acceptance.cjs
node tests/public_worker_map_measure.cjs

# Public stdlib additions must also satisfy the exact archive inventory.
sh tests/nightly_worker_contracts.sh package
