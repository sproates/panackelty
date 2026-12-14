# Reusing unchanged modules in v10 builds

GI#789 and GI#263. The [merged compiler](merged-concurrency-performance.md)
rebuilt every typed body after an edit. The development writer now reuses
checked modules and their emitted instructions. Keep v10 opt-in. The owner
retains the performance and default format decisions.

## What can be reused

A whole-artifact hit still takes precedence. On a miss the driver uses
the [existing dependency keys](../../internals/COMPILER_PERSISTENT_REUSE.md)
to find modules whose complete import closures still match. A changed
leaf and its importers need new checks. An unrelated sibling can supply
its previous instructions. Implicit core and global declaration changes
invalidate all modules.

The writer checks graph, signatures and guards again and checks the bodies
and effects of changed modules. It saves only complete, successfully
checked modules without anonymous functions. A fresh caller cannot gain
local State permissions from the snapshot. If a proof needs a saved body,
a full retry makes that body available. An earlier version stored every
effect fact. Its snapshot took 5.6 MiB on the compiler input. Recording
the checked identities instead reduced this to 1.9 MiB.

The writer recomputes reachability from the current entry points. Saved
direct calls and traversal counts preserve the dependency work limit.
Function names, parameter counts and type prefixes must match. The writer
interns additional types against current declarations and recreates global
contracts. If an edit makes a previously unused function reachable or
changes a required type index, the writer rebuilds and refreshes the
snapshot. It does not patch instruction operands.

The driver sends assembled code to the existing VM verifier via bounded
disassembly on standard input. This never runs application code. Verification
checks artifact validity. Source correspondence still depends on private
local storage, exact keys and the layout checks. The compiler rereads inputs
before publishing the digest-protected snapshot by atomic replacement.
Mapped builds reconstruct source origins from fresh bodies.

## Comparison

The v10 compiler from 6979e8a5 and the candidate v10 compiler both wrote
v10 through the same VM. Each started with an empty private cache and
a copy of the same frozen compiler sources. Each invocation was a new
process. The local edit changed PANACK-MODULE-2 to PANACK-MODULE-3 in
module_cache.panack. The next edit changed the case of the final word
in the parser diagnostic for a multiline opening delimiter. That edit
kept the first change. All outputs were compared byte for byte with
uncached reference artifacts.

The control ran first in round one and last in round two. Each pair
shows the two rounds in order. Wall and CPU seconds come from macOS
/usr/bin/time -l on an M5 Pro. CPU adds user and system time. Peak
resident memory is the compiler process figure in MiB. Wall time
includes verification. RSS does not measure the combined peak across
compiler and verifier.

| Build | Writer | Wall s | CPU s | Peak MiB |
| --- | --- | ---: | ---: | ---: |
| Cold | Merged | 16.93 / 16.75 | 16.82 / 16.66 | 607.75 / 611.33 |
| Cold | Candidate | 17.11 / 17.55 | 17.00 / 17.46 | 634.14 / 617.64 |
| Unchanged | Merged | 0.04 / 0.04 | 0.04 / 0.04 | 56.92 / 56.98 |
| Unchanged | Candidate | 0.05 / 0.04 | 0.04 / 0.04 | 58.02 / 57.56 |
| Local edit | Merged | 16.69 / 16.70 | 16.61 / 16.65 | 627.11 / 623.77 |
| Local edit | Candidate | 6.81 / 6.90 | 6.77 / 6.87 | 288.17 / 287.73 |
| Shared edit | Merged | 17.18 / 16.72 | 16.91 / 16.62 | 613.42 / 603.25 |
| Shared edit | Candidate | 16.72 / 16.59 | 16.63 / 16.52 | 594.66 / 592.66 |

In both rounds the local edit reused 67 of 70 modules and 1,235 of 1,287
functions. It took about 59% less time and 54% less peak memory. After the
parser edit only 30 modules and 153 functions matched. The small differences
on that edit do not establish a general speedup.

Creating the cache cost 0.18 and 0.80 seconds and added 26.39 and 6.31 MiB
to peak RSS. For GI#263 the compiler maintainer recommends keeping this
trade-off confined to the opt-in writer. Before default promotion, repeat
the comparison on representative edit sequences including large shared
changes and incompatible layouts. A failed replay can repeat substantial
work. The two pairs do not establish a threshold for skipping reuse.

## Recovery and compatibility

The [launcher tests](../../../tests/unit/harness/typed_writer.sh) compare
each edited build with fresh output. They cover transitive invalidation,
a newly reachable function, a changed type prefix, truncated data and
an invalid pure caller of a previously checked ordinary function.

A separate fault test replaced the return opcode after a string literal
in the unchanged sibling with 255 and recomputed the SHA-256 digest.
The driver discarded the replay and produced the fresh bytes. The next
leaf edit reused the sibling again.

Additional launcher checks compared execution with fresh artifacts after
helper insertion and removal, import reordering and a changed result
type. Reordering the imports invalidated every module. An invalid body
produced identical diagnostics after removing cache trace lines. Editing
a local package dependency and refreshing the lock produced identical
bytes to the fresh build and the expected changed result.

Both compiler formats passed all six typed launcher groups and generated
identical verified v10 output for all 61 example entry points. All 61
default-format control builds also passed VM checks.

The refreshed seed reproduced itself. Three v10 builds matched and the
last compiler regenerated the exact v9 seed. SHA-256 digests follow.

- v9 `684853f1832ba9bc1d091a7b766e5c517b224b2ec9f794ba49e5347b5671cc97`
- v10 `efbd25fdca02d56614c27a49d0367bb3758db4601353ba108ae4650d8968b510`

The full local suite passed in 1,053 seconds. The
[validation profile](../../../tests/VALIDATION_PROFILE.md#gi789-typed-module-cache)
records phase times and historical warnings.
