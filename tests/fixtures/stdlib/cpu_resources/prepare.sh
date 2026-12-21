#!/bin/sh
# Shared preparation for the asserting resource tests and focused coverage.
set -eu
work=$1
mkdir -p "$work"
printf hello | gzip -n > "$work/hello.gz"
cat "$work/hello.gz" "$work/hello.gz" > "$work/members.gz"
for effect in ordinary async; do
  if [ "$effect" = async ]; then suffix=/async; effect_keyword=async; await_keyword=await; legacy_check=
  else suffix=; effect_keyword=; await_keyword=; legacy_check='legacy_gzip_checks()'; fi
  case "$work" in /*) absolute=$work ;; *) absolute="$PWD/$work" ;; esac
  sed -e "s|SUFFIX|$suffix|g" -e "s/ASYNC/$effect_keyword/g" -e "s/AWAIT/$await_keyword/g" -e "s/LEGACY_CHECK/$legacy_check/g" -e "s|ROOT|$absolute|g" tests/fixtures/stdlib/cpu_resources/template.panack > "$work/$effect.panack"
done
