# Checked numeric conversion: GAP-006

GI#310, 1 January 2027. The independent stock-report replay needed JSON numbers
to become whole-number counts safely. It changed the input schema to digit text
because the partial `Rat.nat()` operation traps for negative or fractional values.
This batch removes that compromise for numeric quantity inputs.

## Selected API

```panack
import stdlib/numeric as numeric

// Public signature:
// pure to_nat(value: Rat): Result[Nat,NatConversionError]
quantity <- numeric.to_nat(number) or problem { return Error(problem.render()) }
```

`numeric.NatConversionError` has two variants, `Negative` and `Fractional`, and a
pure `render(): Str` method. Negative takes precedence when both conditions hold.
Zero, positive integral ratios and integral decimal/exponent JSON numbers succeed.
Rat values are already reduced, so the implementation checks their exact
representation; it does not parse displayed text, truncate or round.

Nat has arbitrary precision, so there is no machine-width overflow error. A large
integer can convert successfully and still exceed an application's quantity limit.
That limit remains a separate domain check. Wrong JSON variants remain schema
errors before conversion. Allocation failure is not relabelled as bad user input.

The public function follows the checked standard-library boundary used by UTF-8
`decode`: an imported namespace, a pure function and a structured error. It avoids
adding another global core error type or changing the existing `.nat()` spelling.
`Option[Nat]` was not selected because it would discard the reason for refusal.
An error string alone would prevent callers matching the reasons reliably.

This settles **Rat to Nat**, the conversion actually needed by GAP-006. It does
not add checked text parsing, signed integer conversion, finite-decimal conversion
or rounding. The existing partial `.nat()`/`.dec()` contracts remain unchanged.
The first non-alpha release classification is still an owner decision.

## Implementation boundary

The public wrapper checks negativity, asks a private pure native predicate whether
the reduced denominator is one, then invokes the existing exact `.nat()` operation.
The immutable rational cannot change between the predicate and conversion.
The predicate reads the canonical denominator; it performs no division, formatting
or unbounded search. The successful conversion retains existing big-integer costs.

The native declaration admits only `stdlib/numeric.to_nat`, with a fixed Rat→Bool
contract. The typed compiler and VM use their explicit native approval tables;
the declaration does not grant arbitrary native access. The generated registry,
compiler seed and focused native/checker evidence accompany the change.
Bytecode remains version 10. Old runtimes do not gain this primitive merely by
receiving new library source, so use a matching compiler, VM and standard library.
The stable published installation is not replaced with a development build.

## Acceptance

Focused checks cover success, zero, normalised/integral decimal and exponent input,
negative and fractional values, precedence, large integers, error matching/rendering,
application range limits and JSON wrong-kind failures. The stock example uses
numeric quantities and preserves its exact `0.7375 GBP` report from source and
saved bytecode. Privacy/type rejection and existing rational behaviour are checked
alongside the native registry and refreshed compiler fixed point. No full project
verification or release publication is part of this batch.

The compiler refresh produced identical stages 2, 3 and 4:
`2714d053a3d845a21ebc295fe8f6b1cd3707beb6d1cbdf81ca9361e0eff8a640`.
The standard-library conformance artifact also matched between stages and ran
successfully. Hosted focused checks compare current compiler source with the
accepted seed once, verify its checksum and run the changed numeric contracts;
they do not repeat the whole bootstrap or project verification programme.

`tests/checked_numeric.sh` selects native type defence, 807 shared native-contract
assertions, source/saved conversion cases, an independent integer-remainder oracle
for 180 small ratios, private-call/type/arity rejection, unchanged partial traps
and retained rational behaviour. The stock fixture checks exact output and numeric,
wrong-kind and domain-limit failures. `checked_numeric` is also registered in the
ordinary functional runner; the native predicate runs in the ordinary native
module suite. The focused manual profile uses `application=numeric` on Linux/macOS.
This is implementation acceptance, not a new independent or human usability replay.
