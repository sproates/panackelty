# Numeric indices for typed variant matching

GI#789 and GI#263, 13 December 2026. The baseline is
[typed matching at 35b92d6f](typed-variant-matching.md). The earlier
census found 40,636,890 typed arm attempts on the frozen compiler
workload. Every attempt used a string comparison after type validation.

## Representation and checks

The checked constructor already selects the variant by its position
within one enum. It now stores that local index alongside the existing
name. The index shares a union with the retained call pointer used by
closures. A checked variant and a closure are distinct value kinds.
On this arm64 Mac, sizeof(Value) stayed at 80 bytes and sizeof(NamedValues)
at 40 bytes. No new allocation or reference is needed.

An index alone cannot identify the enum. The matcher still checks
nominal kind, enum membership, arm bounds, value kind and exact loaded
type identity. Equivalent generic handles still use the bounded type
comparison. Only then does it compare the local index. Declaration
validation rejects duplicate variant names within an enum.

Checked construction, widening to a new variant and snapshot reconstruction
all set the index through the same constructor. The separate snapshot
and conversion name checks are unchanged. Names remain available for
display and ordinary v9 execution keeps its existing string comparisons.
No compiler output, bytecode format or public syntax changed.

## Ordinary builds

Each encoding of the compiler built the same frozen source in six
paired rounds. Compiler order alternated and each VM started three
pairs per encoding. The runner used a fresh process, fixed executable
and output paths, checked hashes and byte-for-byte seed comparison.
There was no warmup, local compile cache or exclusion. Desktop load
was uncontrolled. The full validation run started after these timings.

Tables give medians in seconds for wall and CPU time, MiB for peak RSS
and billions for instructions and cycles. Changes are candidate minus
baseline in round order. A median of paired changes can differ from
a difference of medians.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.990 | 13.695 | 562.375 | 320.093 | 59.807 | — | — |
| v9 | candidate | 13.895 | 13.540 | 559.953 | 318.281 | 59.325 | -0.16 / -0.16 / -0.27 / -0.10 / 0.04 / 0.15 | -0.03 / -0.21 / -0.24 / -0.19 / 0.04 / 0.05 |
| v10 | base | 15.045 | 14.760 | 560.664 | 355.053 | 65.092 | — | — |
| v10 | candidate | 14.930 | 14.625 | 554.594 | 350.405 | 63.748 | -0.18 / -0.53 / -0.05 / 0.09 / -0.45 / -0.55 | -0.24 / -0.55 / -0.04 / 0.04 / -0.37 / -0.50 |

Typed wall and CPU times fell in five of six comparisons. The median
paired changes were -0.315 s wall and -0.305 s CPU. Comparing wall
medians instead gives 15.045 s to 14.930 s. Typed builds retired fewer
instructions in all six pairs, with a paired median saving of 4.713
billion. V9 wall time fell in four pairs, and the v9 instruction count
also fell in all six even though v9 does not use the new index. The
whole reduction cannot be attributed to the comparison itself.

## Saved programs

Each workload and encoding ran in four alternating pairs with pinned
saved bytecode and exact transcript checks. Summary columns here show
paired median changes.

| Compiler | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | -0.005 | -0.005 | 0.000 | -0.191 | 0.00 / 0.06 / -0.09 / -0.01 |
| v9 | arrays | 0.010 | 0.000 | 0.141 | -0.001 | -0.01 / -0.15 / 0.03 / 0.10 |
| v10 | retention | -0.040 | -0.045 | 0.008 | -0.536 | -0.04 / 0.04 / -0.04 / -0.14 |
| v10 | arrays | -0.070 | -0.005 | -1.031 | -0.002 | -0.08 / -0.10 / -0.01 / -0.06 |

## Same executable

An isolated diagnostic build stored the index in both modes. It chose
the original name comparison or the numeric comparison when creating
the schema budget. This keeps layout and construction fixed. Six
typed pairs alternated the starting mode. Both modes passed the schema
selection. The mode switch only exists in the temporary diagnostic build.
This comparison measures the impact of choosing the comparison within
that build, including the switch overhead. It does not measure the cost
of storing the index.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | base | 14.990 | 14.675 | 557.031 | 353.003 | 64.203 | — | — |
| v10 | candidate | 14.920 | 14.565 | 556.633 | 351.146 | 63.827 | 0.07 / 0.37 / 0.02 / -0.49 / -0.16 / -0.09 | 0.09 / -0.09 / -0.06 / -0.47 / -0.16 / -0.04 |

The numeric path used fewer instructions in all six pairs and less
CPU in five. Median paired changes were -1.881 billion instructions,
-0.075 s CPU and -0.035 s wall time. Wall time improved in three pairs.
Peak RSS was split evenly. This gives stronger evidence of reduced
processor work than of a predictable elapsed time benefit.

## Decision

Retain for development. The ordinary typed wall median was 7.45%
above v9 (14.930 versus 13.895 s). The corresponding baseline gap
was 7.54% (15.045 versus 13.990 s). The control improved too, so this
is a modest change in the gap. Use the same-executable results to
estimate the cost of comparison alone. The v9 saved-array wall
median of paired changes rose by 0.010 s. Keep whole-program
performance and memory acceptance open.

Refresh the [instruction profile](typed-instruction-attribution.md)
before selecting another optimisation. The earlier measurements
predate both typed match changes and the native result filter.

## Validation

New native tests check local indices in different declarations,
retained names and matching a snapshot copy against consecutive
arms. Existing owner, kind, generic and invalid-arm checks passed.
Native modules passed normally and under AddressSanitizer and
UndefinedBehaviorSanitizer with leak detection disabled.

Full make check passed in 1,112 seconds against the 120 second target.
Bootstrap reproduced the existing seed. The validated VM matched the
measured candidate byte for byte. All 36 compiler outputs and 32
saved transcripts matched the expected results.

## Local evidence

SHA-256 values identify temporary files under variant-id.

| File | SHA-256 |
| --- | --- |

| base | e36167db8fa7501a745eed0e274247c522b6b0acf156575aebbcab7c81e13fc3 |
| candidate | cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0 |
| ordinary/report.json | 8d6478955bb2cdb8e4d231cb2a7ce4af193ab874581d4bd532442f8d9a01819e |
| saved-pairs/report.json | 5a974dcafe1d7ac436b24411fa4abd22a44e8a886ed2d804c4bc0b87a304a798 |
| toggle.c | 4541cad494339f0bfbf7c273a1c82a778035ee0c639a50ad42eb600e39798fa9 |
| controlled/report.json | 4d457a1f0c5c83c78d7907678db2c876f2eca342a6005be466ac8945974f87f6 |
