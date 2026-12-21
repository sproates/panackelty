#!/bin/sh
# Render the same ordinary/async fixture for normal tests and source coverage.
set -eu
template=$1
work=$2
for mode in ordinary async; do
  if [ "$mode" = async ]; then suffix=/async; effect=async; wait=await
  else suffix=; effect=; wait=; fi
  sed -e "s@SUFFIX@$suffix@g" -e "s/EFFECT/$effect/g" -e "s/WAIT/$wait/g" "$template" > "$work/$mode.panack"
done
