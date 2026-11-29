#!/bin/sh
set -eu
work=$1
mkdir -p "$work/ordinary-root" "$work/async-root"
cp tests/fixtures/stdlib/filesystem_staging/template.panack "$work/ordinary.panack"
sed -e 's@import stdlib/filesystem/staging as stage@import stdlib/filesystem/staging/async as stage@' \
    -e 's@import stdlib/filesystem/confined as confined@import stdlib/filesystem/confined/async as confined@' \
    -e 's@import stdlib/host as host@import stdlib/host/async as host@' \
    -e 's/^main()/async main()/' \
    -e 's/stage\.\([a-z_]*\)(/await stage.\1(/g' \
    -e 's/confined.read(/await confined.read(/g' \
    -e 's/host.arguments(/await host.arguments(/g' \
    -e 's/host.stdout(/reported = await host.stdout(/g' \
    "$work/ordinary.panack" > "$work/async.panack"
