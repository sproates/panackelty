# Checked numeric conversion

Available on `next`, after alpha.20. Use a matching compiler, VM and standard
library; copying this module into a published alpha.20 installation is insufficient.

```panack
import stdlib/numeric as numeric

pure quantity(value: Rat): Result[Nat,Str] {
  count <- numeric.to_nat(value) or problem { return Error(problem.render()) }
  if count > 9999 { return Error("Quantity must be at most 9999") }
  Ok(count)
}
```

## `to_nat`

```panack
pub pure to_nat(value: Rat): Result[Nat,NatConversionError]
```

Returns the exact natural number when the input is integral and nonnegative.
Zero succeeds. Reduced equivalent ratios behave identically: `6/2` becomes `3`.
Integral JSON decimals and exponents also succeed after parsing, because JSON
numbers are exact Rat values. This function does not parse text or accept a
`json.Value` directly; match its `Number` variant first.

No rounding or truncation occurs. Nat has arbitrary precision, so there is no
fixed-width overflow error. Check application-specific size/count limits after
conversion. Ordinary allocation/runtime failures remain runtime failures.

## `NatConversionError`

| Variant | Condition |
| --- | --- |
| `Negative` | Input is less than zero, including a negative fraction |
| `Fractional` | Input is nonnegative but not integral |

Match `numeric.NatConversionError.Negative()` or
`numeric.NatConversionError.Fractional()` when the reasons need different
handling. `problem.render()` returns a readable message. Do not parse that text
to identify the variant.

| Input Rat | Result |
| --- | --- |
| `0/1` | `Ok(0)` |
| `3/1`, `6/2` | `Ok(3)` |
| `3/2` | `Error(Fractional())` |
| `-3/1`, `-3/2` | `Error(Negative())` |

The existing `.nat()` operation still traps on invalid input. `.dec()` is still
a partial exact finite-decimal conversion. Neither operation changes meaning;
checked signed-integer and decimal conversions are outside this API.

See the [stock-report replay](../../examples/io/stock_report/README.md) for bounded
JSON input, numeric quantities, exact prices and handled failures in a complete CLI.
