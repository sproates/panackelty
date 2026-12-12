# Type checking after enum reuse

GI#789 and GI#263, 12 December 2026. This follows the
[nominal handle change](nominal-enum-handles.md) at 9ea6bd41. Each compiler
encoding compiles the same frozen source to the same v9 reference. The
workload measures execution of the compiler including loading and verification.

## Native profiles

Four five-second samples began about two seconds after launch. V9, v10,
v10 and v9 recorded 3,846, 3,854, 3,790 and 3,860 main-thread samples.
Every output matched. The typed windows showed these functions at the top
of the stack. They did not appear in either v9 summary, which omits counts
below five. The windows cover different parts of the build. Use these
observations to select counters, not to estimate whole-build savings.

| Function | First v10 | Second v10 |
| --- | ---: | ---: |
| structural_check | 78 | 72 |
| vm_schema_resolve | 62 | 72 |
| new_handle | 43 | 54 |
| vm_schema_handle_release | 38 | 37 |
| members_check | 32 | 35 |
| vm_schema_runtime_check_work | 31 | 33 |
| handle_equal_work | 20 | 26 |

## Full-build counts

The instrumented VM ran v10, v9 and v10. Both typed counts agreed exactly.
V9 recorded zero events. The table counts structural checks, visits to
schema nodes and visits to values including each root. Work also includes
nested comparisons. All structural checks matched on this workload.
The earlier empty-array optimisation bypasses structural checking for some
members, so these counts describe remaining checks only.

| Root | Checks | Schema visits | Value visits | Work |
| --- | ---: | ---: | ---: | ---: |
| Scalar | 29,220,496 | 29,220,496 | 29,220,496 | 58,440,992 |
| Empty scalar array | 609,667 | 1,219,334 | 609,667 | 1,829,001 |
| Populated scalar array | 641,335 | 1,282,670 | 5,623,494 | 6,906,164 |
| Empty array of non-generic nominal types | 4,045,975 | 8,091,950 | 4,045,975 | 12,137,925 |
| Populated array of non-generic nominal types | 4,903,238 | 9,806,476 | 9,806,476 | 24,516,190 |
| Other populated arrays | 1,487 | 4,461 | 12,281 | 21,569 |
| Maps and sets | 2,377,938 | 6,609,302 | 44,423,746 | 62,559,350 |
| Total | 41,800,136 | 56,234,689 | 93,742,135 | 166,411,191 |

Of 123,771,995 resolver requests, 41,992,523 core and 60,252,587
non-generic nominal requests already had a live handle. Only four core
and 120,580 such nominal requests lacked one. The remainder comprised
2,472,265 parameter, 7,503,369 collection and 11,430,667 other requests.
Separately, 91,459,481 handle comparisons started with identical pointers
and 160,075 with distinct pointers. Counters overlap and cannot be added
to estimate time saved.

## Isolated comparison

The first prototype returns a retained live core or non-generic nominal
handle directly inside the resolver after the ordinary validation. A
missing handle takes the original construction path. The second builds on
the first by returning early for identical pointers before touching the
comparison workspace, preserving the limit check and one unit of work.
Both passed native module tests.

Three rounds rotated the baseline, live-handle shortcut and combined
shortcut through all positions. The middle round reversed compiler
encoding order. All processes ran fresh without the local compile cache.
No warmups, exclusions or replacements were used. Times are seconds,
peak RSS is in MiB and retired instructions are in billions.

| Build | Compiler | Wall | CPU | Peak RSS | Instructions |
| --- | --- | --- | --- | --- | --- |
| Baseline | v9 | 13.43 / 13.64 / 13.81 | 13.39 / 13.62 / 13.73 | 573.77 / 573.64 / 558.81 | 318.99 / 318.88 / 319.00 |
| Baseline | v10 | 15.33 / 15.60 / 15.42 | 15.30 / 15.56 / 15.38 | 561.38 / 562.38 / 561.69 | 367.32 / 367.59 / 368.46 |
| Live | v9 | 14.17 / 13.47 / 13.70 | 13.74 / 13.42 / 13.66 | 575.98 / 573.05 / 573.08 | 318.28 / 318.22 / 318.27 |
| Live | v10 | 15.28 / 15.24 / 15.57 | 15.22 / 15.20 / 15.45 | 557.83 / 564.64 / 546.06 | 363.90 / 363.98 / 363.90 |
| Combined | v9 | 13.98 / 14.37 / 13.42 | 13.64 / 14.33 / 13.39 | 573.52 / 573.61 / 574.30 | 318.16 / 318.41 / 318.22 |
| Combined | v10 | 15.27 / 15.55 / 15.39 | 15.22 / 15.50 / 15.34 | 562.75 / 561.86 / 535.28 | 362.51 / 362.45 / 363.84 |

All 18 timed builds matched the reference. The live shortcut saved 0.05 and
0.36 seconds in two typed pairs but lost 0.15 seconds in the third. The
combined shortcut saved 0.06 / 0.05 / 0.03 seconds against baseline.
Its ordinary median rose from 13.64 to 13.98 seconds. The first two v9
controls also moved substantially despite recording no resolver work.
The lower instruction counts did not translate into a convincing time
saving. Leave both prototypes out. These small samples on an uncontrolled
desktop cannot establish a regression or isolate a code layout effect.

## Collection breakdown

A second instrumented build split the maps and sets by type and occupancy.
The same v10, v9, v10 sequence reproduced the totals exactly for checks,
schema visits, value visits and work. Resolver and equality counts agreed
too. All six instrumented outputs across the two builds matched the seed.

| Shape | Checks | Value visits | Work |
| --- | ---: | ---: | ---: |
| All sets | 526,209 | 19,482,528 | 20,534,946 |
| Of which populated sets of scalars | 306,434 | 19,262,753 | 19,875,621 |
| All maps | 1,851,729 | 24,941,218 | 42,024,404 |
| Of which populated maps with scalar keys and nominal values | 1,412,261 | 24,461,253 | 40,222,532 |

These two populated shapes account for 98.42% of map and set value visits
and 46.64% of all structural value visits. This measures traversal volume.
It cannot tell whether a value is repeatedly checked, how much time is
spent per visit or whether every nominal value is a non-generic record.

The next experiment should compare a flat loop for scalar sets with
the current traversal, then measure the map case independently. Keep
the same schema preflight, key and value order, mismatch behaviour,
owner and type checks, and per-visit limits. A map can contain generic
types or variants. Do not infer a uniform stamp from the first entry.
Compare complete builds against the ordinary control and measure saved
workloads before considering any product change.

The development VM remains at 9ea6bd41. Performance acceptance stays open.

## Local evidence

| File under /tmp | SHA-256 |
| --- | --- |
| panack-after-group-interior-samples/report.json | 35471348a5932826ab7bddb1bd05a4e1f266ea5205f980192290756e01c45a2b |
| panack-after-group-interior-sample-analysis.json | c1158bf0ad2f20a8863dd2830330d4ce4d87c0ef7ab35ce089d65c18ee991b4c |
| panack-typed-shapes-counts/schema.c | ada796f5c503f3ff030c5eeaa4ca4dc58d00c9a741ea79630b4a99e771c53fbf |
| panack-typed-shapes-counts/report.json | 385e06043ecb638a4657c5efc36847302bcc06722f8950d3093ffd98e9589d30 |
| panack-typed-mapshape-counts/schema.c | fffcd2181856492484d076f58a445f308cf32cd44882fca4437d78044a7513c5 |
| panack-typed-mapshape-counts/report.json | f145d647588f118238dd6c86fce1e72362f3a8998233203850a14f9ca6596cc7 |
| shape-leaf/schema.c | 0e8a3d1b757ca8deca8399de5ec7662b883bc0f53ea2f5ddf8ce9cea8b5102b6 |
| shape-both/schema.c | 441757bda4b33cca4da18fa1c63fc45f3b5a38a20d63f1317149c3ebaca13ecd |
| shape-both/pairs/report.json | 0f60cdd7e1d4d381a23fdb4767c150a6b93e5d430ae761bb75a2873197ecf572 |
