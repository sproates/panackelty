# JSON parsing and encoding

Available in alpha.17.

```panack
import stdlib/json as json

pure read_configuration(text: Str): Result[json.Value, json.JsonError] {
  json.parse(text)
}
```

The pure module is usable in ordinary and async functions. It does not perform
I/O. Decode external bytes with `stdlib/encoding/utf8.decode` before parsing.

## `parse`

```panack
pub pure parse(source: Str, options: Options = defaults()): Result[Value, JsonError]
```

Parses exactly one JSON value, allowing JSON whitespace before and after it.
Trailing data, comments, trailing commas, unquoted keys, invalid escapes and
malformed numbers are errors. Object keys are compared after escape decoding;
duplicates are rejected. Object member order is preserved.

Strings contain Unicode scalar values. Escaped UTF-16 surrogate pairs are
combined; unpaired surrogates are rejected. Escaped control characters, including
NUL, are retained. A leading BOM is rejected. Whitespace inside strings is not
normalised.

### Values

```panack
pub enum Value {
  Null,
  Boolean(Bool),
  Number(Rat),
  String(Str),
  Array([Value]),
  Object([Member])
}

pub record Member { name: Str, value: Value }
```

Inspect variants with `match` or conditional pattern binding. An absent object
member, a member containing `Null`, and a value of the wrong kind remain distinct.
There is no implicit conversion to a record or domain type.

Numbers are exact rationals, with no binary floating-point conversion. For example,
`9007199254740993` remains that integer and `1.25e-2` becomes `1/80`. Numeric spelling
and negative-zero sign are not retained. Values produced by the parser have finite
decimal representations. Ordinary rational conversion rules still apply: `.nat()`
requires a non-negative integral value; it is not a checked domain decoder.
Encoding is described below; typed decoding remains explicit.

On the matching development toolchain after alpha.20,
[`numeric.to_nat`](numeric.md) provides checked conversion of a `Number` payload
to Nat, with distinct negative/fractional errors. Application count limits remain
a separate check; see the [stock report](../../examples/io/stock_report/README.md).

### Limits

`defaults()` returns the following explicit settings. Adjust them with a record
update, for example `json.parse(text, { ..json.defaults(), input_bytes: 65536 })`.

| Field | Default | Meaning |
| --- | ---: | --- |
| `input_bytes` | 1,048,576 | UTF-8 bytes in the whole source, including whitespace |
| `depth` | 64 | Edges from the root value; root depth is zero; maximum supported option is 128 |
| `values` | 65,536 | Total values, including containers and the root; keys are not additional values |
| `string_bytes` | 1,048,576 | Decoded UTF-8 bytes in each string or object key |
| `number_digits` | 4,096 | Mantissa digits, including integer and fractional digits |
| `exponent` | 4,096 | Absolute value of an explicitly written exponent |

Input, value and mantissa-digit limits must be positive. Zero depth, string-byte
and exponent limits are valid. Exponent digits are also bounded by the input-byte
limit; the magnitude limit is checked while accumulating them. Limits apply even
to numbers whose final value is zero. A depth of zero accepts root scalars and
empty root containers, but no child values.

Input encoding happens before its byte limit is checked. A string append can
temporarily exceed its decoded-byte limit by one scalar before returning an error.
These are parser bounds, not promises of validation before every allocation or
whole-process memory limits. Exact arithmetic costs grow with accepted numeric size.

### Errors

```panack
pub record JsonError { kind: ErrorKind, offset: Nat, detail: Str }
```

`offset` is a zero-based byte offset in the original UTF-8 source, or the input
length for an end-of-input error. `render()` produces a plain-text description.

| Kind | Cause |
| --- | --- |
| `Syntax` | Malformed JSON, trailing content or unsupported Unicode escape |
| `DuplicateKey` | Repeated decoded object key; offset points to the second opening quote |
| `InputLimit` | Source exceeds the configured byte limit |
| `NestingLimit` | A child exceeds the permitted depth |
| `ValueLimit` | Another value would exceed the total count |
| `StringLimit` | A decoded string or key exceeds its byte limit |
| `NumberLimit` | Mantissa digits or exponent magnitude exceed their limit |
| `InvalidOptions` | Invalid positive limits or a depth option above 128 |

Errors return no partial successful value. Resource checks can precede a later
syntax error. A valid JSON value can still fail application validation; keep that
separate from parsing.

See the [complete file-inspection program](../../tests/fixtures/json/inspect.panack),
[corpus policy](../../tests/fixtures/json/README.md), and
[delivery record](../roadmap/records/json-stdlib-parsing.md).

## `encode`

```panack
pub pure encode(value: Value, options: EncodeOptions = encode_defaults()): Result[Str, EncodeError]
pub record EncodeOptions { output_bytes: Nat, depth: Nat, values: Nat, number_digits: Nat }
pub record EncodeError { kind: ErrorKind, output_offset: Nat, detail: Str }
```

Produces one compact JSON value, without a newline. Object order is retained;
repeated names are errors. Quotes, backslashes and all ASCII control characters
are escaped; other Unicode scalars are retained. No output is returned on error.
For JSON Lines, encode each record successfully before writing it with a newline.

Numbers use exact plain decimal notation, without rounding or exponent spelling.
`1/8` becomes `0.125`; `1/3` returns `NonFiniteDecimal`. Zero becomes `0`.
An encoded value round-trips through `parse` when its parser limits permit it.
Typed record conversion is still explicit.

Defaults are 1,048,576 output UTF-8 bytes, depth 64, 65,536 values and 4,096
numeric digits. Depth and value counting match parsing: root depth zero,
containers count, keys do not. Depth may be 0–128; values and numeric digits
must be positive; a zero output budget is valid and rejects every value.
`number_digits` bounds both the combined canonical numerator/denominator digits
(excluding sign and slash) and the emitted integer/fraction digits (excluding
sign and decimal point). Thus `1/2` needs two digits; `1/128` needs eight emitted
digits for `0.0078125`. Output bytes also include punctuation and escapes.

Encoding returns `OutputLimit`, `NestingLimit`, `ValueLimit`, `NumberLimit`,
`NonFiniteDecimal`, `DuplicateKey` or `InvalidOptions` in the shared `ErrorKind`.
The parser never returns the encoder-only `OutputLimit` or `NonFiniteDecimal`
variants.
`output_offset` identifies the already assembled output prefix where encoding
failed, or the start of a number that could not be encoded. It is not a source
location. `render()` includes this position and the reason. Limit checks can
precede other errors; precedence between simultaneous faults is not promised.

The caller's value already exists. Rational display materialises its canonical
numerator/denominator string before checking numeric limits; those limits do not
bound that initial allocation. Subsequent numeric reconstruction and expansion
are bounded. The output builder bounds retained output, not whole-process memory
or input construction. Exact arithmetic costs depend on accepted numeric size.
