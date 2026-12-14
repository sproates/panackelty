# Where typed compiler execution adds instructions

GI#789 and GI#263, 12 December 2026. The baseline is the
[flat collection VM](type-checking-after-enum-reuse.md#rebuilt-product)
at 7a7bea18. Each compiler encoding builds the same frozen source and emits
the same v9 seed. The comparison measures running the compiler, including
loading and verification. It does not measure writing v10 bytecode.

## What changed

The four uninstrumented product pairs recorded v10 minus v9 differences
of 47.113, 47.091, 47.092 and 46.739 billion retired instructions. The
median paired difference is 47.09 billion. Instruction counts are not
elapsed time. The same series measured a 13.80% difference between wall
medians on this machine.

The typed compiler executed **164,978,570 fewer VM instructions**.
V9 dispatched 1,330,257,259 bytecodes and v10 dispatched 1,165,278,689.
The difference is mostly constants (180,122,716 versus 97,627,998) and
pops (82,491,099 versus three). The two encodings have the same direct
call, return, record, variant and match counts. Typed execution spends
more native instructions on those operations.

### Estimated extra native instructions by operation

Each column compares one v10 run with a v9 run using the same sampling
seed. Units are billions of retired instructions. The first two columns
limit the influence of long samples as described below. The last two
retain them. Categories group corresponding opcodes across encodings.
Direct calls include the 23,501 typed generic calls and exclude built-ins
and calls through a value. Built-ins here are resolved OP_CALL targets.
A call includes setting up the callee frame. Its body runs on later
dispatches, and return includes frame cleanup.

| Operation | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: |
| Direct function entry | +19.15 | +19.40 | +19.15 | +19.41 |
| Record construction | +13.95 | +14.03 | +13.94 | +13.98 |
| Variant matching | +9.41 | +9.31 | +9.41 | +9.22 |
| Built-ins | +7.98 | +7.89 | +11.52 | +7.16 |
| Return | +7.46 | +7.83 | +9.90 | +8.22 |
| Variant construction | +4.24 | +4.23 | +4.20 | +4.82 |
| Constant | -6.26 | -6.19 | -6.49 | -6.05 |
| Pop | -3.12 | -3.15 | -2.98 | -3.15 |

The estimates are signed contributions. They do not partition the net
47.09 billion into percentages. Long operations make built-ins and
returns particularly sensitive to sampling. The table omits smaller
categories. Summing all sampled opcode bodies gives differences of
51.56 and 51.18 billion, or 55.08 and 51.91 billion with all samples.
This excludes loop setup outside the switch. Rare opcodes with no
samples contribute zero to the estimator. Their actual costs are unknown.

## Inside the expensive operations

Two additional instrumented builds sampled smaller sections across
complete executions. Each section includes any nested work done while
it runs. These estimates explain the larger categories above and must
not be added to them. The table reports gross v10 costs in billions.

| Section | First typed run | Second typed run |
| --- | ---: | ---: |
| Call environment creation | 10.31 | 10.36 |
| Of which parameter resolution | 3.54 | 3.56 |
| Of which result resolution | 2.65 | 2.69 |
| Frame contract and argument checks | 7.36 | 7.43 |
| Release of call environments during frame cleanup | 3.78 | 3.74 |
| Return value check | 2.16 | 2.13 |
| Resolve type for match | 4.57 | 4.52 |
| Check variant and compare name | 6.90 | 6.87 |
| Classify built-in result by name | 6.06 | 6.04 |
| Built-in argument and HTTP routing preamble | 2.13 | 2.13 |
| Resolve scalar record fields | 3.60 | 3.61 |
| Check and release scalar record fields | 3.57 | 3.56 |

The entry sections run 15,288,823 times including indirect and initial
entry. Resolution occurs for 24,367,286 parameters and 10,997,654 results
during fresh call construction. Shared environments skip that work.
Checking arguments is a separate cost even when the environment is live.
The 26,534,347 scalar record fields account for about seven billion
instructions including resolution, checking and release. The earlier
[borrowing trial](member-contract-resolution-trial.md) illustrates why a
high gross cost alone does not justify skipping or changing checks.

## Testing the built-in result estimate

The execution path tests whether a built-in needs a typed native result.
The six names are checked again at runtime even though few calls need
conversion. A separate census included verification as well as execution.
Each typed build made 25,174,232 lookups, of which 25,174,048 missed.
One matched path_to_text and 183 matched path_from_text. V9 made none.
Runtime classification alone accounted for 25,169,816 lookups. The
measured v9 cost of the surrounding branch was 0.12 / 0.14 billion.

A diagnostic change in typed_native_result_id required equal first
characters before calling strcmp. It preserved the list, order, exact
comparison and result conversion. Of 151,045,204 candidate comparisons
only 14,104 had matching initials. The isolated build passed the native
module suite. Two alternating pairs per encoding compared fresh processes
against the unmodified product. Retired instructions are in billions.
Times are seconds and peak RSS is in MiB.

| VM | Compiler | Instructions | Wall | CPU | Peak RSS |
| --- | --- | --- | --- | --- | --- |
| Product | v9 | 318.50 / 318.71 | 13.74 / 13.49 | 13.69 / 13.45 | 573.52 / 555.92 |
| Prototype | v9 | 318.32 / 318.13 | 13.81 / 13.51 | 13.41 / 13.47 | 571.20 / 556.47 |
| Product | v10 | 365.54 / 365.14 | 15.54 / 15.31 | 15.49 / 15.27 | 548.80 / 562.36 |
| Prototype | v10 | 359.88 / 359.75 | 15.31 / 15.22 | 15.20 / 15.18 | 560.61 / 564.80 |

Typed instructions fell by 5.66 / 5.39 billion. The paired v10 minus v9
instruction gap declined from 47.04 / 46.43 to 41.56 / 41.63 billion.
The direction supports the classifier estimate. Typed peak memory rose
in both pairs and v9 wall time increased slightly. Different executables
also change code layout. This is an isolated test of attribution.

## Method and cross-check

The product reference uses /usr/bin/time -l on the validated VM.
Diagnostic VMs replaced one object at a time, retaining the other VM
objects and using a renamed main with an exit reporter. The opcode,
entry-section, member-section and loop probes each ran v10, v9, v9,
v10. The first pair used seed 93829 and the reversed pair 715234.
Counts repeated exactly by format. A fifth build counted result names
in v10, v9, v10 order. All 19 counting runs and eight prototype timing
runs emitted bytecode identical to the pinned seed.

On this Mac, proc_pid_rusage with RUSAGE_INFO_V4 exposes process
retired instructions. A xorshift32 generator selected roughly one
dispatch in 4,096 or one section in 512. For a selected interval the
probe read the counter twice before the work and once after. It
subtracted the first interval from the second to allow for the cost
of reading the counter. For each opcode the mean net count was
multiplied by its actual dispatch count. Repeated opcode families were
then summed. There were 284,659 / 325,013 / 324,475 / 284,120 samples
in execution order. The two section probes also subtracted their own
measured empty bracket per selected event.

The opcode and loop sensitivity calculation assigned zero contribution
to samples where either interval reached 17,000 instructions, keeping
the full sample denominator. Counter reads alone typically cost about
6,400 instructions. This fixed diagnostic cutoff can remove genuine
expensive operations. It affected 226 / 270 / 243 / 256 opcode samples.
The section estimates used the mean of the remaining samples instead.
The all-sample calculation retains the long intervals. No complete build
was dropped. Instrumentation changes generated code and memory behaviour,
and process counters can include unrelated work in the same process.
Two seeds give a consistency check, not a confidence interval.

The separate loop probe bracketed frame and instruction fetch, the
switch and coverage handling together. It did not measure program
loading, verification, the entire loop condition or teardown. Its
estimated differences were 47.18 / 47.94 billion with the cutoff and
51.94 / 47.54 billion without. V10 saves per-dispatch overhead by
executing fewer bytecodes. The results are consistent with the measured
47.09 billion gap but do not give an exact reconciliation. In particular,
the close net result does not establish accuracy for each operation.

## Decision

The largest measured target is call setup. Revisit parameter and result
resolution together before considering changes to checking policy.
For the next narrow optimisation, validate the result-name filter with
all six names, near misses, malformed results and a layout control. Check
ordinary compiler time and memory again on the product build. The trial
does not justify changing verification or caching unchecked results.
The product remains unchanged. Performance acceptance stays open.

The [follow-up](native-results-and-function-entry.md) validates and retains the filter and the
function-entry change. Its product comparison supersedes the trial
decision above.

## Follow-up, 13 December 2026

The [updated compiler profile](compiler-profile-after-variant-matching.md) measured a 6.80% typed
wall time gap across six pairs. Direct calls remain the largest extra
instruction cost. Test bounded reuse of released call storage next.
Performance acceptance remains open.

## Local evidence

The local reports below retain operation counts and raw interval totals.
Build manifests pin the instrumented sources, objects and harnesses.

| File under /tmp | SHA-256 |
| --- | --- |
| panack-flat-final/pairs/report.json | a81cfef5b94e26def93417cb0821fa1c4e711b982616dea329d3f6216a8ffde0 |
| panack-op-cost-counts/report.json | f3f4562d78818866cc0acb8365080f8f917770974f35c937d957fcedca2b2c4e |
| panack-op-cost-counts/build.json | e805786819fcbacce7f7c14631f014b64612ed4b423472285975fe2e3378ff09 |
| panack-op-phases-counts/report.json | c1ae849ac2eb0796ea9e14ae7172da6098060f1c8d4d79df605e5732c93fec62 |
| panack-op-phases-counts/build.json | ed30eafedf83c55056fc5723ef2701f661f631a3fae13744ff847d66dbf80ef4 |
| panack-op-members-counts/report.json | fe51821f913222a5d857acb686490308894fdf746c28db1bae8e3dcd111c02ab |
| panack-op-members-counts/build.json | 1d768b5e06475b7831d3f76d8bb55b75b3cd637d5c712ab49534cceaf53273b0 |
| panack-op-native-counts/report.json | ec44af2bbc5932cb88fedb7e81e44c5ad8ea2c9d363fdee777eb94706cd2fbc2 |
| panack-op-native-counts/build.json | b3ddeef19ff80f7f511ae0919e030380e83f24b3bb366059ae81cb89fdf9f125 |
| panack-op-loop-counts/report.json | 23a51c9596f49d18261e1bc0c75c7cb2fb70b87a7bc3c3cbd8e727c83526c5c5 |
| panack-op-loop-counts/build.json | f3260ad107ed6f0fe3b658272bb0c25600926893e7d280dcc8fd924631559b92 |
| op-native/typed_native.c | 3e42d3e2dad5fa562136a6ab01dcdae7f1b1e7382b96b9b5fea94c3914c7cde5 |
| op-native/pairs/report.json | 75b285cd5be7ea58859589e5fb3276d72c8d3bf8d6867b2defceb51f6f5867d5 |
