#!/bin/sh
set -eu
work=$1
port=$2
mkdir -p "$work"
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/http_stream/template.panack "$work"
for mode in ordinary async; do
  sed "s/PORT/$port/g" "$work/$mode.panack" > "$work/$mode.ready"
  mv "$work/$mode.ready" "$work/$mode.panack"
done
