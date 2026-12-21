#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
cp tests/fixtures/stdlib/filesystem_general/template.panack "$work/async.panack"
cp tests/fixtures/stdlib/filesystem_general/ordinary.panack "$work/ordinary.panack"
