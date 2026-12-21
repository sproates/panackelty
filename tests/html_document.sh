#!/bin/sh
# Preserve the complete focused entry point; scheduling is shared with CI.
exec sh tests/run_validation_groups.sh documents
