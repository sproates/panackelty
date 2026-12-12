# Empty-array member contract specialisation

12 December 2026 · GI#789 · Follow-up to the
[member-resolution census](member-contract-resolution-trial.md).

A bounded empty-array constructor path avoids temporary schema-handle creation
while retaining validation and the old budget/work-limit results. Four paired
typed compiler builds improve wall and CPU time, with identical output artifacts.
This is a development optimisation, not performance acceptance. Ordinary-runtime
RSS and the broader typed/worker costs remain open. Full canonical validation
passes in 1217 seconds.

The follow-up [packed named-value storage result](packed-named-value-storage.md)
records the new profile, broader allocation reduction and final product evidence.
This earlier series remains unchanged historical evidence.

## Why this path

The refined v10/v9/v10 census produces exact compiler artifacts, identical typed
counter objects and an ordinary control with no member-resolution work. Earlier
request/allocation counts are unchanged. The simple-array constructor requests
split as follows:

| Value | Root already live | Root absent, element live | Both absent |
| --- | ---: | ---: | ---: |
| Empty array | 1,586,984 | 3,337,754 | 3,976,273 |
| Populated array | 426,103 | 736,346 | 0 |
| Null or wrong dynamic kind | 0 | 0 | 0 |

Thus 7,314,027 of the 8,050,373 root misses are empty values. These are counts on
the pinned compiler workload, not predicted speedups. The earlier scalar-member
borrowing trial remains rejected; its code is not included.

## Implementation and preserved contracts

Only non-generic record/variant construction of an empty Array with a validated
closed Core or zero-argument Nominal element is eligible. Existing root handles,
nested/generic/guarded shapes, populated values and other collections use the
ordinary resolver. There is no new cache, retained handle, owner cycle or Value
field, and no borrowed temporary object can escape.

Before the specialisation succeeds, the owner is already open and the member
arity is checked. The path proves the original temporary allocation charge fits
and that both owner and live-element reference increments would fit. If it cannot
prove those conditions, it falls back rather than changing the resource failure.
The initial work-limit check and three visits (root schema, leaf schema, value)
match the original collection runtime check, including failed post-increments.
The validated leaf kind establishes the empty collection's supported contract;
there is no blanket acceptance of empty arrays with arbitrary element schemas.
A successful field does not bypass remaining fields or override an earlier
mismatch. No bytecode format, compiler output or public API changes.

## Correctness evidence

- A separate baseline/trial fixture compares 6,912 result/work/budget cases,
  including later-field mismatch and null failures. Its setup first failed a C
  indentation warning and then declaration validation because binder IDs were
  shared; corrected inputs use distinct binders. Both failures are retained.
- Permanent unit tests compare constructor validation with explicit public
  resolution/runtime checks across Core, Nominal and nested contracts, cold and
  held handles, tight budgets, null/wrong/populated values and work boundaries.
- Allocation-fault tests require the eligible empty-array path to allocate
  nothing, preserve budget/reference state and reject closed owners. Absent,
  live-element and live-root states are exercised.
- Normal and ASan/UBSan native module suites passed for the trial. The integrated
  schema unit and allocation-fault selections pass. Sanitizers disable leak
  detection while retaining explicit ownership/budget checks.
- Isolated mutations charging two work visits instead of three and disabling the
  allocation-free path both fail the new assertions. No product source mutation
  was retained.
- The integrated and timed executables have identical code/data and length;
  differences are only UUID and associated code-signature bytes. The recorded
  product SHA is 150f0ae06ad958624d05329f32f7e7978b3fc59ea7104c58cf6396b23b175454.

Full canonical `make check` passes: unit 788s, bootstrap 108s, functional 299s,
release smoke 11s and quick start 2s; total 1217s. The historical timing-budget
warning remains recorded and does not establish performance acceptance. The VM
hash above and v9 seed hash are unchanged after validation. The complete log is
/tmp/panack-empty-array-full.log, SHA-256
e652588d932225494b3f8856d1776e584d25fdefc0a8df5b10f5bd398fdfd665.

## Compiler comparison

The 16 fixed cells contain four alternating-order before/trial pairs for each
compiler encoding; format order also alternates. No warmups, replacements or
exclusions. Both arms execute the same final compiler/source and emit identical
v9 artifacts. Input pins and source/output checks run around every cell. There
is no concurrent project build/test/profile workload during timing. Desktop load
remains uncontrolled; four repetitions are descriptive, not confidence bounds.
Times are seconds, RSS MiB and retired instructions billions. Entries are median
(minimum–maximum).

| Encoding | Arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| v9 | before | 14.785 (14.510–15.010) | 14.740 (14.470–14.970) | 587.633 (573.797–588.016) | 344.846 (344.826–344.893) |
| v9 | trial | 14.750 (14.630–14.840) | 14.680 (14.260–14.800) | 593.039 (590.969–594.484) | 344.496 (344.447–344.638) |
| v10 | before | 18.400 (18.200–18.850) | 18.335 (18.120–18.740) | 559.141 (552.609–572.891) | 421.061 (420.890–421.675) |
| v10 | trial | 17.855 (17.660–18.120) | 17.800 (17.600–18.040) | 562.141 (557.984–572.797) | 410.077 (410.045–410.170) |

Typed median wall improves 2.96%, CPU 2.92% and instructions 2.61%. All four
wall/CPU/instruction pairs improve, and the typed wall ranges do not overlap.
Ordinary median wall improves 0.24% with mixed pair directions and overlapping
ranges. Its median RSS rises 5.406 MiB (0.92%) and is higher in every initial
pair. Typed RSS rises 3 MiB at the median, with mixed pair directions. These
memory observations are unresolved and are not erased by fewer allocations.
On this candidate workload, typed compilation remains about 21% above ordinary
v9; this optimisation does not settle that remaining cost.

## Executable-identity control

An unchanged relink of the final ordinary objects differs from the original
executable in only 48 bytes: its 16-byte Mach-O UUID and the associated 32-byte
code-signature digest. Code, data and length are identical. A separate fixed
nine-cell diagnostic runs original, unchanged relink and trial through one
active executable path, in three position-balanced rotations. All artifacts
match. Original observations are retained, not replaced by this control.

| Arm | Wall s | CPU s | RSS MiB |
| --- | ---: | ---: | ---: |
| before | 15.010 (15.000–15.020) | 14.730 (14.450–14.830) | 587.641 (586.266–607.266) |
| relinked | 15.070 (14.860–15.090) | 14.900 (14.510–14.940) | 588.891 (582.406–594.672) |
| trial | 14.850 (14.840–14.940) | 14.650 (14.620–14.670) | 594.094 (588.922–595.172) |

The original's RSS range now overlaps the candidate, and unchanged relinking
also varies. Candidate median RSS remains higher; this control does not prove
memory neutrality or identify a sole cause. It limits attribution of the initial
RSS increase to the new allocation-free path, which ordinary-v9 execution never
enters. The memory concern remains in the performance decision record.

## Saved-workload controls

Three alternating pairs per encoding/workload retain the original saved tree
(10 repetitions) and array (50 repetitions) artifacts and exact transcripts.
No observations are replaced or excluded. All 24 cells pass.

| Workload/encoding/arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | ---: | ---: | ---: | ---: |
| v9/retention/before | 1.710 (1.700–1.740) | 1.700 (1.690–1.730) | 62.578 (62.563–62.625) | 42.671 (42.663–42.692) |
| v9/retention/trial | 1.720 (1.690–1.720) | 1.710 (1.680–1.710) | 62.625 (62.609–62.672) | 42.908 (42.904–42.939) |
| v9/arrays/before | 0.680 (0.670–0.690) | 0.670 (0.660–0.680) | 25.891 (25.875–25.891) | 19.291 (19.291–19.293) |
| v9/arrays/trial | 0.680 (0.660–0.700) | 0.670 (0.660–0.690) | 26.047 (26.047–26.156) | 19.278 (19.274–19.282) |
| v10/retention/before | 2.080 (2.070–2.120) | 2.070 (2.060–2.110) | 62.703 (62.672–62.719) | 54.158 (54.153–54.193) |
| v10/retention/trial | 2.080 (2.050–2.100) | 2.070 (2.040–2.080) | 62.719 (62.703–62.734) | 54.429 (54.391–54.460) |
| v10/arrays/before | 0.840 (0.840–0.850) | 0.830 (0.830–0.840) | 28.531 (25.922–28.531) | 23.917 (23.914–23.918) |
| v10/arrays/trial | 0.860 (0.840–0.900) | 0.850 (0.830–0.890) | 27.047 (26.156–30.609) | 23.947 (23.929–23.948) |

Tree wall ranges overlap. Typed arrays have a 2.38% slower wall median and about
0.13% more instructions, with overlapping wall ranges; no across-the-board
speedup is claimed. Keep these controls alongside the compiler benefit.

## Development disposition

Retain the repeated compiler improvement after full correctness validation as a
bounded development candidate. This is not an accepted memory exception or a
merge recommendation. Retain the RSS and saved-array observations for owner
performance disposition; default v9 and opt-in v10 remain. No release, website,
stable installation, hosted CI or merge is included. The provisional programme
estimate remains 87%, with unchanged weights and final acceptance open.

The next bounded investigation should profile this updated runtime before
selecting another mechanism. Keep ordinary-memory attribution and the saved-array
control in that comparison; do not extrapolate the old allocation census into
another promised speedup.

Specification, README and self-hosting claims are unchanged: this preserves the
existing contracts and emits the same compiler artifacts. Architecture and
coverage records describe the implementation/tests. There is no website impact
because no published syntax, API, release or behaviour changes.

## Retained evidence

Baseline product: 1b548ce1d9016a4a3399dde70c39b5559a2a2333. The before executable
is retained at /tmp/panack-empty-array-trial/baseline-validated-vm. Diagnostic
files are local evidence, not product dependencies. Reproduction uses the final
input snapshot and measurement protocol recorded in the preceding assessment.

| Artifact | SHA-256 |
| --- | --- |
| /tmp/panack-array-shape-census-prepare.cjs | 83c7c5f703257be8449f1ec74f1090343c93417b4e4abc477c52ff3f1e461f54 |
| /tmp/panack-array-shape-census/results/report.json | be141d2fac92fb173334c679ebc2bdb99abe969628f41e5091c294ab63ee35c3 |
| /tmp/panack-empty-array-trial-build.cjs | d44a361397c0a20e557b223a710e751380e3095a2e01d7152520a1b2f7671840 |
| /private/tmp/panack-empty-array-trial/schema.c | b39da1fe566c71dd1f36d08c652eeee301359be2d7ee378e40379c29ea347e16 |
| /private/tmp/panack-empty-array-trial/build.json | b45750ed325e5b5165bc25bbde1db9b5aeab1ec1e3a1741b1423c8fb02463380 |
| /private/tmp/panack-empty-array-trial/preflight.json | 16a307f0ff0a08ecb34886a738c5d9b029fb41224d4152bac087450de72ffcd2 |
| /tmp/panack-empty-array-parity.c | 161b72ec438988bbb958d3dfe63521994a2ffecc629af6f1117828c38190338c |
| /private/tmp/panack-empty-array-trial/parity.json | fa4de026855a0cd0e5a73f1853e1b296b8e7587dd472eca65d06a5a20f9a9d90 |
| /private/tmp/panack-empty-array-trial/pairs/report.json | c2d25a88feb69e4f47a26ea6341e75e4a158d0d4fa22897ef4e3b0a3166b5b11 |
| /private/tmp/panack-empty-array-trial/identity-control/report.json | dcd8de559217ebff9a721062b4b2308305aaff4b22c9266a70420fa31c16a059 |
| /private/tmp/panack-empty-array-trial/saved-pairs/report.json | 845cfa4cb2b7609cd9fcaf16fce47ab6e3a8b8c6b2a89b03184e0bf9a451488b |
| /tmp/panack-empty-array-product-equivalence.json | d13c4c40371fb0df54122dfc7aa6fece8138c6daa059bbf2125bb0d01e760968 |
| /tmp/panack-empty-array-mutations/report.json | 7175cb39b7bd580aa8b922556bfff53ccfbf184bcdb3461e606f63a0156e043d |
