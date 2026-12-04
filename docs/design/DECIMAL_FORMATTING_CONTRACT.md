# Decimal formatting contract

Agreed design, 3 December 2026. This is an informational implementation contract,
not a released API. The owner agreed the behaviour below after completion of
ER01–ER14. The [implementation record](../roadmap/records/decimal-formatting-implementation.md)
tracks development and outstanding acceptance. Release allocation is alpha.17. This separate workstream does
not reopen or enlarge the completed syntax programme's 100-point denominator.

The [decision history](https://github.com/sproates/panackelty/blob/d9ec8ebe87107c5071d89022e656791df80562c5/docs/design/LANGUAGE_ERGONOMICS_DISCUSSION.md) records the earlier
formatting direction. This contract settles its API shape, precision, rounding
and textual output. Code blocks are design sketches, not compiled fixtures.

The owner authorised hosted checks and publication in
[PR #785](https://github.com/sproates/panackelty/pull/785). Its accepted merge records
the contract; it does not implement the API or assign a release.

## Public surface

The module is `stdlib/format`, conventionally imported as `format`. Its pure
`decimal` operation returns `Str` and accepts a value of any of the four existing
numeric types: Nat, Int, Dec or Rat. `places` is required. `rounding` defaults to
`HalfEven()`. Use the same ordinary function independently or inside interpolation:

```text
import stdlib/format as format

seconds = now.difference(started).as_seconds()
text = format.decimal(seconds, places: 2)
response.send("Uptime: ${format.decimal(seconds, places: 2)} seconds")
```

The public precision and rounding types are:

```text
pub type DecimalPlaces = Nat where places => places <= 1000

pub enum Rounding {
  HalfEven,
  HalfAwayFromZero,
  TowardZero,
  Floor,
  Ceiling
}
```

The callable contract has three parameters, in this order:

| Parameter | Contract |
| --- | --- |
| `value` | One of Nat, Int, Dec or Rat, including compatible guarded values |
| `places` | DecimalPlaces; required |
| `rounding` | Rounding; default HalfEven() |
| Result | Str; pure, with no ordinary recoverable formatting error |

This table does not introduce a source type named Number, a union-type spelling,
function overloads or constrained numeric generics. The earlier Rat-only signature
sketch is superseded by the accepted four-type public operation. Ordinary named
arguments, positional argument order and pure default evaluation still apply.

Use narrowly scoped compiler support for this standard-library operation. The
implementation must identify its canonical declaration, not special-case any
function or local binding merely named `decimal`. Qualified imports, aliases and
selective imports must refer to that same operation. User functions keep their
ordinary declared signatures. No implicit numeric assignment or call conversion
is added. Guarded numeric input keeps its existing domain type outside formatting.

First-class references need a feasibility check against the existing callable
model. Any supported reference must retain sound input-type checking; do not invent
an unconstrained generic escape or silently accept nonnumeric arguments. This
contract selects direct calls and interpolation use, not a general polymorphic
callable extension. Record any limitation before implementation acceptance.

## Precision and validation

`places` is the count of fractional digits, inclusively from 0 to 1000. It is not
significant figures. The existing guarded-type mechanism proves valid literals
and compatible guard facts statically; it does not silently validate a runtime
Nat or clamp an invalid precision.

```text
format.decimal(seconds, places: 2)     // Valid literal
format.decimal(seconds, places: 1001)  // Static guard rejection
```

Dynamic values are validated explicitly through the existing ValidationError
contract. In a function returning a compatible Result, ordinary propagation is:

```text
places <- validate[format.DecimalPlaces](requested_places)
text = format.decimal(seconds, places: places)
```

Here requested_places has type Nat. Signed, decimal or textual input must first
follow its own explicit conversion/parsing policy; this API does not add one.
An invalid literal is a compilation error. An unproven dynamic Nat cannot be
passed directly. Runtime validation of 1001 returns the existing typed validation
error, rather than introducing a new FormatError type. The formatter takes the
validated precision and returns Str directly.

The 1000-place limit bounds requested fractional precision only. Arbitrary-precision
numbers can have arbitrarily large integer parts. There is no total output-size
or constant-cost guarantee, and no automatic scientific-notation fallback.
Ordinary runtime allocation and execution limits apply. Resource exhaustion does
not become a new recoverable formatting Result. Verifier/runtime safety for
untrusted bytecode remains required independently of source guard proofs.

## Exact rounding

Formatting starts from the exact input value. It must not pass through binary
floating point, a bounded machine integer, an already rounded decimal or an
intermediate display string that loses information. Rounding affects only the
returned text; the source value is unchanged. Rational `.dec()` keeps its existing
exact-finite conversion contract, including rejection of non-terminating decimals.

Conceptually choose an integer coefficient for value multiplied by 10^places,
according to the selected mode, then insert the decimal point. This specifies
results, not a required allocation strategy or implementation algorithm.

| Mode | Rule |
| --- | --- |
| HalfEven() | Nearest coefficient; exact halfway ties choose the even coefficient. Default. |
| HalfAwayFromZero() | Nearest coefficient; exact halfway ties choose the coefficient farther from zero. |
| TowardZero() | Discard excess fractional digits in either sign. |
| Floor() | Choose the coefficient toward negative infinity. |
| Ceiling() | Choose the coefficient toward positive infinity. |

Tie decisions use the exact remainder, including for rational inputs. Floor and
Ceiling are not synonyms for truncation on negative values. If the rounded result
is zero, omit its minus sign under every mode. This does not discard a negative
sign from a nonzero result: Floor(-0.004, two places) is `"-0.01"`.

## Textual output

- Use ASCII decimal digits, `.` as the separator and `-` only for negative nonzero output.
- Do not emit grouping separators, whitespace, a leading `+` or scientific notation.
- At zero places, emit an integer with no decimal point.
- At positive places, emit exactly that many fractional digits, including trailing zeros.
- Values with magnitude below one have an integer digit `0` before the decimal point.
- Output is independent of locale and environment settings.

| Exact value | Places | Mode | Output |
| --- | ---: | --- | --- |
| 42 (Nat) | 2 | default | `"42.00"` |
| -42 (Int) | 2 | default | `"-42.00"` |
| 2.5 (Dec) | 2 | default | `"2.50"` |
| 1/3 (Rat) | 2 | default | `"0.33"` |
| 2/3 (Rat) | 2 | default | `"0.67"` |
| 1.245 | 2 | HalfEven | `"1.24"` |
| 1.255 | 2 | HalfEven | `"1.26"` |
| -1.245 | 2 | HalfEven | `"-1.24"` |
| -1.255 | 2 | HalfEven | `"-1.26"` |
| 1.245 | 2 | HalfAwayFromZero | `"1.25"` |
| -1.245 | 2 | HalfAwayFromZero | `"-1.25"` |
| -1.239 | 2 | TowardZero | `"-1.23"` |
| -1.239 | 2 | Floor | `"-1.24"` |
| -1.239 | 2 | Ceiling | `"-1.23"` |
| 9.995 | 2 | HalfEven | `"10.00"` |
| -0.004 | 2 | HalfEven | `"0.00"` |
| -0.005 | 2 | HalfEven | `"0.00"` |
| -0.005 | 2 | HalfAwayFromZero | `"-0.01"` |
| 1234.5 | 0 | HalfEven | `"1234"` |
| 1235.5 | 0 | HalfEven | `"1236"` |

Mode names without parentheses in the table are descriptive shorthand. Calls use
constructors, for example `rounding: format.Floor()`.

## Acceptance matrix

These are the agreed acceptance requirements. The
[implementation record](../roadmap/records/decimal-formatting-implementation.md)
records local results and outstanding hosted integration; this table alone is not evidence.

| ID | Acceptance |
| --- | --- |
| DF01 | All four numeric inputs and compatible guarded inputs produce exact expected output. Reject Bool, Str, Option, Result, records and unconstrained generic input. Verify no new implicit conversions elsewhere. |
| DF02 | Precision literals 0 and 1000 are accepted; 1001 and negative precision are rejected. Unproven Nat is rejected; explicit dynamic validation succeeds at both bounds and fails at 1001 with ValidationError. Compatible existing guard facts remain usable. |
| DF03 | Exercise all five rounding modes for positive and negative values, below/above halfway and exact ties with both even/odd retained coefficients. Include carry across a decimal/integer boundary and exact values requiring no rounding. |
| DF04 | Verify zero and near-zero rendering under every mode, exactly places fractional digits, places=0, trailing zeros and locale-independent output without grouping, padding or exponent notation. |
| DF05 | Test exact rational repeating decimals and Dec ties, plus integers beyond fixed-width and binary-float exactness. At 1000 places, 1/8 gives `0.125` followed by 997 zeros. No silent clamping, narrowing or intermediate float conversion. |
| DF06 | Confirm purity, unchanged input values, and unchanged exact `.dec()` behaviour. Valid formatting returns Str directly; invalid dynamic precision is handled explicitly before the call. |
| DF07 | Verify canonical identity through aliases/selective imports and ordinary shadowing. Test named/positional arguments, default/explicit rounding and evaluation once in written order, including interpolation. Reject missing, duplicated, unknown and wrongly typed arguments. Record and test the callable-reference boundary. |
| DF08 | Run complete programs through source execution and saved bytecode with identical transcripts and rejection diagnostics. Exercise use in the HTTP uptime text without changing request counts, 503 handling or startup/listen failure policies. |
| DF09 | Cover the affected compiler, bootstrap, bytecode verifier and runtime boundaries. Reuse existing exact numeric and native-contract facilities; retain malformed-bytecode and resource-failure safety. Measure representative large input/precision cases and document cost without inventing a new budget. |

Implement as a coherent batch once authorised. During development use focused
checks, then refresh the seed and run applicable full local/hosted validation after
product changes settle. Update the supported-language/API references with actual
availability only when implemented. The design document alone adds no API.

## Separate work and publication

General overloading, numeric traits, locale-aware formatting, grouping, padding,
alignment, scientific notation, significant figures, parsing and rounded numeric
conversion are outside this contract. This work does not introduce finally,
automatic cleanup, exceptions or a formatting mini-language inside strings.

Alpha.17 is the release containing this implementation. Website documentation
belongs to that release and must cover the whole ER01–ER14 ergonomics programme
as well as this separate numeric-to-text API, not only interpolation examples.
The supporting toolchain must be published before the live website is updated. The maintainer must separately review any proposed
change to the published HTTP State article, including its rendered preview.
This record neither changes nor authorises publication of articles or website pages.
