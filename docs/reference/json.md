# JSON parsing

Development API on `next`; not allocated to a published release.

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
JSON encoding and typed decoding are not provided by this first module.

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
