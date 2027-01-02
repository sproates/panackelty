# Bounded inference and diagnostics assessment

RM#64 / GI#170, 2 January 2027. Assessed current `next` at
`ec4f19880710d006474f75958e70ce5a37d1141c`. This delivers the requested assessment,
not an inference implementation or release allocation. The next few alpha releases
remain selected by practical gaps, without a fixed countdown to non-alpha.

## First implementation follow-up

The [named/default callback correction](named-callback-inference.md) implements the
first recommended batch, subject to its focused hosted checks and integration.
The findings and probe snapshots below preserve the pre-fix baseline. The Map
case remains separate; broader inference work is not selected.

## Finding and recommendation

**First fix generic callback inference through named arguments and omitted
defaults.** A fully typed inline callback succeeds positionally but fails when
named/default argument handling is selected. The failure is reproduced in ordinary
pure functions, imported functions and `workers.scope`; it is not a worker-runtime
problem. This is an inconsistency with the existing input-based inference contract,
not a request for a new inference algorithm.

**Then address contextual empty values in collection operations.** A known
`Map[Str,Option[Nat]]` rejects an inline `None()` with an internal emission-gate
message, while the same value in a typed binding works. It fails without chaining
too. Its checking path differs from the callback failure, so the fixes should not
be assumed to share an implementation.

Both are small source-level obstacles to using delivered features. They outrank
global inference expansion because the needed information is already present in
the call or receiver. No later assignments, expected ordinary-function return
types, implicit conversions or global constraint search are needed.

## Reproduction and controls

The [complete probe record](inference-diagnostics-probes.md) preserves all 27 entry
sources, one imported helper, compilation outcomes, diagnostics and successful
outputs. Fourteen compile and pass native bytecode verification; their source and
saved runs have matching stdout/stderr and successful exit status. Thirteen reject
without an artifact. Rejection includes intended negative controls, not thirteen
compiler defects.

| Observation | Classification | Evidence and boundary |
| --- | --- | --- |
| Typed inline callback works positionally, fails with a named argument or omitted default | Compiler consistency defect; high confidence | `callback-positional`, `callback-default`, `callback-labelled`, `callback-default-all`; supplying every positional argument restores acceptance |
| Imported defaulted call and `workers.scope` show the same failure | Same observed class across module/effect boundaries | `imported-inline`, `worker-inline`; explicit generic arguments work, as does a named worker function |
| A bound callback or a separate concrete argument supplies enough evidence | Useful controls and workarounds | `callback-bound`, `callback-other-evidence`, `callback-reordered`; argument order alone is not the observed cause |
| Inline `None()` rejected by an already typed Map | Context propagation/obligation limitation and diagnostic defect; high confidence in behaviour | `map-single` and `map-inline`; `map-bound` and `map-some` work, while wrong payload type still rejects |
| Payload-free constructor passed to an ordinary concrete parameter | Existing contextual support works | `constructor-parameter` accepts `None()` for `Option[Nat]` |
| Empty generic input despite receiving annotation | Intentional input-only inference boundary | `generic-empty` rejects with explicit-type-argument guidance; `generic-empty-explicit` succeeds |
| Callback with no available input type | Intentional ambiguity rejection | `callback-ambiguous` points to the anonymous parameter and asks for an annotation |
| Generic body assumes an unconstrained type is Nat | Correct rejection | `callback-untyped-input` also deliberately contains an invalid generic body; its two diagnostics are not counted as two defects |
| Conflicting inputs, wrong Map payload, effectful callback in a pure slot | Correct rejection, with room to reduce secondary diagnostics | `generic-conflict`, `map-wrong`, `callback-effect`; effects and concrete receiver types must remain enforced |
| Nat/Int inputs and typed Option matching | Existing inference and pattern behaviour works | `generic-numeric`, `pattern-context` |
| Generic named-function reference | Explicitly unsupported design, not a new regression | `generic-reference` gives the documented non-generic-wrapper guidance |

The spec already says generic calls gather input evidence, including callable
signatures, before substituted argument checks. It also deliberately excludes
inference from the receiving annotation and generic function references. See
[generic functions](../../reference/SPEC.md#generic-source-functions) and
[the callable rules](../../reference/SPEC.md). These conclusions do not propose
removing those exclusions or weakening the type/effect system.

## Source diagnosis

In `src/compiler/module_bodies.panack`:

- `body_call_with_receiver` selects `body_named_call` for labelled arguments or
  omitted defaults; otherwise it selects `body_call_positional`.
- `body_named_call` leaves callbacks unbound during initial evidence collection,
  derives expectations from the other arguments, then checks a newly bound callback
  against those still-incomplete expectations. `body_require_value` can therefore
  report `PureFn[Nat,Nat]` against `PureFn[Nat,unresolved type]` before the final
  positional call has gathered the callback's result evidence.
- The positional path binds contextual callbacks before its final generic
  inference/checking pass. This agrees with the paired success/failure probes.

This identifies a credible local cause and intervention point; no experimental
compiler patch was applied, so a corrected implementation is not yet verified.
Defaults, written evaluation order, guard facts and temporary bindings are part
of the named-call transformation and must survive any correction.

The Map path uses `body_collection_call` and `body_collection_call_solutions` in
`src/compiler/body_calls.panack`. The latter obtains solutions from collection
slots towards argument types; `body_solutions` in `body_types.panack` solves holes
in its first operand. That direction supports filling an empty receiver but does
not itself fill the hole in the argument `Option[?]` from `Option[Nat]`. The final
emission gate reports the remaining obligation at `None()`, with its primary caret
on `main`. This is a specific follow-up hypothesis, not proof that simply reversing
solutions everywhere is safe. Concrete receiver arguments must remain fixed.

## First implementation batch: named/default callback consistency

**Outcome:** the existing input-based generic contract works consistently for
positional, labelled and defaulted calls, including imported functions and async
worker callbacks. A user need not extract a typed temporary or repeat generic
arguments merely because a default was omitted.

Proposed approach:

1. Gather available callback signature/body-result evidence before final argument
   compatibility checks. Reuse the existing inference and contextual-binding
   machinery; do not add worker-name special cases or accept unresolved types.
2. Preserve written evaluation order and exactly-once evaluation, declaration-order
   default dependencies, explicit type arguments, receiver substitutions, guard
   facts, purity and scoped-capability restrictions.
3. Report genuine ambiguity at the relevant argument, naming the unresolved
   parameter and a valid annotation or explicit-type remedy. Do not replace a
   real effect mismatch with a misleading generic-parameter error, or suppress
   conflicting evidence merely to reduce diagnostic count.

Acceptance should promote the motivating probes into focused regressions and add
named/default cases for: inferred callback results, omitted callback parameter
annotations with known input context, imported/generic forwarding, explicit type
conflicts, wrong effects, genuinely missing input evidence, multiple callbacks,
reordered labels, default dependencies, guarded arguments and evaluation order.
Source and saved results must agree. Retain the worker ownership/escape checks
applicable to the changed call path; no new scheduler work is selected.

**Estimated size:** medium, approximately one compiler/test/documentation PR and,
if needed, one seed/browser acceptance PR. The split depends on whether the seed
and browser evidence fit safely in the same batch. This is an estimate for the
bounded correction, not for all of GI#170.

The compiler source and saved seed must be reconciled before claiming the public
CLI corrected. Check cold/warm body-cache behaviour and update cache invalidation
identity if required. No opcode or bytecode version change is anticipated from a
checking correction, but confirm that against the eventual diff. Use a small
paired compilation sample to detect duplicated checking work; no performance gain
or acceptance threshold is invented by this assessment.

## Subsequent work and stop conditions

The next candidate is receiver-to-argument context for empty collection values,
starting with `Map.put(None())`, concrete receiver preservation and a source-level
error if an obligation genuinely remains unresolved. Keep that separate unless
implementation demonstrates a shared safe solution.

Do not expand this first batch into global inference, generic function references,
backwards inference from callback bodies, traits, higher-rank polymorphism, numeric
model changes, structured diagnostic codes, editor fixes or a whole compiler
rewrite. An unknown mechanism requiring those changes is a reason to return with
a smaller proposal, not silently broaden implementation.

This assessment samples the recorded friction and nearby controls. It does not
exhaust recursion, every record/enum combination, imported package topology,
numeric edge case or all effect/ownership interactions. Existing accepted coverage
is retained. GI#170 remains open; the first implementation batch awaits selection.
Its old alpha.17 allocation is historical and superseded by the current future-alpha
direction. No specific release is allocated.

## Evidence and validation limits

- Local host: macOS 26.5 (25F71), arm64. This is observation, not a new support claim.
- Reused compiler seed SHA-256:
  `a4a24788bcbd389171b6c79c3a67003de07ffef6cfc1a4398c4a21b064a28438`.
- Current native VM SHA-256:
  `b613bf9d7ab3a062f74928b0cb18bbbc8f95d9ce44becd13971ecda4a726a730`.
- `make native` refreshed the local VM. The compiler/stdlib source tree has no
  changes since seed delivery `4188fb40`; retained seed acceptance is reused,
  rather than rebuilding the compiler for an unchanged-input assessment.
- Focused local compilation, verification and source/saved execution only.
  Hosted documentation checks validate the record, not cross-platform execution
  of these probes. No benchmark programme, full verification or publication.
- No published website claims change. Public API/spec and release policy are
  unchanged; implementation would need its own documentation review.

## Second implementation follow-up

The [Map insertion correction](map-context-inference.md) addresses the recorded
empty-value context failure and its internal diagnostic. The original probes
remain baseline evidence; the delivery record states the new safety tests and
the separate nested-guard diagnostic limitation.
