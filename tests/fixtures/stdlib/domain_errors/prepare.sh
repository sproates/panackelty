#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/domain_errors/template.panack "$work"
