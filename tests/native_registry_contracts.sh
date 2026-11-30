#!/bin/sh
set -eu
# Every VM row is generated. Specialised type rules remain explicit;
# fixed-signature names must still disappear from all former declaration sites.
all_names=$(sed -n 's/^    {"\([^"]*\)".*/\1/p' src/vm/native_registry.inc)
fixed_names=$(awk '
    /^\/\* Fixed-signature operations/ { fixed=1; next }
    /^\/\* Specialised compiler-owned operations/ { fixed=0 }
    fixed { print }
' src/vm/native_registry.inc | sed -n 's/^    {"\([^"]*\)".*/\1/p')
for name in $all_names; do
    if grep -F "\"$name\"" src/vm/builtins.c; then
        echo "duplicate maintained VM declaration: $name" >&2
        exit 1
    fi
done
for name in $fixed_names; do
    if grep -F "\"$name\"" src/compiler/resolver.panack src/compiler/checker.panack \
        src/compiler/purity.panack src/compiler/module_bindings.panack \
        src/compiler/body_types.panack src/compiler/body_evidence.panack src/compiler/body_domains.panack src/compiler/body_calls.panack src/compiler/module_bodies.panack; then
        echo "duplicate maintained fixed native declaration: $name" >&2
        exit 1
    fi
done
[ -n "$all_names" ] && [ -n "$fixed_names" ]
# Shared metadata owns recognition and effects for specialised operations too.
# The three compiler-only virtual calls have no registry rows.
special_names=$(sed -n 's/^[[:space:]]*NativeSpecialisation("\([^"]*\)".*/\1/p' src/compiler/native_contracts.panack)
[ -n "$special_names" ]
for name in $all_names $special_names; do
    if grep -F "\"$name\"" src/compiler/resolver.panack src/compiler/purity.panack \
        src/compiler/module_bindings.panack; then
        echo "duplicate maintained native recognition/effect/owner: $name" >&2
        exit 1
    fi
done
