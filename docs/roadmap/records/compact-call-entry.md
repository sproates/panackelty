# Entering typed calls on the compact VM

GI#789 and GI#263, 13 December 2026. The
[updated compiler profile](compact-schema-reads.md#current-profile)
pointed to direct calls. This investigation starts at c82abede with
the compact VM from ba9354d2. Performance acceptance remains open.

## Call environments

An instrumented VM counted 15,288,823 indexed typed entries in the
uncached compiler rebuild. All used dense function contracts.
10,997,654 entered with a single owned reference, including 23,501
generic environments. Another 4,291,169 acquired an owned reference
to a shared environment. No borrowed closure environment entered via
the captured-call path in this workload. The v9 control recorded zero
typed entries. Both outputs matched the reference seed.

For fresh calls the probe examined the completed parameter and result
slots before returning the call. A repeated pointer means a preceding
ordinary parameter in the same signature held the identical handle.

| Slot | Core | Nominal without arguments | Collection | Other | Repeated pointer |
| --- | ---: | ---: | ---: | ---: | ---: |
| Parameter | 9,205,094 | 11,126,846 | 3,321,444 | 713,902 | 2,392,318 |
| Result | 3,761,251 | 3,620,523 | 1,311,229 | 2,304,651 | 2,834,532 |

Repetition is a subset of the four type columns. A handle may have been
retained by a later slot by the time the probe ran. These counts cannot
establish what was already live before resolution. The
[earlier signature study](typed-call-cost.md#function-entry) measured
that separately. The trial keeps resolution and slot ownership intact.

Of 36,160,244 argument checks, 17,627,361 were nominal with identical
handles, 23,501 nominal with distinct handles, 11,952,206 core and
6,557,176 collections. A different handle can denote an equivalent
type. It must still go through the full check.

## Isolating two changes

* Transfer moves the acquired reference into the frame at the existing
  admission point. A failed admission leaves ownership with the caller.
  Failure after transfer leaves cleanup to frame destruction. The reference
  limit still applies. Captured closures retain their borrowed environment.
* Arguments checks the argument vector inside the schema implementation.
  An exact nominal match requires both the expected value kind and the
  same handle. Each argument has a fresh work budget. All other cases
  use the existing runtime checker. Shared work counters are unchanged.
* Both applies the two changes together.

The first series used a single diagnostic executable to keep code
addresses fixed. All four modes passed the saved typed execution,
closure, callable and State checks. The typed modes rotated through
all four positions. The ordinary compiler ran once per round as a
control. It does not enter the changed paths.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | control | 13.540 | 13.180 | 493.586 | 310.960 | 57.085 | n/a | n/a |
| v10 | control | 14.865 | 14.460 | 502.180 | 344.169 | 62.577 | n/a | n/a |
| v10 | transfer | 14.695 | 14.380 | 496.703 | 344.106 | 62.214 | -0.420, -0.100, 0.080, -0.120 | -0.260, -0.100, 0.100, -0.020 |
| v10 | arguments | 14.660 | 14.355 | 504.977 | 342.808 | 62.182 | -0.640, -0.260, 0.270, -0.150 | -0.470, -0.150, 0.280, -0.060 |
| v10 | both | 14.565 | 14.305 | 504.703 | 342.480 | 62.046 | -0.650, -0.270, -0.160, -0.110 | -0.500, -0.100, -0.040, 0.000 |

## Standalone comparison

The second series removed the mode switch. It tested a single frame
ownership helper for borrowed and transferred references and checked
argument count against the complete contract. Each VM ran first twice
per compiler encoding. Each encoding ran first twice.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | control | 13.435 | 13.125 | 487.984 | 311.275 | 57.276 | n/a | n/a |
| v9 | candidate | 13.455 | 13.145 | 486.938 | 310.958 | 57.508 | 0.160, -0.360, 0.100, 0.070 | 0.120, -0.320, 0.080, 0.110 |
| v10 | control | 14.625 | 14.325 | 500.172 | 344.103 | 62.576 | n/a | n/a |
| v10 | candidate | 14.535 | 14.190 | 507.375 | 342.433 | 62.271 | -0.320, -0.330, 0.150, 0.120 | -0.100, -0.360, 0.030, 0.110 |

Both series used the same frozen 8cbacad6 source and compiler encodings.
Each fresh process rebuilt the reference v9 seed at fixed paths within
its series. No local compile cache, warmups, exclusions or replacements
were used. All 36 timed outputs matched byte for byte. Desktop activity
was uncontrolled. Tables give medians, with user plus system time for CPU.
The final two columns give differences from control within each round.
Keep the series separate because executable layout and timing differ.

## Wider comparison and decision

The standalone candidate ran a further 84 cases using the
[compact layout workload](compact-base-values.md#measurements).
Each row gives medians of three runs. Cold starts with an empty
compiler cache, warm uses a complete hit and edited reuses modules
after one source change. Times are seconds except startup, which
gives milliseconds per launch in batches of 50. The last two columns
are medians of within-round changes. All 48 compiler outputs, the
saved workloads and all 600 startup launches matched.

| Workload | Compiler | Wall before → after | CPU before → after | RSS before → after | Instructions before → after | Paired wall change | Paired RSS change |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| uncached | v9 | 13.220 → 13.150 | 13.080 → 12.910 | 494.719 → 487.297 | 311.159 → 310.892 | -0.070 | -7.422 |
| uncached | v10 | 14.410 → 14.390 | 14.360 → 14.330 | 505.063 → 493.031 | 343.880 → 342.473 | -0.010 | -17.375 |
| cold | v9 | 15.200 → 14.850 | 15.030 → 14.800 | 510.922 → 510.563 | 363.509 → 363.574 | -0.330 | 1.625 |
| cold | v10 | 16.700 → 16.640 | 16.630 → 16.580 | 528.406 → 525.281 | 405.999 → 404.127 | -0.090 | -2.016 |
| edited | v9 | 5.990 → 6.000 | 5.970 → 5.980 | 223.719 → 223.250 | 154.078 → 154.014 | 0.070 | -0.469 |
| edited | v10 | 6.980 → 7.040 | 6.940 → 7.030 | 224.656 → 227.250 | 179.803 → 179.480 | 0.030 | 2.594 |
| warm | v9 | 0.040 → 0.040 | 0.030 → 0.030 | 59.891 → 60.047 | 0.675 → 0.680 | 0.000 | 0.156 |
| warm | v10 | 0.040 → 0.040 | 0.040 → 0.040 | 56.828 → 56.938 | 0.765 → 0.764 | 0.000 | 0.125 |
| arrays | v9 | 0.510 → 0.510 | 0.510 → 0.500 | 22.828 → 22.797 | 14.215 → 14.227 | 0.000 | -0.031 |
| arrays | v10 | 0.640 → 0.640 | 0.630 → 0.630 | 22.891 → 22.875 | 17.891 → 17.904 | -0.010 | 0.000 |
| retention | v9 | 1.510 → 1.520 | 1.500 → 1.510 | 50.578 → 50.563 | 38.542 → 38.727 | -0.010 | -0.016 |
| retention | v10 | 1.720 → 1.710 | 1.720 → 1.700 | 58.672 → 58.656 | 45.912 → 45.805 | 0.000 | -0.016 |
| startup | v9 | 2.955 → 2.703 | n/a | n/a | n/a | -0.390 | n/a |
| startup | v10 | 2.563 → 3.263 | n/a | n/a | n/a | -0.083 | n/a |

**Keep the existing call path.** Combining the changes saved 0.215
seconds at the median of four paired typed builds in the single
executable. In the standalone comparison the typed candidate won
when it ran second and lost when it ran first. V9 slowed in three
of four pairs. The wider comparison showed median paired v10 savings
of 0.01 seconds uncached and 0.09 seconds with an empty cache.
Edited v10 builds took 0.03 seconds longer at the paired median.
These results do not justify a second reference management path.

The initial test command passed the bytecode writer directly to the
typed fixture reader. The project runner generated the correct fixture
and all four modes passed. The standalone candidate passed focused
schema, allocation failure, typed execution, closure, callable and
State checks. Its extra tests covered missing and wrong-kind arguments,
equivalent generic handles, borrowed references and transfers.
The compiler workload never exercised the borrowed closure path.
The reference saturation check was reviewed in source.

The candidate and its tests were removed. The rebuilt VM matched
the starting binary byte for byte. Native schema, allocation failure
and saved typed execution checks passed again. No full validation
run was made for the discarded candidate.

The next investigation should measure name copying during
[packed record and variant construction](packed-named-value-storage.md).
The VM currently measures and copies field names on each construction.
Check how often the same declaration recurs and how much time name
preparation consumes. If material, compare copying precomputed name
data while preserving each value's independent storage, owner budget
and snapshot charges.

The [field name comparison](packed-schema-field-names.md) records the outcome.

## Local evidence

These SHA-256 digests identify files under `/tmp/call-entry`.

```text
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  baseline
a9f52480cf8e54c38076bfacba537136b54c6a6d264453214c965cc5b1036747  count.cjs
2d35b5c282372d8e5aafcd5536e8c3b06225cb988fca2045497a35aca1d1169b  v9.txt
0ca7f0186be0ee97428d91149e2b3d64fe436a732fd29bc545d542506ae50c8e  v10.txt
b06ffb9626b09d48685f8fb4eb4007001ef30e0e75381ee7e92be3c3f5355dd9  gen.cjs
855d57f98204f4d675bd618de258ce9a5ff6e1732157bbb20a55b8e9fd4a126d  trial/panack-vm
3afbfc5d0378f76716f9b12def209d74747b5e1feddcede5a46ec016dfcb6142  run.cjs
25091a6d1b87de0ffae0c8d8229677e540d4a0b723ba832f3961dd0d2f9c5fca  series/report.json
f501f2549fa54b6ee8b9fc6a82ec55bd477f4f734769e41a9e0ac3e313358e29  candidate.patch
107435fd6c6c52ea7e23e8c5eec6e6ce2d30f6a9442f2c515c92617c37be3f1e  product/candidate
67cdc7e583d05a3655833272b3839eb104513b53802709b88ee150f257c28f26  product/run.cjs
c959ce40dc8f857be81b944db54487fcaf987954e87792dd965073f148948def  product/series/report.json
338277d6d43df353282f53b7e20b2104616565286a94ddcce98e7a95f98a62f0  wider/run.cjs
b07cabd49dd64fcd08eedb17be0e1f31f8d03e80fa422c4426092f5271363aa7  wider/series/report.json
```
