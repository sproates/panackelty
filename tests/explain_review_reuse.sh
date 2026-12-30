#!/bin/sh
set -eu
make explain-tool
sh tests/workflow_yaml.sh
sh tests/run_probe.sh tests/runner/explain_cache_codec.panack
sh tests/explain_cache.sh
PANACKELTY_EXPLAIN_CACHE=0 expect tools/explain/test.exp
sh tests/explain_installed.sh
