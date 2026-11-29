#!/bin/sh
set -eu
work=$1
port=$2
mkdir -p "$work"
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/http_stream/template.panack "$work"
for mode in ordinary async; do
  if [ "$mode" = async ]; then adapter='await transport_checks()'; else adapter='legacy_checks()'; fi
  sed -e "s/PORT/$port/g" -e "s/ADAPTER_CHECK/$adapter/" "$work/$mode.panack" > "$work/$mode.ready"
  mv "$work/$mode.ready" "$work/$mode.panack"
done
