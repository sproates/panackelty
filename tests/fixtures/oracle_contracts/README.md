# Fixed independent oracle expectations

Captured from the tests at `8337aac`, before retiring their live Python oracle.
`inventory.json` records exact counts, source paths and SHA-256 digests. These are
reviewed fixtures, never regenerated during validation. Runtime tests do not use
Python; the captured data retains the independence of its original calculation.

- `integer.stdin/stdout`: Random seed `0x50414E`; boundaries 0, 1, 10^9−1,
  10^9, 10^9+1, 10^18−1, 10^18, 2^64−1, 10^81−1, 10^81; Cartesian pairs with
  (++), (−+), (+−), (−−) signs plus 60 pairs sampled from [−10^100,10^100) and
  [−10^50,10^50). Each row is mode/op/a/exponent/b/exponent. Operations 0–3
  are add, subtract, multiply, truncating division; zero divisors are excluded.
  Results use independent Python integer arithmetic; quotient truncates toward
  zero and remainder is a−quotient×b. All 1,800 rows are checked exactly.
- `decimal.stdin/stdout`: Seed `0xDEC`; original 24 boundary coefficient/exponent
  cases plus 80 random pairs with coefficients in [−10^24,10^24), exponents in
  [−40,40). For each: add/subtract/multiply/compare (op 5). Six extra divisions
  use divisors 2, 5, 8, 125, 2^30, 5^20. All 422 results come from exact Fraction
  arithmetic. Finite fractions are rendered independently by factoring the
  denominator into powers of 2 and 5. Native output is compared after string-only
  removal of insignificant zeros; no awk numeric arithmetic touches the digits.
- `rational.panack/stdout`: Seed 812; 24 original pairs, a in [−10^25,10^25],
  b,d in [1,10^12], c in [1,10^25], four operations each. Fraction gives the
  exact reduced numerator/denominator for all 96 expectations.
- `builtin.names/stdout`: All 84 stage-0 builtin names, arities and purity flags.
  The native C lookup must also find a non-null handler for each name.
- `driver-*.hex`, `stdlib.hex`, `euler001.hex`: The original stage-0 bytes
  were replaced on 2026-12-14 for the switch to v10. The public launcher at
  81549756 and the new direct compiler agreed on every byte. Native verification
  passed for all five files. Each program produced the same output as its saved
  v9 predecessor and the independent stdout fixture. Source paths and current
  digests are listed in the inventory.
  The stdlib fixture was extended on 2026-09-29 using that unmodified historical
  compiler outside the repository, against the updated library. The reviewed
  disassembly adds only `array_sort_by` and `text_ends_with`; all existing function
  blocks are unchanged. Its bytes also match the native seed compiler. This
  one-time fixture provenance adds no interpreter dependency to validation.
  On 2026-09-30, the core-method migration removed precisely the twelve
  superseded array/text blocks from this fixture. The reviewed disassembly
  changes only three main call targets (`text_length`/`text_slice`/`text_reverse`
  to `len`/`slice`/`reverse`); all other function blocks and expected stdout are
  unchanged. The new native bytes were accepted only after this constrained
  comparison with the previous independent fixture; the inventory records its
  digest and transformation provenance.
  Native compilation must reproduce them exactly. Direct compiler integration
  also compares the driver and public command for all three module graphs.
  On 2026-10-09, the coordinated namespace/API migration required two reviewed
  artifact updates. The logical-driver listing changes only the internal
  identities of `answer` and `feature` and the corresponding call targets;
  `main` and its instructions are unchanged. The stdlib listing now reflects
  module-qualified program-local functions and the explicitly selected and
  re-exported APIs. Its public behavior still matches the independent expected
  stdout. Both artifacts were produced by the refreshed v9 seed only after the
  prescribed stage-2/3/4 compiler and standard-library fixed-point checks
  passed; `inventory.json` records the new digests and review rationale.
  Once every loaded core body became identity-checked, readiness routing also
  selected identity emission for fully checked ordinary projects. The reviewed
  `driver-basic` change internalizes `answer` and retargets its single call;
  `euler001` internalizes `divisible` and `sum_below` and retargets their calls.
  The independent old artifacts match the prior seed byte-for-byte, and the
  old/new disassemblies differ only in those function identities and call
  targets (plus identity-emitter function ordering for Euler). Both old and new
  artifacts run to identical stdout (`42` and `233168` respectively). The
  fixture bytes and digests were updated only after this source/disassembly and
  runtime comparison.
  The relative-import contract was then migrated from an implicit global
  import to an explicit namespace. Its old captured bytecode and the new
  namespace-qualified source both run to `42`; their reviewed disassemblies
  differ only in the imported `answer` identity and the matching `main` call
  target (`answer` to `$module1_answer`). The new artifact matches the
  equivalent independently reviewed driver-basic artifact.
- `codec-disassembly.stdout`: Original stage-0 emitter listing for the codec
  disassembly source. The self-hosted decoder must match it exactly.

To change a fixture, independently establish the correct result, review its
source/bytecode semantics, update its digest and the retirement inventory, then
run the ordinary and instrumented native contracts. Do not refresh expected
values from the native output merely to resolve a mismatch. The original test
algorithms remain available in Git at the recorded commit.

See `tests/ORACLE_REPLACEMENT.md` for the full ownership and retirement audit.

On 2026-10-23, P02 adds only the `stdlib/bytes.slice` wrapper to the stdlib
artifact: three parameter loads, the existing `http_bytes_slice` ABI call, and
return. Comparison of old/new disassembly leaves every previous function and
instruction unchanged. Both artifacts match the unchanged independent stdout.
The inventory records this constrained transformation; validation still compares
complete artifact bytes.

The isolated-process prerequisite extends `stdlib.hex` with the new public
`process.run_isolated` wrapper. Before refreshing this expectation, disassembly
comparison established that the only added function loads its seven arguments,
calls `process_run_isolated` with arity seven, and returns. Existing function
instructions and the independently fixed stdout remain unchanged. Compiler and
stdlib stage 2/3/4 fixed points also match. This is an explicit reviewed oracle
update, not automatic regeneration during tests.

On 2026-11-21, canonical time.sleep gains the typed SleepError adapter. After
normalizing imported-module indices, all 47 unaffected blocks (including main)
are identical. Only time.sleep adds result conversion; new blocks are the error
renderer, converter and existing Duration.as_nanoseconds method. Both artifacts
produce identical stdout, and the compiler candidate equals the saved seed.
The inventory records this reviewed change; native validation never refreshes it.

On 2026-11-21, filesystem domain errors add two blocks (conversion and rendering).
After accounting for the inserted module and qualified SleepError declarations,
38 of the previous 51 function blocks are identical. Twelve filesystem wrappers
add operation context and result conversion; main selects native.code in its
error arm. Old/new successful stdout is identical. The nominal-identity fix
prevents filesystem error constructors replacing SleepError constructors. The
inventory records the reviewed transformation; tests do not regenerate it.
