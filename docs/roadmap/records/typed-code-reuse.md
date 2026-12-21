# Reusing compiled functions for v10 output

GI#789 and GI#263. The [checked body trials](typed-body-reuse.md)
spent much of their saving on reading checked trees. These two local
prototypes instead saved the instruction bytes that the v10 writer
produces for each reachable function. Both still checked every body
and recomputed effects, reachability and function order on a miss.
Only lowering could be skipped.

## What has to match

Each prototype checked for an unchanged whole artifact first. For
an edited build it used the existing [module keys](../../internals/COMPILER_PERSISTENT_REUSE.md)
to cover the compiler, VM, project roots, global declarations, implicit
core, source and imports. A single extra file held the previous
type table and the functions in emission order. Its size limit was
16 MiB including a 32-byte digest.

An unchanged module can still refer to different indices after an
edit elsewhere. The writer compared the complete ordered list of
function identities and emitted names. It rebuilt signatures and
contracts and compared the accumulated type table with the saved
prefix, entry by entry. A different function list disabled all hits.
A changed type in the prefix disabled hits from that point onwards.
A hit also required the same module key and starting type count.

* **Fixed** saved instructions only for functions that added no
  types while lowering their bodies.
* **Replay** also saved the ending type count. On a hit it passed
  any new types through the usual type insertion routine in their
  original order and checked each resulting index and table length.

The two experiments used separate temporary builds and private
cache directories. Mapped output stayed on the existing fresh path.
Neither experiment changed the bytecode format.

## Measurement

The [frozen input](cumulative-v10-performance.md#method) contains
247 files. Each comparison used the same VM and a v10 compiler
emitting v10, with the current compiler at b075494f as the control.
Separate processes built from an empty cache, repeated unchanged
and then compiled the edit to `module_cache.panack`. The candidate
ran first in round one and last in round two. Each cell gives the
two observations in that order.

The machine was an Apple M5 Pro running macOS 26.5. CPU is user
plus system time from `/usr/bin/time -l`. RSS is peak resident
memory. Instructions count native instructions retired in billions.
These are paired observations on one edit under desktop load.

| Trial | Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 1 | Current | cold | 16.84 / 17.08 | 16.57 / 16.69 | 621.67 / 610.36 | 397.02 / 397.25 |
| 1 | Current | warm | 0.04 / 0.05 | 0.04 / 0.04 | 56.94 / 57.11 | 0.73 / 0.73 |
| 1 | Current | edited | 16.91 / 16.52 | 16.76 / 16.47 | 594.56 / 623.53 | 397.47 / 397.18 |
| 1 | Fixed | cold | 17.48 / 17.56 | 17.16 / 17.26 | 620.97 / 609.58 | 406.80 / 406.65 |
| 1 | Fixed | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.16 / 57.16 | 0.74 / 0.74 |
| 1 | Fixed | edited | 13.99 / 14.05 | 13.94 / 13.96 | 617.66 / 605.02 | 326.97 / 326.90 |
| 2 | Current | cold | 16.88 / 17.15 | 16.61 / 16.70 | 607.66 / 604.89 | 396.82 / 397.20 |
| 2 | Current | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.00 / 57.02 | 0.74 / 0.74 |
| 2 | Current | edited | 16.79 / 16.74 | 16.71 / 16.66 | 599.50 / 604.36 | 397.15 / 397.60 |
| 2 | Replay | cold | 17.19 / 17.44 | 16.88 / 17.15 | 620.13 / 589.61 | 406.93 / 406.35 |
| 2 | Replay | warm | 0.05 / 0.05 | 0.04 / 0.04 | 57.58 / 57.94 | 0.75 / 0.74 |
| 2 | Replay | edited | 13.34 / 13.27 | 13.30 / 13.22 | 610.14 / 607.73 | 310.60 / 310.47 |

An exploratory Fixed run gave 13.85 and 14.31 s after editing,
against 16.17 and 16.83 s. Building Replay overlapped the last
edited sample. The table uses a complete repeat of Fixed with no
concurrent compiler build. The exploratory run is kept separately.

Replay saved 3.45 and 3.47 s per edit (20.5% and 20.7%). It retired
about 87 billion fewer instructions per edit. Cold builds took 0.31
and 0.29 s longer. Edited peak RSS rose by 10.64 and 3.38 MiB.
One edit like this recovered the cost of writing the cache. The
unchanged hit still bypassed lowering entirely.

Fixed reused 1,186 of 1,283 functions. Replay reused 1,231. The extra
file after editing occupied 1,624,562 bytes for Fixed and 1,911,697
for Replay. Of the 1,283 functions, 47 introduced types in their
bodies. They accounted for 282,003 of 1,727,272 instruction bytes.
This helps explain why another 45 hits mattered.

All 24 builds in the table matched the [pinned output hashes](cumulative-v10-performance.md#v10-output).
The harness checked input hashes, exit status, stdout and cache traces.
A second pass checked those traces and the timing reports against
the process logs and rehashed the outputs.

## Invalidation checks

Each small project was compiled twice per step with each prototype,
once with the cache enabled and once without it. Successful pairs
had identical output bytes and ran with the expected stdout. Failed
pairs had the same exit status and diagnostic. The two prototypes
also agreed with each other.

| Edit or cache state | Fixed hits | Replay hits |
| --- | --- | --- |
| cold | 0 of 4 | 0 of 4 |
| Unchanged | whole | whole |
| entry | 3 of 4 | 3 of 4 |
| leaf | 1 of 4 | 1 of 4 |
| Invalid return in dependency | Rejected | Rejected |
| Add record and repair leaf | 0 of 4 | 0 of 4 |
| core | 0 of 4 | 0 of 4 |
| Truncated file | 0 of 4 | 0 of 4 |
| callback | 0 of 5 | 0 of 5 |
| callback and edit entry | 3 of 5 | 4 of 5 |
| print | 0 of 4 | 0 of 4 |
| print and edit entry | 3 of 4 | 3 of 4 |
| generic | 0 of 5 | 0 of 5 |
| Array element value | 2 of 5 | 2 of 5 |
| Array element type | 0 of 5 | 0 of 5 |
| Add reachable helper | 0 of 6 | 0 of 6 |
| Invalid addition in entry | Rejected | Rejected |
| Repair entry | 4 of 6 | 5 of 6 |
| Damaged digest input | 0 of 6 | 0 of 6 |
| Rename helper and change order | 0 of 6 | 0 of 6 |
| rename and edit entry | 4 of 6 | 5 of 6 |
| Add parameter and update call | 2 of 6 | 2 of 6 |
| Wrong argument count | Rejected | Rejected |

The generic fixture changed an array argument from `[1]` to `[2]`
and then to `[true]`. Both edited tables had 21 entries. Entry 20
changed from an array of Nat to an array of Bool on the second edit.
The two functions in the later, unchanged module were reused on
the first edit and rebuilt on the second. Adding a reachable helper
before the generic function also moved its type parameter to a
different declaration index.

## Decision

Continue with Replay as an experiment. The result is specific to
an edit that left the function list and most type entries intact.
A new reachable function can lose all hits. The next measurement
should include such an edit and a change to a shared dependency.

First measure the cost of checking the cached instruction streams
against the current tables. The prototype checks a digest and the
outer record but lacks the [existing code cache's structural checks](../../internals/COMPILER_PERSISTENT_REUSE.md#implementation)
for individual functions. A failed replay index check currently
returns an error. It must discard the candidate and lower afresh.
Check the inputs again before publishing, test concurrent writers
and package changes, and keep the cache out of the public artifact
type. Repeat the comparison with those checks included before
deciding whether the saving warrants a production change.

Performance acceptance remains open. The product compiler, seed,
cache formats and website are unchanged. Hosted validation remains
for integration into next.

The [verification trial](verified-typed-reuse.md) measured this fallback and
tested two edits that invalidated most or all functions.

## Local evidence

SHA-256 digests identify the local compiler artifacts, source
transformations, checks and reports.

~~~
58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623  first/early.bc
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  first/current
a2e776129b4bc34206158c064fc15d626405f8b64b139960ea149497f5573342  trial.bc
eed55ea8fbde51f2701fa290d59dbfb75484534bc721621efc3cd0b4a280800c  replay.bc
df38d49bc079c165df3848e765d4111d98660fa2af0a751537cfd64360f2a5e7  change.cjs
b8ab4eeb63dd4d11a865783ddb303f3210002a93404c8597c2f67e3ac1218ade  replay.cjs
c723c9f2131a1774d6e5a995a072d2e6b27485fe4b24b49c3d9c5ec7394eb2b4  build.sh
3928e5eecfd41b687f8a2e46d395d6f439baeb0099e726ee9549fe2ff2e66c68  first/run.cjs
66b89341b236e5202a958deae3ac796eedda28ae3389d64c417e2a72ae39ec01  test/report.json
f0029c845b991e70d6c6695d2abc34d897a54eb95b29143cdcae2ffdc24e27fb  first/report.json
109703af7a3b5d506ecf1403b8c22b3ac5c8b4fdb7b4d5a327b5c9a5b6e74f7b  second/report.json
21c41e1c5ab3dc83da91de3671bbb40ac90217ff48a526bfa4956d8b8177ef49  verify.cjs
f71348ab22ab7696837ef77d9bb80e236e61ffacb0ec457e9fb4358d82368f05  inspect.cjs
fc8295775a4a1ebd1a1dfae8292edd2d98da589d93f8ba6a6908b46ddc307227  extended.cjs
53830a7497ac1c59068b21920d4cbe1f8cfda6e78e86a3cc234ca61e3d5afca6  extra.cjs
aadacc56df1a1cb1d1d87fff0ff7839a52b91525d51dd9cc0c08f49b510d6641  compare.cjs
70744d68e5e478439e5a002b854e51b0eb08c93f3b1930f0fd22e211937b0ff2  trial.cases
64093f5c0bd0003b3373d28702363bca14a347601d8d251fa565f4188404363a  replay.cases
ddc29c157cc618b1e91c07842eaba303b0faa898888983122590590574a7267d  trial.extra
1016271a3ebae8dd44a20faf0f861401b67f09d46ab1fa8c67f2a25e160ae0d9  replay.extra
~~~
