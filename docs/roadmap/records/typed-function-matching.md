# Matching v10 functions after an insertion or removal

GI#789 and GI#263. In the [verification trial](verified-typed-reuse.md#where-reuse-fell-short)
one new helper changed the sorted function list and cost every
cache hit. This experiment changed only how the typed writer finds
an old function. It used the same source checks, VM verification,
fresh emission fallback and publication checks.

## How matching works

The [writer](../../../src/bytecode/typed_body_codec.panack) sorts
reachable functions by emitted name. The prototype first checks that
the saved names are strictly increasing. It then walks both lists in
order. It skips saved entries that sort before the current name and
emits a fresh body for a new name. Each saved entry is passed at most
once during matching.

A name match alone cannot authorise reuse. The declaration identity,
module key and starting type count must match. The type entries up
to that point must agree in order. Once an entry differs the rest
of the build uses fresh lowering. New types from a saved body go
through the current writer's type insertion routine. This resolves
each generic parameter's owner against the current declarations.
Signatures, parameter tables, contracts and declaration indices
are rebuilt. The cache supplies only the instruction bytes and
their count for a matching body.

## Paired builds

The [frozen input](cumulative-v10-performance.md#method) and fixed
VM were the same as in the previous trial. Both compilers ran as
v10 and emitted v10. The control was b075494f. The candidate ran
first in round one and last in round two. Each compiler started
each round with an empty cache and retained it for five separate
processes.

1. Compile the 247 files.
2. Compile again unchanged.
3. Apply the original literal edit in `module_cache.panack`.
4. Move the edited body of `module_magic` into a new reachable
   helper called `magic_value`.
5. Inline it again, restoring the exact input from step 3.

Each cell gives the two observations in round order. Wall time is
in seconds and includes any VM verification. A positive saving means
the candidate finished sooner. Native instructions retired are in
billions as reported by `/usr/bin/time -l` on an M5 Pro with macOS
26.5 under ordinary desktop load.

| Build | Control s | Candidate s | Saving s | Control bn | Candidate bn |
| --- | ---: | ---: | ---: | ---: | ---: |
| cold | 16.83 / 17.24 | 17.76 / 17.33 | -0.93 / -0.09 | 396.90 / 397.09 | 407.93 / 407.80 |
| warm | 0.04 / 0.05 | 0.05 / 0.05 | -0.01 / 0.00 | 0.74 / 0.73 | 0.74 / 0.74 |
| edited | 16.65 / 16.40 | 13.39 / 13.29 | 3.26 / 3.11 | 397.50 / 397.12 | 310.73 / 310.69 |
| helper | 16.91 / 16.95 | 13.24 / 13.44 | 3.67 / 3.51 | 397.41 / 397.36 | 310.79 / 310.70 |
| removed | 16.74 / 16.77 | 13.35 / 13.41 | 3.39 / 3.36 | 397.14 / 397.64 | 310.66 / 310.65 |

The candidate reused 1,231 functions after each edit. The total rose
from 1,283 to 1,284 when the helper appeared and returned to 1,283
when it was removed. Insertion saved 20.7–21.7% and removal saved
20.0–20.3%. The two cold builds cost 0.93 and 0.09 s more.
These two rounds describe one sequence of edits. They do not
establish a typical saving for all programs.

All 20 artifacts passed the VM check and matched the three pinned
SHA-256 digests. The [original and edited hashes](cumulative-v10-performance.md#v10-output)
were unchanged. The helper output matched the previous control
(`36375c48486ce989c37a78fec41758021ee534f838fc69b26cf167464ae2129b`).
The saved copy was checked again against raw process logs, input
pins, exit output and expected cache traces.

## Checking shifted references

The 23 original cases and nine recovery steps still agreed with
fresh compilation. Four cases that previously lost every hit
retained two functions each. They introduced or removed a closure,
added an earlier helper or renamed it.

Another 13 steps exercised a later module containing a generic
identity function and a closure capturing a local value. Inserting
an earlier helper moved the generic parameter's binder from 6 to 7
in the VM listing. Removing the helper moved it back to 6. Its type
index remained 19. All three later functions were reused on both
edits. Changing the earlier helper to a generic function changed
the type prefix and correctly stopped reuse. Swapping the imports
also gave zero hits. Changing the captured value changed the
program's result as expected.

Six more steps changed saved names or owners and then checked the
next edit. The test recomputed the file digest after each change.
Duplicate and out-of-order names disabled all hits. A mismatched
owner lost only its own hit, leaving four of six. Each subsequent
entry edit recovered five of six. All 19 new steps matched fresh
output byte for byte and ran with the expected stdout.

The [package and concurrent publication checks](verified-typed-reuse.md#recovery-checks)
also passed. Both writers reused two of three functions and produced
identical bytes. This tests simultaneous writes for the same input.

## Decision

Keep ordered matching in the prototype. Next investigate the
[shared parser edit](verified-typed-reuse.md#where-reuse-fell-short).
Measure the cost of finding and decoding candidates when few
modules can match. Compare any proposed shortcut against edits
that retain most functions, including the insertion and removal
above. A small module count alone says little about how much work
those modules contain.

Performance acceptance remains open. The compiler and cache remain
experimental. No product compiler, VM, seed, bytecode format or
website changed. Hosted checks remain for integration into next.

The [final comparison](compiler-performance-recommendation.md#last-cache-comparison)
tested the shared parser edit and concluded this investigation.

## Local evidence

SHA-256 digests identify the local prototype, harnesses and reports.
The transformation starts from the scoped compiler in the previous
trial.

~~~
2a55e7b99b8b333fe7be6b45c81a4e639ee7d71ac596ce8093d2572a9c2781bc  ordered.bc
bc2fc74c9146c887524efd72e4aec0c1e8365fcb099594812fbc6970257ff516  ordered.cjs
19fb0cb6da236fc5d23fc7dd14b1d98fa9627a02443e47c9329e966449db9490  ordered/src/bytecode/typed_body_codec.panack
58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623  order/early.bc
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  order/current
0e04129de571ab8fad89ccdccff377065aa9720b66c490f42a9198f5e7d28020  order/run.cjs
87a502db86dcccf6b40626321a0d0878515905777ce209c5c2dfcd045ea3c801  order/report.json
e088c3da8c9b375cbe05b9dc20bb23e02a648b8ca47693440c0aa1c52db23fbb  verify-order.cjs
fc8295775a4a1ebd1a1dfae8292edd2d98da589d93f8ba6a6908b46ddc307227  extended.cjs
53830a7497ac1c59068b21920d4cbe1f8cfda6e78e86a3cc234ca61e3d5afca6  extra.cjs
78783cf38bd473a72f26330cbd2a34b1494d302e4d2e09e8bf29e5f1e9886428  faults.cjs
3fc62a79f3e14542f4f36b9f4b5534243f71cfbf8ce0d6be0c274094517f69b2  positions.cjs
e90a01d36a95057bdefe7bea35efaf7196af6d7a65c4d643f12d170915b16bf9  name-test.cjs
bad1e4c0abade65e017db42b2f21254b24f26c71e5687f3036e5c81baa2f305b  pkg.sh
0f3fdea0eab72f1079bb901d2197a20921858d30c0ec7625c67a72774dbe6259  ordered.cases
b6cd354ffa0f0523c7a8b2c505447d1cdc7d052b4bff789f1d6bebd32aefde58  ordered.extra
fbd31eaa8d00d953fb5e90127d9fa721878d8bdffa38efe71dd960273940e269  ordered.faults
1a9a91b61ba2aa6ec2e106bcd749c55f8590b7b74b5b0a6c418d25c29b729a76  ordered.positions
ef62e6700b6930135233c7b3220642bf67bbef2288f6c995d846dda9bd62ec63  ordered.names
7fa9f094df0abccdd82c257af4f0ece18f257995ec9fb2b8417da16db47108f4  ordered.pkg
~~~
