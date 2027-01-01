# B2: language and data learning units

GAP-007 was subsequently resolved on next by [Map traversal and optional lookup](map-iteration-lookup.md). The original observations below remain historical evidence.

GAP-006 follow-up: [checked Rat-to-Nat conversion](checked-numeric-conversion.md)
is implemented on next after alpha.20. The gap table below preserves what the
B2 assessment originally found.

GI#310, 31 December 2026. Builds on [B1](idiomatic-b1-assessment.md) and the
[programme design](idiomatic-panackelty-programme.md). The
[worked-example guide](../../guides/LANGUAGE_DATA_EXAMPLES.md) owns the 24-unit
assessment: eight new complete sources and sixteen retained units, with task,
expected behaviour, limitations and a suggested adaptation for each. These are
assessed learning units, not 24 new files or a percentage of language readiness.

## Delivery

New sources: configured_port, json_round_trip, json_configuration, json_limits,
exact_prices, group_orders, pattern_search and record_updates. The port example
moves the ergonomics guide's complete program into one canonical source; the
existing guide checker reads that source and retains an independent expected
output. It checks missing/default, a valid supplied port, malformed text and explicit
recovery. The attempted boundary-loop expansion exposed GAP-008 below and was
not retained as a working lesson; those extra cases are not claimed as passed.

JSON lessons cover exact parsing/encoding, object order, Unicode/control escaping,
explicit domain conversion, missing/null/wrong-kind distinctions, unknown fields,
positive budgets, duplicate keys, malformed input and bounds. NonFiniteDecimal is
an explicit encoding error, not implicit rounding. The configuration keeps its
numeric budget as Rat; no unsafe conversion is introduced to imitate a missing API.

The price, grouping, pattern and record lessons compose existing features. The
map example documents its explicit key list rather than inventing an iteration
API. Two retained owned-method examples lose stale unreleased-alpha.14 comments.
No language, library, compiler, VM or package manifest behaviour changes.

## Verification and review

The batch is checked with the existing functional runner's named-example route:
all 24 units compare source and saved-v10 output with independently written
transcripts. The ordinary inventory grows from 46 to 54 entries (including three
namespace entries), with its derived whole-run transcript assertion count changing
from 646 to 670. Those totals are registration facts, not a full-run claim.
Inventory and mutation checks exercise additions, omissions, ordering and totals;
the smoke fixture is compiled without running the whole suite.

`tests/language_guides.sh` checks the canonical port source, guide outputs and
its other existing examples. The manual Validation profile has a mutually
exclusive `language_data_examples` input for the same focused Linux/macOS checks.
Other profiling jobs are excluded when selected; no `make check` is invoked.
Workflow syntax/exclusion assertions and documentation links are checked.

Development branch/PR commits use the CI skip directive to prevent the conservative
full route from starting. The manual focused run supplies exact-head hosted
acceptance before integration. This is a scoped validation decision for this
example/registration/guide batch, not a generic exemption for changes to the runner.
No assertion is removed; runner execution logic is unchanged.

Self-review caught and corrected a hand-written JSON escape expectation (`\n`
versus the encoder's valid `\u000a`), an unsupported catch-all match spelling in
an initial decoder, a fixture-list reflow that defeated an order mutation, and
Ruby-version compatibility in the workflow assertion. Conditional variant patterns
now express the decoder's mismatch cases. New output expectations were written
from the intended behaviour, not copied wholesale from execution.

No independent review was requested for this examples batch. The checks establish
these bounded programs and existing contracts, not newcomer acceptance, exhaustive
API coverage or cross-platform installed application acceptance. Native performance
is unchanged; sample inputs are small and bounded, and no new performance claim
is made. Website handover remains GI#310's later curriculum publication, with no
article or live-site edits.

## Gaps and disposition

All classifications below remain proposals under the programme's owner-led
release decisions. The source baseline is next `7ab18ba6`, with alpha.20 numeric,
collection and JSON contracts. No failure is silently converted into a new release
commitment or an accepted intentional limitation.

| Gap | Evidence and user impact | Current disposition / closure |
| --- | --- | --- |
| GAP-004: modern Option/Result discoverability | The previously guide-only port/default/recovery task now has a canonical source, catalogue link and boundary transcripts | Teaching fix delivered by B2. Owner's selected learning scenario and acceptance still determine non-alpha closure |
| GAP-005: small JSON lessons | Round trips, schema conversion and resource/error cases now have dedicated public-API examples with exact expected outcomes | Teaching fix delivered by B2. Does not claim a general schema codec or every JSON limit permutation |
| GAP-006: checked numeric conversion | JSON numbers are Rat; the specification says `.nat()` traps for negative/fractional values, checked conversions are deferred, and no public rational component API is documented. Safe arbitrary JSON count/port decoding lacks a direct checked conversion | Unclassified. Propose required if typed numeric JSON input is a selected release scenario. Design a checked conversion separately and test negative, fractional, integral, zero and large values; no display-string workaround or compiler change in B2 |
| GAP-007: collection iteration and optional lookup | Public Map has `has/get/put` but no iteration or optional lookup; grouped-order reporting keeps a separate key list and checks membership before `get` | Unclassified. Working documented approach exists, so propose later improvement unless the selected application workload makes the extra bookkeeping unreasonable. Assess a public API separately; this is not evidence of a runtime defect |
| GAP-008: guarded-port composition rejection | Appending the loop below to the canonical port example's main makes alpha.20's checker report deferred type checks, first at the previously accepted `Port(8082)` recovery. The unchanged four-case example passes | Unclassified. Propose required if this ordinary guarded-input composition is a supported release scenario. Follow-up fixes guarded scalar interpolation; see the [cause and focused acceptance](guarded-interpolation.md). The preserved appended programme is now a source/saved-bytecode regression |

### Reproduce GAP-008

Copy `examples/configured_port.panack` to a working file and append this inside
`main`, after `print(recovered)` and before its closing brace:

```panack
  for candidate in ["1", "65535", "0", "65536", "", "100000", "λ", "-1"] {
    match parse_port(candidate) {
      Ok(port) => print("Accepted port: ${port}"),
      Error(problem) => print("Rejected input: [${candidate}]")
    }
  }
```

Run `panack check` on that file with the alpha.20 seed/library. The local check
reports `function is not completely checked for identity emission: main` with
three deferred type checks, first at the recovery's `Port(8082)`. Removing the
appended loop restores the passing source/saved transcript. Extracting the recovery
into a pure helper also retained deferred checks, so no claim of a general
workaround is made. This is a bounded source rejection reproduction, not a
runtime crash. The subsequent [compiler fix](guarded-interpolation.md) identifies
guarded scalar interpolation as the cause and retains this exact programme as a
regression fixture. No workaround was added to the teaching source.


GAP-001 public workers remains with GI#1013. GAP-003 internal HTML example migration
remains B3 work. The B1 entry-guidance corrections remain credited. Source/API
inspection is the evidence for GAP-006/007; no claim of a trapped production job,
missing numeric precision or concurrency regression is made.

## What remains

This delivers the planned first B2 envelope of 20–30 assessed language/data units
as 24 units. It does not exhaust each strand. Follow-up coverage includes lazy
fallback effects, broader numeric conversion, detailed generic/inference boundaries,
opaque consumer modules, stable equal-key ordering and independent newcomer replay.
Some are teaching tasks; the numeric and collection API proposals remain separate.

The [GAP-008 compiler correction](guarded-interpolation.md) is integrated. The
[A1 site-audit increment](idiomatic-a1-site-audit.md) follows with its command/report
contract, public-package source and local-site acceptance. B3's I/O/resource
lessons can then grow from the real application. A3 worker integration still
requires the separately agreed public worker API. No release allocation or claim
that all non-alpha gaps are closed follows from this batch.
