#!/bin/sh
set -eu
# Reject residual declarations in migrated compiler tables or the C registry.
# The expected names come from the emitted include, never a second name list.
names=$(sed -n 's/^    {"\([^"]*\)".*/\1/p' src/vm/native_registry.inc)
for name in $names; do
    if grep -F "\"$name\"" src/compiler/resolver.panack src/compiler/checker.panack \
        src/compiler/purity.panack src/compiler/module_bindings.panack \
        src/compiler/module_bodies.panack src/vm/builtins.c; then
        echo "duplicate maintained native declaration: $name" >&2
        exit 1
    fi
done
[ -n "$names" ]
