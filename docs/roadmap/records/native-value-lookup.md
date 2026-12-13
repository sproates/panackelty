# Avoiding native record construction on ordinary name lookups

GI#789 and GI#263. The [shared string table](shared-cache-texts.md)
removed repeated string array checks. This follow-up starts from
f4da1a52 and keeps the VM, bytecode format and cache format unchanged.

## Choosing the next change

The [operation sampling method](typed-compiler-cycle-profile.md) ran
two pairs on the refreshed compilers. Each cold build started with an
empty cache. Each edit reused 67 code modules. Both encodings emitted
the same frozen v9 reference for each input. The table estimates
additional native instructions in billions for v10 over v9, using
the standard cutoffs. The summed cycle estimates changed sign between
pairs. They are too noisy to attribute elapsed time to each operation.

| Operation | Cold pairs | Edited pairs |
| --- | ---: | ---: |
| Direct calls | 15.76 / 15.67 | 3.05 / 3.07 |
| Record construction | 13.85 / 14.27 | 6.82 / 6.46 |

The earlier [field counts](refreshed-compiler-comparison.md#rechecking-the-string-table)
also showed 1,850,592 constructions of NativeSpecialisation in
one cold build. A separate instrumented VM recorded names passed
to native_specialisation in the typed compiler. The existing
namespace routes handle state, worker, closure, transport and HTTP
names first. Every remaining query built 44 value records and
scanned their names, including queries for ordinary functions and
constructors such as Some and None.

| Build | All queries | Reached value family | Exact matches | Record constructions avoided on this trace |
| --- | ---: | ---: | ---: | ---: |
| Cold | 42,101 | 42,047 | 1,981 | 1,762,904 |
| Edited | 11,399 | 11,386 | 458 | 480,832 |

The last column multiplies misses by 44. It excludes the other
families. These are projected counts from the baseline trace.

## Lookup contract

The [compiler](../../../src/compiler/native_contracts.panack) now
checks a short list of exact names before constructing the value
family. A match still goes through the existing declaration scan.
The list duplicates the names, so adding a value declaration also
requires updating the filter. The [registry tests](../../../tests/runner/native_contracts_unit.panack)
look up every declaration and require the complete record to match.
They also exercise case changes, prefixes, longer names and unrelated
functions. The filter carries no owner, arity, purity or visibility
metadata. Registry order and runtime alias handling are unchanged.

## Comparison

The [previous trial](refreshed-compiler-comparison.md#trial-with-a-shared-string-table)
supplies the baseline compilers, VM and method. The same Apple M5 Pro
ran four rotated rounds on the frozen compiler at 8cbacad6. Each
compiler occupied each position once. Cold, warm and edited builds
used fixed paths and fresh processes. The edit changes the module
magic in src/compiler/module_cache.panack. Every output must match
the uncached reference for its input and every edited trace must
report 67 code module hits. No warmups or replacements were used.
Other desktop activity was uncontrolled. Arrows compare separate
medians. Paired changes subtract baseline from candidate within
each round. CPU is user plus system time.

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.655 → 14.120 | 14.605 → 14.045 | 531.086 → 505.922 | 350.921 → 341.152 | -0.600, -0.210, -0.690, -0.510 | -6.891, -29.313, 1.469, -21.656 |
| v9 | edited | 5.935 → 5.745 | 5.900 → 5.725 | 223.445 → 223.273 | 148.007 → 145.316 | 0.000, -0.280, -0.150, -0.190 | -0.188, 21.719, -0.422, -0.297 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.035 | 60.063 → 62.414 | 0.641 → 0.646 | 0.000, 0.000, 0.000, 0.000 | 4.703, 5.922, -0.016, 0.031 |
| v10 | cold | 15.875 → 15.380 | 15.800 → 15.235 | 547.625 → 534.172 | 381.406 → 366.189 | -0.690, -0.710, -0.380, 0.150 | 10.172, 22.625, -33.297, -26.563 |
| v10 | edited | 6.360 → 6.170 | 6.325 → 6.145 | 224.758 → 224.555 | 158.342 → 154.214 | -0.280, -0.130, -0.270, 0.310 | -3.328, -0.609, 0.297, 2.328 |
| v10 | warm | 0.040 → 0.045 | 0.040 → 0.040 | 57.008 → 57.109 | 0.744 → 0.739 | 0.010, 0.000, 0.010, -0.010 | 0.281, 0.016, 0.188, -2.266 |

The candidate used fewer native instructions in all 16 cold and
edited pairs. Thirteen were faster, one tied and the final typed
cold and edited builds took 0.15 and 0.31 seconds longer. Median
paired savings were 0.555 seconds cold and 0.170 seconds edited
for v9, and 0.535 and 0.200 seconds for v10. Peak RSS varied,
including a 21.72 MiB increase in one edited v9 pair. Warm times
were within one timer tick of baseline.

Both encodings improved. The gap between the median cold times
was 1.220 seconds before and 1.260 seconds after. The edited
gap was 0.425 seconds in both cases. The compiler maintainer
should retain the change for its absolute savings and investigate
direct calls next under GI#789 and GI#263. Repeat the resident
comparison on integration. Performance acceptance remains open.

## Verification

The focused registry suite passed all 770 assertions. The emitted
native registry matched the checked-in include and unchanged-program
artifact checks passed. The v9 compiler grew by 1,722 bytes and
the typed compiler by 2,027 bytes. The change is internal and
does not affect the website or published syntax.

The typed compiler reproduced both candidate encodings. Stages
2–4 reproduced the v9 seed and the standard-library artifact and
transcript. Full local make check passed in 1,068 seconds, above
the 120-second advisory target. Unit, bootstrap and functional
checks all exceeded their individual targets. Keep the existing
validation timing investigation open. Hosted integration remains
pending.

The [direct call follow-up](typed-call-arguments-and-reuse.md)
compares repeated argument checks and different reuse capacities.

## Local evidence

SHA-256 digests identify files under /tmp/call-record-study.

~~~text
d93112e83bee53d9a8fd94590cc38ad57ef7f8777b684ebc7c6f54a945faf995  profile.cjs
3de7d3c7eb634ff5b5b76da6af3fa8e79cd7881e400a5f06255785284cbeba35  analyse.cjs
dc935a64a4c940d5f1fc753a1a71bd043f1c47c206bfbaa3f4fbfda9639a8d0b  cold/report.json
d7affacd75ba06981df59721a9ed842369b73c3778a1cd5cb18daf9de1a0142f  edited/report.json
254f5bb61a48f3fc714c27317eba00e377f183da79fa85bf7f3511b414e95529  queries/op-cost-execute.c
0088ec2609dc0676ea105fc914822812760907ded7e49994781e68ea99b52c65  queries/profile.cjs
dbe7b6013116a50c28b28705d3190c931c9f580a5c659aac3a3dc13d79f2e1a6  queries/cold/0.bin
1e4667dae547f8eccd037c78b49ce2572b9b325046536d5b4e9958b96e6a00fe  queries/edited/0.bin
1caab704a0349bd1275be911a66d8784302426996f07df4f74863541c07529e6  counts.cjs
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  filter/vm
73cf1a652f77647e8da832f6d95439a5d17a903ebc1c827a45addb7d37320dfa  filter/base9.bc
f44a5d95df6f913d0d88f55c0a45b508d7a734d49e07a6d1f48b77d0671caf7b  filter/base10.bc
1548090bc164b1f8c3fb810efbe9159fec79b3f7070725e456abac8f489ef667  filter/new9.bc
fc4394aa9c72b87bcfec5e22aa8892da8b9ec694b2dcc4dca2d90de571f3bf33  filter/new10.bc
1579b7ed4458b7b5b2d3e75e9788cd5fe44babbac0195977f8a12abdb60ca9e2  filter/run.cjs
1ef5bfdca23c244910c05532d960d3ad025f5be7971f3b71823f4b9e0d8d75e7  filter/report.cjs
ea57431d7a4686ab523ec6be5c85393e1f9cb6726cbb3b549f40a6d05afec3ad  filter/report.json
~~~
