# Native-oracle runner diagnosis, 26 December 2026

The bounded investigation found no useful whole-run saving from enabling the
existing compiler cache for the nested runner. Keep the current implementation.
The follow-up inspection of three CLI groups also found no worthwhile narrow
preparation change. Stop this investigation and reassess the next scheduled
nightly profile after the merged HTML improvements. GI#106 remains open.

## Scope and method

The source baseline is `791ea55bec79b3a1eae9cb57e441336692ff5c8d`, the merge of
PR #980. Only `sh tests/native_oracle_contracts.sh runner` ran. This selects the
nested runner smoke contract, not the full native-oracle suite or full validation.
The existing stage-two compiler passed bytecode verification before use.

A temporary observer in `tests/runner/main.panack` timed the two process-launch
helpers with the standard-library clock. It retained each command's arguments,
environment, streams, timeouts, output bounds and process result. Both runs used
the same observer. Each produced 540 named observations and the identical golden
report of 646 assertions: 56 positive fixtures, 46 examples and 103 failure
fixtures. The sorted observation labels also matched exactly.

The candidate added only `PANACKELTY_COMPILE_CACHE_DIR`, pointing at a fresh
disposable directory. This affects nested public CLI calls; it does not enable
the flag for the oracle script's direct VM compilation. The directory was removed
after the run. No assertions or their results were cached. The observer was then
removed and the runner restored byte-for-byte to the baseline source.

Both invocations set `PANACKELTY_STDLIB_PATH` to `src/stdlib` and
`PANACK_TEST_COMPILER` to `build/bootstrap/stage2/compiler.bc`, using absolute
paths. `PANACK_CHECK_RUNNER_REPORT` captured each fresh successful report.
The oracle script clears report-reuse inputs before executing the selected case.
An earlier launch without the stdlib root failed before execution and is excluded.

## Local results

| Measurement | Baseline | Disposable cache |
| --- | ---: | ---: |
| Elapsed seconds | 178.19 | 179.86 |
| User CPU seconds | 143.90 | 134.66 |
| System CPU seconds | 17.44 | 28.06 |
| Combined CPU seconds | 161.34 | 162.72 |
| Observed subprocess seconds | 175.815 | 177.235 |
| Observations | 540 | 540 |
| Exact assertion report | Pass | Pass |

The candidate is 1.67 seconds slower in this single local pair. That small
difference does not establish a stable regression, but provides no evidence for
adopting the change. Lower user CPU is offset by higher system CPU.

| Command category | Count | Baseline seconds | Cache seconds |
| --- | ---: | ---: | ---: |
| Positive fixture source execution | 56 | 75.688 | 81.736 |
| Positive fixture compilation | 56 | 13.134 | 4.957 |
| Positive fixture saved execution | 56 | 43.426 | 46.555 |
| Example source execution | 46 | 7.173 | 8.850 |
| Example compilation | 46 | 6.654 | 2.707 |
| Example saved execution | 46 | 1.408 | 1.340 |
| Failure check | 103 | 12.540 | 13.819 |
| Failure compilation | 103 | 12.574 | 13.737 |
| Failure disassembly | 14 | 1.589 | 1.569 |
| Failure execution | 14 | 1.629 | 1.965 |

Explicit positive/example compilation falls from 19.788 to 7.664 seconds, but
other categories consume the saving. The unobserved remainder is about 2.4 and
2.6 seconds, including outer preparation, discovery, reporting and observer
overhead. It is not a measurement of instrumentation overhead alone.

## Where the remaining time goes

Source and saved execution of `cli_commands`, `cli_explanations` and
`cli_explanations_proofs` together account for 81.908 seconds in the baseline.
These programs themselves invoke the compiler repeatedly. Calling this
"execution time" does not imply compilation is unimportant. The proof fixtures
deliberately mutate source/library inputs between commands and check their
different results; a broad cache does not make these identical work.

The `compiler_skeleton` source case accounts for another 19.451 seconds. Its
explicit compile path already uses the checked stage-two compiler, whereas its
source path exercises compilation. Replacing that source path with the saved
artifact would remove independent evidence.

The complete check already reuses the successful nested runner report in the
later functional smoke test. Adding that reuse again is not an available saving.
Likewise, source/saved and compiler/native oracle coverage must remain distinct.

## Follow-up: three CLI groups

The accepted follow-up ran each complete selected fixture through
`./bin/panack run tests/runner/main.panack --case NAME`, with the same stdlib root
and prepared compiler. These runs used unchanged source, without observers or
a disposable cache. Each passed source execution, compilation, saved execution
and the selected-fixture count against its existing golden output.

| Complete selected group | Elapsed seconds | User CPU | System CPU |
| --- | ---: | ---: | ---: |
| `cli_commands` | 21.83 | 15.58 | 7.34 |
| `cli_explanations` | 27.45 | 22.38 | 1.55 |
| `cli_explanations_proofs` | 40.12 | 33.88 | 1.90 |
| Sequential total | 89.40 | 71.84 | 10.79 |

This total includes each selected runner's own compilation, preparation and
reporting, so it is not directly comparable with the earlier 81.908 seconds of
observed source/saved child calls alone.

The explanation helper already invokes the selected stage-two compiler directly.
Many fixtures rewrite source and library files between invocations, then inspect
different semantic decisions and diagnostics. Those inputs cannot be treated as
unchanged preparation. No safe, useful shared-preparation candidate was found.

One apparent inefficiency was the helper's substring search: it continues
scanning after finding the fragment. A temporary observer around the existing
proof helper separated subprocess time from output matching, without changing
commands, limits or assertions. A single complete source-mode proof run passed
its byte-exact golden output in 18.66 seconds. Its 162 calls spent 15.023509
seconds in subprocesses and just 0.117587 seconds decoding and checking output.
Even eliminating that matching work entirely would save less than 0.12 seconds
in this run. An early-return optimisation was therefore not pursued.

A small startup comparison used 20 direct stage-two compiler invocations per
command: `--help` took 0.56 seconds, while `check` of the existing hello-world
fixture took 1.50 seconds. The observed averages are 28 and 75 milliseconds.
Help is a proxy for launch, bytecode loading and minimal dispatch, not an isolated
measurement of VM loading. It cannot be subtracted from every explanation call
to claim an exact compiler-phase breakdown. An initial `--version` probe was
unsupported by the raw compiler and is excluded from this comparison.

The observer and unused temporary boundary probe were removed. All product and
test source again match the baseline exactly. No fixture, assertion, expected
output, timeout or independent source/saved execution was changed.

## Decision and acceptance limits

Stop this bounded path without a code change. A persistent compiler service or
new scheduling inside the runner would be a larger design change, not proven
preparation reuse, and is outside this batch. Do not launch full validation just
to obtain a new timing total. Use the next scheduled nightly profile to assess
the merged HTML savings and select the next substantial remaining cost.

The earlier hosted nested-runner observations were 263 seconds on Linux and
273 seconds on macOS. They use a different environment and revision, so the
178.19-second local result is not a measured speedup over either. This is one
local comparison, with no hosted performance or whole-validation acceptance
claim. The target remains subject to the owner's GI#106 acceptance.

The retained report SHA-256 is
`7e28ed8d9ae94fc3d6e8bb149d3e95074b85f4284de04a02822702df8380e8a3`.
The removed observer patch SHA-256 is
`9d8433c0778ab917eb486d5a54439d592e2d32d6e18e1ca13653571c706ae5b9`.
Local raw observations and the patch were retained outside the checkout for
follow-up. They are diagnostic evidence, not new repository tooling.

This delivery contains informational documentation only. Documentation/link
checks apply; no full verification or additional hosted run is required for the
restored, unchanged code. There is no website impact because public behaviour,
installation and release claims are unchanged.
