#!/bin/sh
set -eu
work=$1
mkdir -p "$work/root"
printf confined > "$work/root/file"
ln -s file "$work/root/link"
ln -s ../outside "$work/root/escape"
cp tests/fixtures/stdlib/filesystem_confined/template.panack "$work/async.panack"
sed -e 's@stdlib/filesystem/confined/async@stdlib/filesystem/confined@g' \
    -e 's@stdlib/host/async@stdlib/host@g' \
    -e 's/async main()/main()/g' -e 's/await //g' \
    -e 's/printed = require(host.stdout("confined: ok"))/host.stdout("confined: ok")/' \
    "$work/async.panack" > "$work/ordinary.panack"
