# Schema code layout and compiler performance

GI#789 and GI#263, 13 December 2026. This follows the
[identity and live type lookup trial](type-identity-and-live-leaves.md).
The starting runtime at 23dbd078 is byte-identical to 746d5e58.

## What moved

On this arm64 Mac the identical-handle shortcut added 36 bytes to
handle_equal_work. The earlier lookup of existing core and nominal
handles added 64 bytes to resolve_validated. Together they moved the
linker's imported function stubs by 128 bytes. Neither change alone
moved the stubs. The main entry point, beginning of schema code,
constant data and string section kept their addresses.

| Start address relative to image | Original | Both shortcuts |
| --- | ---: | ---: |
| Schema budget creation | 0x38e58 | 0x38e58 |
| Handle comparison | 0x3d6dc | 0x3d6dc |
| Validated resolution | 0x40654 | 0x40678 |
| Imported function stubs | 0x2207e0 | 0x220860 |
| Constants | 0x222000 | 0x222000 |

The layout control uses the compiler's assembly output. It inserts
36 and 64 unused bytes after the corresponding procedures, outside
their control flow. The baseline object reassembled without gaps matched
the product schema object exactly. The unpadded candidate objects
matched the earlier trial objects. All three padded builds passed the
native schema selection. Padding is confined to the experiment.

The padded baseline and both individual padded candidates have the same
ordered symbol list and addresses as the combined build. Comparing
the padded baseline with both shortcuts, all 336 differing four-byte
words in the linked text section were inside the two functions.
This controls addresses without adding a runtime switch.

## Measurement

The same frozen source was compiled to the reference v9 seed by each
compiler encoding. Each cell used a fresh process with no local compile
cache. Input and executable hashes were checked before and after each
cell. There were no warmups or excluded timings. Desktop activity was
uncontrolled. Wall and CPU times are seconds, maximum resident memory
is MiB, instructions and cycles are billions. Columns show medians,
then changes within each round relative to the first row for the
encoding. A median of paired differences can differ from the difference
of medians.

### Does moving code affect ordinary compilation?

All six orders of the original VM (base), the layout-only control (pad)
and the unpadded combination (both) ran once each with v9.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.515 | 13.410 | 574.469 | 318.310 | 58.387 | — | — |
| v9 | pad | 13.650 | 13.525 | 570.297 | 320.387 | 58.682 | 0.02 / 0.14 / -0.02 / 0.27 / 0.13 / 0.31 | 0.07 / 0.14 / -0.01 / 0.25 / 0.15 / 0.31 |
| v9 | both | 13.770 | 13.650 | 556.461 | 318.357 | 59.094 | 0.11 / 0.46 / 0.06 / 0.33 / 0.25 / 0.26 | 0.17 / 0.41 / 0.07 / 0.28 / 0.25 / 0.15 |

Moving code alone increased wall time in five of six rounds, with a
paired median of +0.135 s. Both shortcuts together increased it in all
six (+0.255 s). The padded control retired about two billion more
instructions than the combined VM despite matching addresses. That
difference motivated a separate fixed-path check. The first series
does not establish a fraction of the previous loss attributable to
layout.

### Typed execution at matching addresses

Four balanced rounds put each variant in each position once. Here
idpad adds only the identity shortcut and leafpad adds only the earlier
live handle lookup. Unused space compensates for the other shortcut.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | pad | 15.100 | 15.035 | 554.367 | 360.784 | 65.564 | — | — |
| v10 | idpad | 15.010 | 14.925 | 552.086 | 357.589 | 65.286 | 0.38 / -0.13 / -0.17 / 0.08 | -0.09 / -0.13 / -0.09 / 0.00 |
| v10 | both | 14.760 | 14.730 | 561.359 | 354.548 | 64.726 | -0.40 / -0.12 / -0.41 / -0.20 | -0.40 / -0.19 / -0.30 / -0.20 |
| v10 | leafpad | 14.955 | 14.830 | 561.039 | 355.879 | 64.964 | 0.04 / -0.05 / -0.27 / -0.27 | -0.35 / -0.05 / -0.15 / -0.26 |

The combination improved typed wall and CPU time in all four pairs
with median paired changes of -0.300 and -0.250 s respectively.
Peak RSS increased in three pairs. Leaf lookup alone improved CPU
in all four and wall time in three. Identity alone improved wall time
in two. The padded control's unusual instruction count also appears
here, so these instruction differences are unsuitable as estimates of
the product gain.

### Separate ordinary builds

Each encoding ran all six orders of the original, identity-only and
leaf-only builds. Encoding order alternated by round. No gaps or
diagnostic switches were present.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.515 | 13.450 | 574.563 | 318.330 | 58.806 | — | — |
| v9 | identity | 13.625 | 13.590 | 574.109 | 318.335 | 59.373 | 0.65 / 0.03 / 0.16 / -0.01 / 0.04 / -0.18 | 0.18 / 0.04 / 0.17 / -0.01 / 0.12 / -0.17 |
| v9 | leaf | 13.610 | 13.550 | 573.297 | 318.345 | 59.008 | 0.40 / -0.18 / 0.09 / 0.32 / 0.08 / -0.11 | 0.08 / -0.18 / 0.06 / 0.32 / 0.14 / -0.11 |
| v10 | base | 15.025 | 14.975 | 551.086 | 358.901 | 65.486 | — | — |
| v10 | identity | 14.935 | 14.900 | 562.305 | 357.480 | 65.152 | 0.07 / -0.35 / -0.24 / 0.00 / 0.04 / -0.02 | 0.12 / -0.37 / -0.17 / 0.02 / 0.03 / -0.03 |
| v10 | leaf | 15.045 | 14.970 | 558.609 | 356.320 | 65.184 | 0.17 / -0.24 / -0.04 / -0.12 / -0.09 / 0.16 | 0.21 / -0.28 / 0.01 / -0.09 / -0.15 / 0.04 |

Both candidates retired fewer typed instructions in all six pairs.
Identity saved a paired median of 1.405 billion instructions but only
0.010 s wall time. Leaf lookup saved 2.590 billion and 0.065 s.
Each improved typed CPU time in three of six pairs. Each slowed v9
wall and CPU time in four of six pairs. The median paired v9 wall
penalties were 0.035 s for identity and 0.085 s for leaf lookup.
Neither candidate demonstrates a reliable net benefit.

### Fixed paths

The final v9 control used identical executable and output paths for
every process. It copied each binary to a fresh file, renamed it into
place, checked its hash before and after execution and moved the output
aside before the next run. Four balanced rounds compared base, pad,
both and an additional layout control (end).

The end control linked the original objects with a separate 128-byte
empty text contribution after the static crypto archive. Schema
addresses stayed unchanged. The imported function stubs moved to the
same address as in the combined build. Some later code also moved,
starting at offset 0x217c28. This experiment cannot isolate the cost
of the stubs alone.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 14.285 | 13.780 | 557.328 | 318.413 | 59.733 | — | — |
| v9 | pad | 14.055 | 13.745 | 563.781 | 320.474 | 59.669 | -0.33 / 0.10 / -0.15 / -0.43 | 0.04 / 0.06 / -0.12 / -0.24 |
| v9 | end | 13.925 | 13.585 | 568.289 | 318.595 | 58.909 | -0.41 / -0.10 / 0.01 / -0.69 | -0.07 / -0.09 / -0.07 / -0.44 |
| v9 | both | 14.185 | 13.830 | 563.984 | 318.350 | 59.847 | -0.26 / 0.20 / 0.00 / -0.16 | 0.06 / 0.10 / 0.07 / -0.11 |

With paths fixed, pad was faster on wall time in three of four rounds
and split the CPU comparison evenly. Both shortcuts together were
faster on wall time twice, tied once and slower once. Their CPU time
was higher in three rounds. The end control used less CPU in every
round despite the same stub displacement. Moving the stubs by 128
bytes is insufficient to predict a penalty.

The padded baseline still retired a paired median of 2.035 billion
more instructions than base. Its instruction count exceeded the
combined VM in all ten v9 comparisons across the two series.
Identical paths alone did not eliminate that difference. This is
unexplained. The fixed-path series ran later and showed larger
wall-to-CPU differences. Run conditions and path changes cannot be
separated from these data.

## Decision

Keep the validated VM. Neither shortcut on its own showed a consistent
compiler time benefit across encodings. The timing effect of padding
reversed between series. These results do not justify a linker change,
production padding or attributing the earlier v9 slowdown to layout.

The next investigation should measure work on a path that v10 alone
exercises. Start with the [record construction attribution](typed-instruction-attribution.md)
and separate scalar field validation from handle acquisition and
release. Preserve the earlier [borrowing trial](member-contract-resolution-trial.md)
as a negative result. Compare the same input and output paths from the
start and keep v9 as a control. Performance and memory remain open.

All 86 compiler outputs matched the reference byte for byte. No runtime,
build or test harness change is included in this record. The experiments
used temporary files only.

## Evidence

SHA-256 values identify local files in the temporary schema-layout
directory. The reports include run order, timings and artifact hashes.

| File | SHA-256 |
| --- | --- |
| build.cjs | 9f08eb476c158851545eff1f3b99c87bb13f7a0d87a64a744cf56c32b43d8b23 |
| series.cjs | 2d2741e5e8e5c0a1ff8ae9321c3840558b1be5ee01e3933de9e20db5a7e268b4 |
| same.cjs | 672cb5d9a7fd499d7196979806428b4b0fd04e53e90779e51480d4298cf3c72f |
| end.s | 055bbc2ed236cfa38ddbca01d1508078ce0f5d9b517ad619b1cf0e7376743bf0 |
| control/report.json | 5873f22ef03ce629f4f681972e90651c792e76c7feec26ea6b944d39135a298a |
| matched/report.json | ceb83837b1202d01ca41245d74d7e86d58e7bcf471c56ded8ae34def78e9d0c7 |
| ordinary/report.json | 0fbb0ef8127ad41dc1da38aef6772c8dd729e07a41dff5e43ce0f64e169329cf |
| fixed/report.json | 60d146ad64c8702ed0735f1a802d5c8c9dba9465afa8f53f76ae4ac17af8f2df |
