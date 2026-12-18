# Typed nested programs

These sources replace the v9 children used by native nested-invocation and
allocation-failure tests. The fixed artifacts in
`tests/unit/vm/typed_nested_artifacts.h` are compiled from these sources.
From the repository root, run `node tests/fixtures/nested_invocation/generate.cjs`
to compare them, or add `--write` to refresh them deliberately.

The tests preserve inherited and explicit arguments, asynchronous completion,
returned SHA and gzip handles, child resource cleanup and runtime traps. The
trap source uses an out-of-bounds access. Record and callable children remain
independently constructed in `typed_nested_fixture.h`. All children use v10.
The missing-main mutation locates the function name after the schema sections.

These fixed artifacts are never regenerated inside the allocation-failure
sweeps. Compiler regeneration is a separate reproducibility check.
