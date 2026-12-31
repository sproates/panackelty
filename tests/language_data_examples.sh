#!/bin/sh
# The B2 learning units use the existing source/saved transcript assertions.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-language-data.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
for example in configured_port option_result validation_policies validated_dispatch \
    json_round_trip json_configuration json_limits exact_prices decimal \
    strings text_preview decode_message collections_and_bytes count_votes \
    unique_names group_orders callables generic_functions generic_methods \
    owned_methods record_updates pattern_search public_api twin_sensors; do
    if ! sh tests/run_probe.sh tests/runner/main.panack --example "$example" > "$work/result" 2>&1; then
        cat "$work/result" >&2
        exit 1
    fi
    printf 'B2 %s: source and saved transcript passed\n' "$example"
done
