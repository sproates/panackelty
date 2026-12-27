#!/bin/sh
# Focused HTTPS error classification and consumer checks; no full validation.
set -eu
export PANACKELTY_STDLIB_PATH="${PANACKELTY_STDLIB_PATH:-$PWD/src/stdlib}"

for source in package_diagnostic_unit host_runtime_unit stdlib_error_contracts_unit; do
    sh tests/run_probe.sh "tests/runner/$source.panack"
done
./bin/panack check --project packages/http/panack.json
sh tests/http_stream_errors.sh
for facade in 0 1; do
    for fixture in tls-ok tls-wrong-host tls-untrusted tls-handshake; do
        printf 'HTTPS reporting: diagnostic=%s fixture=%s\n' "$facade" "$fixture"
        PANACK_HTTP_DIAGNOSTIC_CLIENT=$facade sh tests/http_client_package.sh "$fixture"
    done
done
sh tests/http_client_package.sh tls-package-stream-untrusted
sh tests/http_client_package.sh tls-crawl-policy
sh tests/package_https.sh
