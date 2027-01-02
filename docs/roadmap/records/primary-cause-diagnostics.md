# Primary-cause call diagnostics

RM#64 / GI#170, 2 January 2027. Based on next `ebc80444`, following the
[Map diagnostic correction](map-guard-diagnostics.md). This batch improves error
reporting for callback effects and conflicting generic arguments. Integration
requires the focused Linux/macOS profile. No release is allocated.

## What changes

An effectful callback cannot satisfy a pure callback parameter:

```panackelty
pure apply[T](callback: PureFn[Nat,T]): T { callback(1) }
main(): Void {
  print(apply((n: Nat): Nat => { print(n); n }))
}
```

Previously this also advised supplying explicit type arguments because inference
could not cross the incompatible callable effect. That advice does not fix the
problem. The argument mismatch now adds: `Callback effects must match the required
callable type.` The dependent missing-type message is omitted. An unrelated
unresolved parameter still receives its own diagnostic.

For `choose(1, "wrong")`, where both arguments require the same generic `T`,
the compiler retains `inference for choose: incompatible types Nat and Str`
at the conflicting argument. It omits the second whole-argument mismatch when
that message describes the same failure. Named/default calls retain an already
reported contextual mismatch, rather than adding inference and generated-default
copies of it.

This is selective reporting, not a general stop-after-first-error policy.
Independent arguments, fixed callback slots, invalid defaults and separate
generic conflicts remain visible.

## Safety and implementation boundary

All inference, required-type checks, refinement, deferred guard obligations and
type-check evidence still run. The change filters diagnostic collection only:

- Missing generic evidence is associated with a known incompatible callable
  effect only when that parameter occurs beneath the incompatible head.
- A reported generic conflict covers a final mismatch only when the expected
  type is complete and the argument's non-generic parts remain compatible.
- Named arguments keep their checks at the original evaluation point. Recorded
  mismatches include their expected type; later suppression requires that same
  type and the ordinary mismatch message, never a guard-proof diagnostic.
- Generated default-helper messages are omitted only when the written call
  already reports the same mismatch at the same source position. Other default
  failures remain.

Pure callbacks remain usable in ordinary callable slots. There is no new effect
conversion, result-directed generic inference, implicit guard conversion or
generic function-reference inference. The language specification remains accurate;
this batch changes neither type rules nor bytecode formats. Compiler bytes change
the existing cache identity; the cache schema is unchanged.

## Focused evidence

`tests/primary_cause_diagnostics.sh` checks one complete positive program through
source and verified saved bytecode, plus 17 rejection cases. These cover ordinary
and async effect conflicts, imported named/default calls, reordered arguments,
invalid defaults, independent errors, genuine ambiguity, mixed fixed/generic
callback requirements and explicit type arguments. Source positions are asserted
for the representative effect and generic conflict. Rejection produces no artifact.

An acceptance-only replay against the previous seed, with new wording assertions
omitted, accepts and rejects the same 18 programs. Existing named/default callback,
named-argument, ergonomic-value and Map suites pass, including guard controls and
cold/warm/rebound cache checks. The 21 nested-worker source/saved fixtures pass.

The refreshed seed reproduces itself byte for byte and passes VM verification:
`c10c0548baef644ac099008cc48c4c4cae7ca41f477f61cf765398c383fcda74`.
The accepted named-callback fixture emits byte-identical bytecode under old and
new seeds. Five alternating direct compilations of the named-arguments functional
fixture have wall-time medians of 0.11 s for both seeds (old range 0.11–0.17 s;
new 0.10–0.13 s). This small local sample is a regression smoke check, not a
general performance result.

Four browser/WASI adapter replays pass: a pure callback, ordinary effect refusal,
generic conflict and named/default effect refusal. They use the new seed with
retained browser assets `474ba105e35ede0f89cee06885d481e51000492f4fc59a18d6923cc2d2dfb263`.
This establishes adapter compatibility, not a browser release or UI acceptance.

The existing `callback-inference` Linux/macOS profile includes the new cases and
the Map suite alongside its existing checks. Documentation, workflow contracts,
routing regressions and whitespace checks complete the focused route. No full
verification is required or claimed.

## Remaining scope and website impact

This completes the selected primary-cause batch on validated integration. GI#170
remains open for assessment of other concrete inference/diagnostic gaps. Do not
infer a general diagnostic dependency framework or broader inference redesign
from these corrections.

No immediate website correction is needed: published type/effect guidance remains
true for its released version. The next selected release's diagnostic summary
should include these improvements alongside the earlier GI#170 corrections.
Website publication and release selection remain separate decisions.
