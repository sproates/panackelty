# Where typed compilation spends CPU cycles

GI#789 and GI#263, 13 December 2026. The [storage trial](typed-call-storage-trial.md)
saved instructions with little change in elapsed time. This comparison
uses CPU cycles, instructions and independent stack samples to choose
the next experiment. It makes no product change.

## Whole builds

The unmodified VM at 2c3174a4 ran six pairs in alternating order.
Each fresh process compiled the same frozen compiler source into the
reference v9 seed. The encoding of the compiler being run was the only
change within each pair. The measurements include loading and verification.
No warmup, cache, timing exclusion or replacement was used.

| Measurement | v9 | v10 | Paired median change | Changes by round |
| --- | ---: | ---: | ---: | --- |
| Wall (s) | 13.840 | 14.815 | 0.915 | 0.890 / 0.720 / 1.320 / 0.940 / 0.780 / 0.970 |
| CPU (s) | 13.425 | 14.525 | 1.045 | 1.070 / 0.860 / 1.350 / 1.060 / 0.840 / 1.030 |
| Peak RSS (MiB) | 560.648 | 558.195 | -4.156 | -3.875 / 20.234 / -4.516 / 1.750 / -19.859 / -4.438 |
| Instructions (billions) | 318.711 | 350.424 | 31.939 | 32.048 / 31.831 / 32.190 / 31.240 / 32.149 / 31.400 |
| Cycles (billions) | 59.107 | 63.866 | 4.741 | 4.880 / 4.205 / 5.521 / 5.164 / 3.226 / 4.602 |

The typed wall median was 7.04% higher. All six typed builds took longer
and used more cycles. The median paired increase was 4.741 billion cycles.
The desktop was under uncontrolled load. These measurements apply to
this compiler workload and do not measure emitting v10 bytecode.

## Differences by operation

Each cell gives the two sampling pairs in billions. The first
column measures extra native instructions. All subsequent columns measure
extra CPU cycles. Positive values mean more work for v10. The main cycle
estimate uses both adjacent intervals to estimate counter overhead.
The last four columns show sensitivity to the choice of control interval
and cutoff. The sum includes omitted opcodes.

| Region | Instructions | Cycles | Before only | After only | Wider cutoffs | All samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Direct call | 18.09 / 18.44 | 3.32 / 3.49 | 3.54 / 3.73 | 3.10 / 3.25 | 3.16 / 3.59 | 3.07 / 3.84 |
| Record construction | 14.17 / 14.09 | 2.55 / 2.59 | 2.66 / 2.76 | 2.43 / 2.43 | 2.29 / 2.22 | 2.62 / 2.26 |
| Return | 7.49 / 7.97 | 1.92 / 2.17 | 2.20 / 2.54 | 1.64 / 1.80 | 1.86 / 2.01 | 2.55 / 2.13 |
| Load | -0.02 / 0.00 | 1.98 / 1.70 | 3.08 / 2.75 | 0.88 / 0.66 | 3.17 / 1.15 | 2.59 / 1.06 |
| Store | 0.61 / 0.62 | 1.80 / 1.30 | 3.32 / 2.00 | 0.28 / 0.59 | 1.75 / 0.52 | 1.51 / 0.42 |
| Variant construction | 4.24 / 4.38 | 1.00 / 0.88 | 1.05 / 0.91 | 0.95 / 0.85 | 0.74 / 0.90 | 0.86 / 0.95 |
| Pop | -3.48 / -3.49 | -3.49 / -3.71 | -3.97 / -4.38 | -3.01 / -3.04 | -3.34 / -4.13 | -3.22 / -3.99 |
| Constant | -6.56 / -6.55 | -4.97 / -4.32 | -6.23 / -4.49 | -3.70 / -4.15 | -5.41 / -4.55 | -5.72 / -4.67 |
| Sum | 37.31 / 37.96 | 6.51 / 4.54 | 7.23 / 4.58 | 5.78 / 4.50 | 7.54 / 2.40 | 9.18 / 4.03 |

Calls and record construction consistently cost more across the controls.
Returns show a smaller increase. The load and store estimates
depend heavily on which control interval is used. The lower cost of
constants and pops reflects fewer dispatches in v10. Gross costs overlap
with savings elsewhere and cannot be interpreted as shares of the net gap.

## Checks on the measurement

| Region | Instructions | Cycles | Before only | After only | Wider cutoffs | All samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dispatch loop | 33.07 / 34.73 | -5.31 / 3.90 | -5.94 / 5.94 | -4.68 / 1.86 | -7.63 / 3.78 | -6.21 / 1.52 |

An independent probe around dispatch, including fetch and coverage handling,
reproduced the direction of the instruction gap. Its cycle estimates changed
sign. The sum of the opcode estimates also varies considerably. Neither
measurement can reliably reconstruct the whole-build cycle difference.
Even a few cycles of systematic error per operation matter across
1,165,278,689 typed and 1,330,257,259 ordinary dispatches.

## Sections of typed execution

These are gross costs for v10, including nested operations. The two tables
come from separate binaries. They overlap each other and the opcode
measurements. Negative gross estimates indicate that the overhead
correction exceeds the observed signal. Do not use those values or
add the sections together to estimate savings.

| Region | Instructions | Cycles | Before only | After only | Wider cutoffs | All samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Call creation | 9.30 / 9.23 | 1.91 / 1.97 | 1.72 / 1.90 | 2.11 / 2.04 | 1.95 / 1.99 | 1.93 / 2.02 |
| Contract and arguments | 7.32 / 7.40 | 1.37 / 1.42 | 1.16 / 1.28 | 1.57 / 1.56 | 1.41 / 1.41 | 1.41 / 1.40 |
| Frame call release | 3.85 / 3.78 | 0.79 / 0.82 | 0.57 / 0.73 | 1.01 / 0.91 | 0.80 / 0.82 | 0.73 / 0.83 |
| Return check | 2.15 / 2.16 | 0.36 / 0.49 | 0.18 / 0.37 | 0.54 / 0.62 | 0.37 / 0.50 | 0.42 / 0.50 |
| Built-in preamble | 2.13 / 2.13 | 0.36 / 0.44 | 0.18 / 0.52 | 0.54 / 0.37 | 0.31 / 0.35 | 0.30 / 0.36 |
| Typed variant match helper | 3.87 / 3.86 | 0.24 / 0.44 | -0.13 / 0.18 | 0.61 / 0.70 | 0.24 / 0.45 | 0.38 / 0.52 |
| Variant type resolution | 1.09 / 1.09 | 0.20 / 0.20 | 0.10 / 0.09 | 0.30 / 0.30 | 0.21 / 0.19 | 0.20 / 0.17 |
| Record type resolution | 0.63 / 0.63 | -0.03 / -0.03 | -0.21 / -0.22 | 0.14 / 0.16 | -0.03 / -0.04 | -0.01 / -0.07 |
| Native result classification | 0.53 / 0.53 | -0.26 / -0.12 | -0.37 / -0.09 | -0.15 / -0.14 | -0.32 / -0.21 | -0.34 / -0.21 |

| Region | Instructions | Cycles | Before only | After only | Wider cutoffs | All samples |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Check and release scalar fields | 3.55 / 3.55 | 1.45 / 1.72 | 2.19 / 2.55 | 0.71 / 0.90 | 2.18 / 2.33 | 2.33 / 2.48 |
| Resolve scalar fields | 3.85 / 3.85 | 1.33 / 1.50 | 2.08 / 2.34 | 0.58 / 0.67 | 1.96 / 2.07 | 2.01 / 2.24 |
| Resolve collection fields | 1.61 / 1.59 | 0.50 / 0.55 | 0.27 / 0.30 | 0.73 / 0.80 | 0.45 / 0.41 | 0.31 / 0.44 |
| Check and release collection fields | 0.89 / 0.89 | 0.24 / 0.24 | 0.16 / 0.17 | 0.31 / 0.31 | 0.17 / 0.25 | 0.18 / 0.22 |
| Resolve nominal fields | 0.79 / 0.79 | 0.05 / 0.08 | -0.11 / -0.14 | 0.22 / 0.29 | -0.11 / -0.09 | -0.15 / -0.16 |
| Resolve variant payloads | 0.92 / 0.92 | -0.03 / 0.09 | -0.34 / -0.20 | 0.29 / 0.37 | -0.25 / -0.20 | -0.35 / -0.37 |
| Check and release nominal fields | 0.64 / 0.63 | 0.00 / 0.04 | -0.18 / -0.16 | 0.17 / 0.23 | -0.22 / -0.15 | -0.31 / -0.11 |
| Check and release variant payloads | 0.79 / 0.80 | -0.10 / 0.00 | -0.39 / -0.27 | 0.19 / 0.28 | -0.30 / -0.26 | -0.41 / -0.35 |
| Resolve results | 2.18 / 2.23 | -0.20 / -0.20 | -0.82 / -0.96 | 0.42 / 0.56 | -1.10 / -0.70 | -1.44 / -0.87 |
| Resolve parameters | 2.86 / 2.89 | -0.61 / -0.55 | -1.42 / -1.56 | 0.20 / 0.46 | -1.96 / -1.61 | -2.43 / -2.15 |

Call creation exceeds contract and argument checks in both runs.
Scalar fields stand out within record checking but their estimates
vary sharply with the control. The signature resolution rows illustrate
why short sections need a separate check.

## Stack samples from the product VM

The macOS sample tool attached to four fresh processes at a requested
one millisecond interval. Each profile ran until process exit. The
counts below include descendants, counting a function once per sampled
stack. Rows overlap. The two v9 profiles had 11,305 and 11,505 samples
with no visits to the listed typed entry and member routines.

| Stack includes | First v10 | Second v10 |
| --- | ---: | ---: |
| All samples | 12,738 | 12,473 |
| Typed indexed entry | 712 | 803 |
| Call creation | 285 | 320 |
| Type resolution inside call creation | 126 | 146 |
| Contract checks and frame setup | 393 | 444 |
| Raw frame setup under that routine | 180 | 197 |
| Runtime check under that routine | 165 | 161 |
| Member checks | 414 | 372 |
| Structural checks inside member checks | 108 | 123 |
| Call release | 136 | 115 |

The routine that checks arguments also sets up the frame. Raw setup
accounts for nearly half its samples. Within call creation, type resolution
appears in 44% and 46% of samples. Stack samples establish where to
investigate. They cannot predict the benefit of removing a particular
operation, and inlining can hide work within its caller.

## Which type graphs are being resolved?

An independent count after successful dependency ordering shows how often
a call goes beyond leaf resolution and reuse of a live closed root.
The last column counts orders of exactly two nodes where the root is an
array and its only argument is a nominal type. Every such root was closed.

| Context | Ordered graphs | Array and nominal leaf |
| --- | ---: | ---: |
| Fresh call parameters | 896,538 | 643,575 |
| Fresh call results | 1,410,599 | 897,122 |
| Other resolutions | 1,084,333 | 732,918 |
| Total | 3,391,470 | 2,273,615 |

Both typed runs gave identical counts. Both v9 runs recorded zero.
These are counts of requests, including repeat requests for the same
type. They do not measure time or the number of distinct types.

## Decision

Test a direct dependency order for that two-node case. It accounts for
66.8% of graph walks during fresh call creation and 67.0% overall.
The general walker first clears one state byte for every type in the
owner. For an already validated array with a zero-argument nominal
element, the only order is the element followed by the array.

Apply the experiment only in resolution after the existing live-root
lookup. Keep initial graph validation and all other shapes on their
current paths. Reuse the existing construction loop, including quota,
reference and depth checks, partial failure cleanup and weak publication.
Compare both encodings and saved programs against the unmodified VM.
The stack samples included the walker under call creation just 36
and 35 times. The potential whole-build gain may therefore be small.
Performance and memory acceptance remain open.

## Follow-up

The [direct ordering trial](nominal-array-order-trial.md) improved elapsed time
in four of twelve ordinary typed pairs. Both series had a paired
median slowdown of 0.025 seconds. Keep the general walker. Reassess
the retained VM across the wider workload set before choosing another
optimisation. Performance acceptance remains open.

## Method and validation

The process measurements used /usr/bin/time -l. Four diagnostic VMs
replaced the execution or schema object. Each ran v10, v9, v9, v10
with seeds 93829 and 715234 for successive pairs. Counts matched the
[earlier profile](compiler-profile-after-variant-matching.md) by
encoding. A fifth VM counted graph shapes in the same order.

The diagnostic code used xorshift32 to select approximately one in
4,096 dispatches or one in 512 sections. Four proc_pid_rusage reads
using RUSAGE_INFO_V4 provided simultaneous instruction and cycle counts.
The middle interval included the operation. Subtracting the average of
the adjacent intervals estimated its cost. An independently sampled
empty bracket supplied a further correction for each process. For
each region the corrected mean was multiplied by its exact visit count.
Opcode families were combined afterwards. An unsampled opcode contributes
zero. The sum row includes every family.

The main estimates exclude a sample if any interval reached 17,000
instructions or 8,000 cycles. This excluded 6,935, 5,540, 5,763 and
7,119 of 569,358, 649,775, 648,241 and 567,723 opcode and empty samples
in run order. The one-sided estimates use the same samples. The wider
cutoffs double both limits. The final column retains all intervals.
Slow counter reads, genuine long operations, scheduling and code layout
can all change the estimates. These ranges are sensitivity checks.

The first entry-section probe stopped at its diagnostic buffer limit.
The entry and member probes used a larger buffer for the complete runs.
All 36 completed builds (12 ordinary, 16 sampled, four graph counts
and four stack profiles) emitted the pinned seed byte for byte.
Only the findings and progress records changed. There is no website
impact because the runtime and published behaviour are unchanged.

## Local evidence

These SHA-256 digests identify the temporary files under /tmp/typed-cycles.

~~~text
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  product
8b2d58b65dff90723423a2fa174e3e902d4ed6dca9d9f7d20844d12a335f777b  ordinary/report.json
5ce5206dec62d5bd0bd540362b460ce7f188608569abf9b91d3e01afc4cde104  stacks/report.json
c7ab864926220bc1ff4093161cc56a0919c29ddf5eeb04e4ef5567f751897b22  analyse.cjs
65fc109b3c30d09be4e8af718762e9ad266da27b656b413b79535505ac9f10be  stack-results.cjs
1ad040e5990a9b9ca436328726877f01e31c07cccc2f503f3df463b040b0e1c0  op-cost-counts/build.json
fc1edb0e1d28d507b44530f1418b1b8600aa8d3a5af52c4eb8ef5acae79fb316  op-cost-counts/report.json
e4509b1db05a606828a8cdaa9b2b9840d46ddae2a73db9a42684888a622b336a  op-loop-counts/build.json
3a9d82baa70c02927d689759560c4dc6d12efb911a4d7691ec8d83cdd1473ba1  op-loop-counts/report.json
754a2cb82717e8f239ddd4b9d29419e115c64755792867a5452cf53056a904c7  op-phases-counts/build.json
f22e81fbc58dedb9cdd8fb74d786b16cd4bde8cdd9167288f0918eaf33b69669  op-phases-counts/report.json
26d1d2ae33ee5d352c8f8abf4c8ddc111f33f3e8fcbb4a8918ceda46f4bfab2e  op-members-counts/build.json
c1f794c9911870e3fb858b333de67e178517ebb0f71e40fc926a37be9fd5cf1b  op-members-counts/report.json
8ab4743287eb9f6f0f649b72817f9069db4c9e136e67ba43b7bf89c6470d5413  op-shapes-counts/build.json
c8e36d427b0a4033a3a573a5688ed46ef6bea27e52cf00200d7b2042df1c3e03  op-shapes-counts/report.json
~~~
