#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
mkdir "$work/root"
printf abc > "$work/root/file"
ln -s file "$work/root/link"
ln -s ../outside "$work/root/escape"
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/filesystem_errors/template.panack "$work"
