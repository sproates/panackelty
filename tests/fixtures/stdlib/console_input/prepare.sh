#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/console_input/template.panack "$work"
