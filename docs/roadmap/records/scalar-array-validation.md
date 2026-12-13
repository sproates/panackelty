# Checking scalar arrays in v10

GI#789 and GI#263. The [frame measurements](live-call-frame-setup.md)
left a question about long argument checks. We measured v10 at
34820c93 and used the same v10 compiler throughout. The question
concerns typed execution, so we did not repeat the v9 comparison.

## Which arguments cost the most?

A diagnostic build recorded validation work per function, parameter
and contract acquisition route. Each argument began with zero work
as in the normal runtime. Here a long check means at least 100 work
units. This groups the tail for analysis and has no effect on the VM
limit. These are visits charged by the checker, independent of how
many native instructions each visit takes.

The table covers calls borrowing a contract still in use. The byte
join and name sort recursively pass the same array over smaller
index ranges. The import walk passes a set.

| Parameter | Cold checks | Cold work | Cold work in long checks | Edited checks | Edited work | Edited work in long checks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `join_byte_chunks`, chunks | 155,190 | 23,545,018 | 20,307,876 | 10,638 | 4,895,126 | 4,657,090 |
| `sorted_record_names`, names | 2,936 | 4,321,792 | 4,321,792 | 2,936 | 4,321,792 | 4,321,792 |
| `expression_import_shadows`, second argument | 194,571 | 15,903,020 | 9,354,529 | 6,543 | 428,894 | 0 |
| All live parameters | 12,067,526 | 97,010,457 | 38,398,898 | 461,089 | 11,341,097 | 8,978,882 |

The two array arguments accounted for 64% of the cold work in long
checks and all 7,434 long checks after the edit. The
[earlier compiler trial](typed-call-arguments-and-reuse.md) wrapped
these arguments in records. This time we left the compiler alone.

## One loop for scalar arrays and sets

The [set loop](type-checking-after-enum-reuse.md#rebuilt-product)
already checks core values in order without pushing a traversal
frame per element. An array at the root of a check can use that
loop too. The checker still visits the schema before the value and
charges each item immediately before checking it. Nested collections,
guards, maps and arrays of nominal values follow the existing paths.

## Measurements

The [same frozen compiler inputs](live-call-frame-setup.md#comparisons)
ran on an Apple M5 Pro with macOS 26.5. Each process used the original
VM or the candidate without probes. Four rounds ran original first,
candidate first, candidate first and original first. Each side started
with an empty cache, repeated unchanged and then edited
`module_cache.panack`. All 24 compiler outputs matched the reference
bytes. Every edit reused 67 code modules. The 16 saved program runs
used the same order and produced the expected output.

Arrows compare medians from `/usr/bin/time -l`. CPU sums user and
system time. Paired changes subtract the original within each round.
Desktop load was uncontrolled. All runs are included.

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v10 | cold | 15.270 → 15.360 | 14.870 → 14.925 | 528.164 → 522.195 | 361.227 → 359.802 | 0.190, 0.210, 0.350, -0.410 | -15.219, -1.688, -5.719, 18.031 |
| v10 | edited | 6.160 → 6.040 | 6.055 → 6.020 | 227.180 → 225.852 | 152.283 → 152.033 | -0.110, -0.040, -0.130, -0.070 | 2.156, 0.891, -16.500, -14.922 |
| v10 | warm | 0.040 → 0.040 | 0.040 → 0.040 | 56.797 → 57.117 | 0.735 → 0.732 | 0.000, 0.000, 0.000, 0.000 | 0.328, 0.219, 0.266, 0.500 |

| Encoding | Program | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v10 | retention | 1.550 → 1.540 | 1.530 → 1.535 | 58.656 → 58.664 | 39.656 → 39.816 | 0.010, 0.020, 0.000, -0.050 |
| v10 | arrays | 0.580 → 0.580 | 0.575 → 0.570 | 24.594 → 22.828 | 16.200 → 16.198 | -0.060, -0.010, 0.010, 0.010 |

All four edits finished sooner, with a median paired saving of
90 ms. Three cold runs took longer, with a median paired increase
of 200 ms. The saved programs showed little change.

### Repeated array arguments

This small program isolates the case where every call checks the
same array. The baseline compiler produced a single v10 artifact
for both VMs.

~~~panack
import stdlib/host as host

pure size_of(values: [Str]): Nat { values.len() }

main(): Void {
  mut values: [Str] = []
  for i in 0..4096 { values = values.append("entry") }
  for pass in 0..20000 {
    if size_of(values) != 4096 { host.exit(1) }
  }
  print("array passed")
}
~~~

Eight pairs ran with each VM first four times. Every invocation
printed `array passed`. Median time fell from 0.15 s to 0.10 s,
with paired changes of −0.06 s once and −0.05 s seven times.
Median native instructions fell from 5.387 to 3.421 billion. This
workload deliberately magnifies the cost of argument checks.

### Cold repeat

Eight further pairs each started from empty caches. The candidate
went first in rounds 1, 4, 6 and 7.

| Compiler | Metric | Baseline | Candidate | Paired median change | Changes by round |
| --- | --- | ---: | ---: | ---: | --- |
| v10 | Wall s | 15.415 | 15.430 | -0.105 | -0.310, -0.070, 0.030, -0.180, 0.010, -0.210, -0.140, 0.140 |
| v10 | CPU s | 15.115 | 15.040 | -0.075 | -0.310, -0.030, -0.080, 0.060, -0.070, -0.180, -0.120, 0.100 |
| v10 | RSS MiB | 530.789 | 522.797 | -1.688 | -17.531, 11.188, -1.281, 7.297, -21.313, 26.578, -2.094, -26.250 |
| v10 | Instructions bn | 361.284 | 360.030 | -1.411 | -1.441, -1.611, -1.498, -0.974, -1.381, -0.783, -1.828, -0.557 |

The first four pairs and eight repeats split evenly, six faster and
six slower. The candidate retired fewer instructions in all twelve
cold pairs. There is no consistent cold timing or memory improvement.

## Decision and checks

Keep the shared loop. It improves the repeated scalar array workload
and removes traversal overhead without adding metadata, retaining
values or changing validation limits. The four edited build results
are encouraging but too few to establish a reliable saving.

Separate instrumented builds produced byte-identical argument
statistics before and after on both cold and edited compilations.
Those statistics include counts, total and maximum work, long check
counts and their work per parameter and acquisition route. All four
outputs matched the reference bytes.

Native schema tests passed normally and under AddressSanitizer and
UndefinedBehaviorSanitizer. They check a mismatch at the last allowed
visit, exhaustion just before that mismatch and exhaustion with all
valid elements. Existing tests cover nested values, null elements,
empty arrays, exact limits and numeric widening.

The runtime maintainer should next remeasure the whole v10 compiler
against a fixed earlier v10 build to judge the cumulative effect of
the recent VM changes. The local gains do not establish the overall
result. Performance acceptance stays open. No language, bytecode
or website changes are needed. Hosted checks remain for integration
into next.

Canonical `make check` passed in 1,067 s with a warning against the
historical 120 s figure. Unit took 679 s and bootstrap 88 s in parallel.
Functional took 257 s, release smoke 11 s and quick start 1 s.


The [cumulative comparison](cumulative-v10-performance.md) covers both the default
output format and opt-in v10 output.

## Local evidence

SHA-256 digests identify the local probes, binaries, inputs and reports.

~~~text
d666de3c7b63c1da28e80fd15a92e1c562ed468d9bf6f24c2347f140607f557f  setup.cjs
e3806c6d96cdf4c16c398a0ba38249adabda3f865434de686c8f40f732068888  build.cjs
26d1cc96a44ef59b3beaa6e84e8fc34b91839f1c44085353427db75682337c13  schema.c
e7fea9c250ece2585cf03876c91f1c82ea805a40094d1af915ed9ce887102799  op-cost-execute.c
9015255f884f65c4f4cfff61f1dabdf85b9b03f366721e1020571f598b4e6077  profile.cjs
d69b723fdcd7fad3499a6a7bcc0384a7b61ccbeea970ad0fe646948fa1668054  cold/0.bin
ee10d85bf3818e20006b14f6bbd76f92334061aa99c338507c774c95028f2e97  edited/0.bin
9ff1be87cf75c06d933f8c5336e1903bbf95a5a13ecd8c2f81ba57d0d797e17f  check/schema.c
d69b723fdcd7fad3499a6a7bcc0384a7b61ccbeea970ad0fe646948fa1668054  check/cold/0.bin
ee10d85bf3818e20006b14f6bbd76f92334061aa99c338507c774c95028f2e97  check/edited/0.bin
fc4394aa9c72b87bcfec5e22aa8892da8b9ec694b2dcc4dca2d90de571f3bf33  base10.bc
d56bf711e74733223e85203f89aebae3addf2ef98358dc02a73056c488283b11  flat/before
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  flat/after
82d1b169ea04590d7bcb848d333082c368b7c701e3688a261fc431c6e863b023  flat/run.cjs
c204baf8e118333d6ab8826bc60a4b8c15e5f0fee96255711b8744a822c309fa  flat/report.json
6cb21ab23226438da94a4b81c909925910268722dfd5b9b5dcd813f57daf0891  flat/report.cjs
e39f713b8a391c430392de8b0ceb41ca86bc01cb13a0dd73fb7c74985c11db11  flat/saved.cjs
dac2a3a9d09cea7e54e0425e8d984d25bd1ac939c8d7a3ec00ae42265aadbe7c  flat/saved.json
9cc288469894737e6ce3d3f94b7b651f2ceeb99dedf5c620de0e46477da26749  flat/saved-report.cjs
0a3d8c77fff0e161f18c445beb2469cc47766fc281ad29c1965fd1ef6486e689  array.panack
114f9c64a6040d049712933255cf89920aac4878de4d744bb9af62f87a92e5e7  array.bc
5f19cbc011904a8f6c2bb948d86325cdb75ead09d669814434afbb76e7706582  array.cjs
6f20f507e002096a07ecc38671abf0004ddbe7f6cffba64bc8fad2c7cad0b94b  array.json
ab45d3585e16a519367c65b66df88d31d06eed3bd573c5b579ab25e659942dc0  repeat/run.cjs
e70f99f4e63e95a26f66bb0bc47853c1c0546abce3d57d1434a3e60c399bb8c3  repeat/summary.cjs
a83525b511759ce48c83df6ffbf636a2791328c06a315811ddaf488d2397a066  repeat/report.json
~~~
