# Decimal formatting

Available in the native alpha.20 toolchain used by the
[worked examples](../guides/LANGUAGE_DATA_EXAMPLES.md). No development compiler
is needed for this API.

```panack
import stdlib/format as format

pure price(value: Rat): Str {
  format.decimal(value, places: 2)
}
```

## `decimal`

```panack
pub pure decimal[T](value: T, places: DecimalPlaces, rounding: Rounding = HalfEven()): Str
```

Formats `Nat`, `Int`, `Dec` or `Rat`, including compatible guarded numeric types.
The compiler enforces this restriction at the canonical standard-library function;
`T` does not introduce general numeric constraints or implicit conversions.
`places` is required. `rounding` defaults to `format.HalfEven()`.

The result uses ASCII digits, a decimal point when `places` is nonzero, and
exactly that many fractional digits, including trailing zeros. Negative nonzero
results have a minus sign. Rounded zero has no sign. There is no grouping,
scientific notation or locale-dependent output. Formatting does not change the
input or make an inexact `.dec()` conversion valid.

| Mode | Behaviour |
| --- | --- |
| `format.HalfEven()` | Nearest; ties select the even final digit. |
| `format.HalfAwayFromZero()` | Nearest; ties go away from zero. |
| `format.TowardZero()` | Discard the fractional remainder. |
| `format.Floor()` | Round towards negative infinity. |
| `format.Ceiling()` | Round towards positive infinity. |

For two places, `1.245` becomes `1.24` under HalfEven and `1.25` under
HalfAwayFromZero. Floor formats `-0.004` as `-0.01`; HalfEven produces `0.00`.
The calculation uses exact integer arithmetic, including rational remainders.

## Precision and failures

`DecimalPlaces` is `Nat` guarded by `places <= 1000`. Literals outside this range
are rejected at compilation. Validate a dynamic precision explicitly:

```panack
pure render(value: Rat, requested: Nat): Result[Str, ValidationError] {
  places <- validate[format.DecimalPlaces](requested)
  Ok(format.decimal(value, places: places))
}
```

Import `ValidationError` from `stdlib/validation` when using this signature.
Formatting itself returns `Str`, with no recoverable formatting error. Ordinary
allocation and runtime limits still apply. The precision cap bounds fractional
digits, not the size of an arbitrary-precision integer part.

## Callable references

Generic callable references remain unsupported. A concrete pure wrapper such as
`price` above can be passed as `@price` to a `PureFn[Rat, Str]` parameter.

See the [agreed design contract](../design/DECIMAL_FORMATTING_CONTRACT.md) and
[complete executable fixture](../../tests/functional/cases/decimal_formatting/main.panack).
