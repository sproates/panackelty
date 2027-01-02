#!/bin/sh
# Bounded acceptance replay. Product correctness evidence is reused separately.
set -eu
make -j2 native
node tests/developer_worker_benchmark.cjs --acceptance
