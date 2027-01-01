# Language and data: worked examples

The initial 24 learning units combine eight new programs with sixteen retained examples.
The ledger adds B2-25–B2-28 below; see the [current coverage ledger](../roadmap/records/idiomatic-coverage-current.md)
for the reconciled B2/B3 curriculum.
They use the native alpha.20 language/library baseline. The eight new source files
are on `next`; they are not in the published alpha.20 archive. Use a repository
checkout or your own copy of the linked source with the matching native toolchain.
Each is a complete program
with an independently specified output transcript, checked from source and saved
bytecode. They teach selected contracts, not every operation in a language family.

Start with [installation](INSTALLATION.md) and the [task catalogue](EXAMPLES.md).
From the repository root:

```sh
./bin/panack run examples/configured_port.panack
./bin/panack compile examples/configured_port.panack -o /tmp/configured-port.bc
./bin/panack run /tmp/configured-port.bc
```

For another standalone example, substitute its filename. Namespace units use their
`main.panack` path. With an installed command, use `panack` and the path to your
own source copy. These examples use fixed small inputs so the output is repeatable;
edit a working copy for the adaptation exercises. They are not installed CLI tools.

## Missing input and invalid input are different decisions

[Configured port](../../examples/configured_port.panack) chooses `8082` only when
there is no argument. An explicitly supplied empty string, a non-digit, zero or
an out-of-range port is invalid. The parser checks the text before `parse_nat`
and validates the resulting number before constructing the domain value.

`??` makes the missing-value decision. `<-` propagates an error, and `or problem`
makes a recovery or conversion decision. The main program deliberately recovers
from one invalid input, then reports the result. A real
application chooses whether recovery is appropriate; the library does not silently
substitute a port for every failure. This is also the canonical source used by
the [ergonomics guide](LANGUAGE_ERGONOMICS.md).

Compare [explicit matching](../../examples/option_result.panack) with
[validation policies](../../examples/validation_policies.panack). Matching is useful
when both variants deserve a response. The policies show three different contracts:
render a structured error into text, recover with a valid label, or propagate the
original typed error unchanged. Recovery must produce the required success type.

## JSON is a data boundary

Start with [round trips](../../examples/json_round_trip.panack). The program encodes
an ordered object containing quotes, a newline, Unicode, an exact fraction and an
integer beyond binary floating-point's consecutive-integer range. Parsing the text
recovers the same value. Exponent spelling is normalised, but the number stays exact.
The encoder spells the newline as `\u000a`; it is still one JSON string, not a
physical line break in a JSON Lines record.

[Configuration decoding](../../examples/json_configuration.panack) adds application
rules. Parsing produces a `json.Value`, not a `Configuration`. Small domain helpers
check variants before accessing payloads, then validate a nonblank name and positive
budget. The example rejects unknown fields deliberately. Missing `enabled` defaults
to `false`; explicit `null` is an error. Other applications may choose a different
schema policy, but should make that policy visible.

The budget remains a `Rat`. For a whole-number count on `next` after alpha.20,
use [`numeric.to_nat`](../reference/numeric.md) after matching `json.Value.Number`.
It returns a structured negative/fractional error and does not truncate. A large
integer may convert successfully but still exceed the application's limit;
check that limit separately. The [stock report](../../examples/io/stock_report/README.md)
accepts numeric quantities and demonstrates both decisions.

Do not call the partial `.nat()` directly on arbitrary JSON numbers or try to
recover from its trap. Published alpha.20 lacks the checked API. Its original
B5 replay used an explicitly different digit-text quantity schema, adapting
[configured port](../../examples/configured_port.panack). That historical workaround
remains recorded as evidence; it is unnecessary with the matching new toolchain.

[JSON limits](../../examples/json_limits.panack) handles error categories explicitly.
Try the UTF-8 input limit first: the JSON text containing `λ` has three Unicode
scalars but four UTF-8 bytes, including its quotes. A four-byte limit accepts it;
a three-byte limit rejects it. Decoded string limits are separate. Duplicate keys,
malformed syntax, nesting, value counts, numeric digits and exponent magnitude
also have distinct errors. An invalid options record is not malformed input.

Encoding is bounded too. `1/8` encodes exactly as `0.125`; `1/3` has no finite
JSON decimal representation and returns `NonFiniteDecimal`. Formatting it to two
places would deliberately change the represented value. See the [JSON reference](../reference/json.md)
for the full limits and error contract. The small examples demonstrate recoverable
results; they do not claim whole-process memory bounds or general-purpose schema decoding.

## Preserve exact values and make display policy explicit

[Exact prices](../../examples/exact_prices.panack) keeps one third exact while
displaying `0.33`. Multiplying the original by three still gives `1/1`. It contrasts
HalfEven and HalfAwayFromZero at a tie, and Floor for a negative value. Dynamic
precision is validated before formatting. `.dec()` is only used for the known
finite fraction one eighth; it is not a rounding operation.

For an exact finite-decimal report rather than rounded display, see the ledger's
[`decimal` helper](../../examples/tools/ledger/src/report.panack) and
[report contract](LEDGER_RECONCILIATION.md). It encodes a `json.Value.Number` and handles
encoding failure. A value such as `1/3` still has no exact finite-decimal spelling;
choose a rounding policy only when the application's contract calls for it.

[Grouped orders](../../examples/group_orders.panack) composes records, persistent
maps, optional lookup, key snapshots and exact sums. Ada's `1/10 + 2/10` displays as `0.30`;
Ian's refund reduces `3/2` to `1/1`. Names are sorted for deterministic output.
The empty input gives no customer records, and the original array stays unchanged.

On `next` after alpha.20, the example uses `lookup(name) ?? 0 / 1` when accumulating
and `keys().sort_by(@before)` for reporting. It needs the matching new toolchain.
[Map traversal and lookup](../reference/maps.md) explain snapshot order and missing
values. Published alpha.20 still requires explicit key bookkeeping and `has/get`. [Unique names](../../examples/unique_names.panack) explains the related
ordered-deduplication pattern on its own.

## Choose a unit and try a variation

The expected behaviour column describes an observable result, not just the syntax
used. The full transcripts live under `tests/functional/expected/examples/` with
the same basename. Namespace entries use `public_api.stdout` and `twin_sensors.stdout`.
The runnable checks cover the shipped inputs. **Try next** exercises are suggestions,
not a claim that every suggested edit has already been executed.

| Unit | Canonical source | Expected behaviour / boundary | Try next |
| --- | --- | --- | --- |
| B2-01 | [configured_port](../../examples/configured_port.panack) | Missing defaults, valid input succeeds, malformed input is rejected; explicit recovery is separate | Change the default and keep invalid explicit input rejected |
| B2-02 | [option_result](../../examples/option_result.panack) | Exhaustive matching distinguishes absent values and zero-divisor errors | Return a different error message without changing the successful result |
| B2-03 | [validation_policies](../../examples/validation_policies.panack) | Blank label: render, recover or preserve the exact typed error | Choose a different valid fallback; do not bypass its guard |
| B2-04 | [validated_dispatch](../../examples/validated_dispatch.panack) | Valid dispatch succeeds; empty label and reversed retry window fail | Add a boundary where first and last are equal |
| B2-05 | [json_round_trip](../../examples/json_round_trip.panack) | Escaped text and exact numeric values survive encode/parse | Add a boolean or array member, keeping object order explicit |
| B2-06 | [json_configuration](../../examples/json_configuration.panack) | Missing/null/wrong kind/domain-invalid fields have different outcomes | Add an optional field and decide its null and unknown-field policy |
| B2-07 | [json_limits](../../examples/json_limits.panack) | Byte/depth/value/digit/string/exponent bounds and encoder failures are visible | Lower one limit at a time; predict which check fails first |
| B2-08 | [exact_prices](../../examples/exact_prices.panack) | Rounding affects display only; unsupported precision is an error | Compare a negative tie under the two nearest-rounding modes |
| B2-09 | [decimal](../../examples/decimal.panack) | Large decimal arithmetic remains exact | Choose a smaller principal and calculate its expected result by hand |
| B2-10 | [strings](../../examples/strings.panack) | Scalar positions differ from encoded-byte counts | Add a multibyte scalar and predict both counts |
| B2-11 | [text_preview](../../examples/text_preview.panack) | Fit, truncation and zero-width previews have explicit results | Try an empty name and a one-scalar width |
| B2-12 | [decode_message](../../examples/decode_message.panack) | Valid UTF-8 succeeds; an incomplete sequence is rejected | Replace the valid message and retain the checked boundary |
| B2-13 | [collections_and_bytes](../../examples/collections_and_bytes.panack) | Persistent updates, absent map key, empty optional value and sorted filenames | Add an equal-sort-key case and check stable ordering |
| B2-14 | [count_votes](../../examples/count_votes.panack) | Repeated names aggregate; an unseen name is absent | Add another voter and avoid unchecked lookup of an absent name |
| B2-15 | [unique_names](../../examples/unique_names.panack) | First-seen order survives deduplication | Repeat the last name and confirm its first position stays fixed |
| B2-16 | [group_orders](../../examples/group_orders.panack) | Exact totals/refunds, sorted output, empty input and unchanged source array | Add a third customer with more than one order |
| B2-17 | [callables](../../examples/callables.panack) | Pure named callbacks compose array transformation and reduction | Replace a pure transformation without adding I/O to the callback |
| B2-18 | [generic_functions](../../examples/generic_functions.panack) | Inferred and explicit types; empty-array and Result defaults | Give an empty collection an explicit element type |
| B2-19 | [generic_methods](../../examples/generic_methods.panack) | Box mapping changes payload type while preserving the original | Map a number to a different text label |
| B2-20 | [owned_methods](../../examples/owned_methods.panack) | Receiver chooses Inventory versus Map methods; old inventories remain valid | Add another delivery and inspect every retained version |
| B2-21 | [record_updates](../../examples/record_updates.panack) | Contextual literals, field shorthand, named/default calls and record updates preserve the original | Change one field while checking the unmodified fields |
| B2-22 | [pattern_search](../../examples/pattern_search.panack) | Skip closed tickets, find the first open ticket, handle empty input and stop a bounded preview | Close every ticket and predict the mismatch path |
| B2-23 | [public_api](../../examples/namespaces/public_api/main.panack) | Consumer uses a public facade backed by a private helper | Change the helper while preserving the exported contract |
| B2-24 | [twin_sensors](../../examples/namespaces/twin_sensors/main.panack) | Qualified same-named records retain distinct module identities | Rename an import alias without merging the types |

## How the checks are run

`sh tests/language_data_examples.sh` selects these 24 units through the existing
functional runner. Each compares source and saved-bytecode output to the checked-in
transcript; it does not accept output simply because both modes agree.
`sh tests/language_guides.sh` checks that the linked port program still produces
the guide's documented output, along with the other existing complete guide examples.
Inventory mutation checks guard missing/stale/reordered registrations.

The examples deliberately demonstrate error *values*. Seeing a rejected test input
is not itself an unexpected program failure. In a real command, propagate an
unexpected failure to a nonzero exit status, as the [developer-tools guide](DEVELOPER_TOOLS.md)
and [input/resource guides](ASYNC_INPUT_AND_FILES.md) demonstrate.

See the [B2 delivery and gap record](../roadmap/records/idiomatic-b2-language-data.md)
for scope, evidence and remaining curriculum work. Whole-project verification,
website publication and general-purpose public workers are outside this batch.

## Complete ledger application

The [ledger guide](LEDGER_RECONCILIATION.md) extends these lessons with B2-25–B2-28:
exact calculation across a complete file, optional checkpoints and identity,
reconciliation independent of expected values, and reports with meaningful exit
status. The original 24-unit batch and its historical checks remain unchanged.
