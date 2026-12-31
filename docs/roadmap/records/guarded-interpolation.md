# Guarded scalar interpolation: GAP-008

31 December 2026. Follow-up to the [B2 language/data assessment](idiomatic-b2-language-data.md)
under GI#310. This fixes the compiler rejection exposed by the port lesson; it
neither changes the worker design nor expands the examples programme's scope.

## Cause and correction

The preserved programme passed until a successful `Port` was interpolated inside
its boundary loop. Reductions showed that the loop and Result match themselves
were accepted. Interpolating the same guarded value in a match without a loop
also failed. `bind_body_string` unconditionally deferred every guarded local,
although its declaration already supplied a scalar base. The final emission
error reported retained obligations, sometimes beginning at an earlier recovery
constructor, rather than identifying the unsupported interpolation.

The checker now tests the guarded type's declared base against the existing
scalar interpolation contract. The bound child and explanation retain the
original nominal type and declaration identity. There is no new implicit
conversion, guard bypass, runtime operation or bytecode format change. Unknown
locals and non-scalars still reject, and an unproved guarded constructor still
prevents emission.

Existing explanation tests had explicitly required guarded-local deferral.
They now require acceptance and retention of the nominal type. The independent
test for effect evidence in a deferred function uses an unproved guarded
constructor, so that coverage remains meaningful after this fix.

## Focused acceptance

`sh tests/guarded_interpolation.sh` builds the development candidate and stages
it with the real launcher and library in a path containing spaces. It checks:

- The preserved port programme, including recovery, valid endpoints 1/65535 and
  rejected zero, oversized, empty, non-digit and Unicode inputs.
- Guarded Nat, Int, Dec and Str interpolation, repeated values, expression
  interpolation, and ordinary Bool rendering.
- Source and verified saved-bytecode output against independent transcripts;
  saved execution happens after removing the entry source.
- Invalid guarded construction, record interpolation and unresolved names,
  requiring failure and no emitted artifact.
- The complete existing module-binding and checker suites, plus both complete
  CLI explanation suites against the candidate. The ordinary explanations run\n  through the installed launcher; the proof suite also retains its intentional\n  unconfigured-seed check from the source checkout.

The manual `guarded_interpolation` profile runs this acceptance on Linux and
macOS, with documentation and workflow checks. Other profile jobs are excluded.
Full verification is deliberately not run. The bootstrap seed and stable local
installation remain unchanged; the fix is in compiler sources and the tested
candidate, for inclusion in a future release build.

The original alpha.20 rejection remains useful baseline evidence. Tests do not
claim support for previously unsupported guarded bases or constructor proofs.
No website change is needed before release; the live site describes the released
compiler. Existing historical design records retain their dated baseline claims.

## Local evidence

The preserved alpha.20 reproduction rejects before the change and checks/runs
with the candidate after it. Local module-binding acceptance passes 4,119
assertions and the checker suite passes 335. The proof explanation suite passes
166 assertions. Hosted results must be green on the exact PR head before merge.
The specification already permits guarded scalar interpolation; no syntax or
public API documentation change is required.
