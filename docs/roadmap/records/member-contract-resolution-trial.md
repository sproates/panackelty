# Member contract resolution census and borrowing trial

12 December 2026 · GI#789 · Follow-up to the
[final-candidate reassessment](concurrency-final-performance-reassessment.md).

**The scalar-member borrowing trial is rejected.** It reduces typed retired
instructions but does not demonstrate a wall/CPU benefit in the fixed series,
and ordinary-v9 RSS is higher in every pair. The product runtime remains exactly
1b548ce1. No source, compiler seed, default encoding or public behaviour changed.
Performance remains unaccepted.

The subsequent [empty-array specialisation](empty-array-member-specialisation.md)
uses the refined census to avoid temporary handles in a narrower case. It does
not revive the rejected scalar-borrowing implementation or replace this evidence.

## Counted work

An isolated instrumented schema object and renamed-main wrapper ran the final
compiler/source in fixed order v10, v9, v10. All three outputs match the v9 seed
byte-for-byte. Both typed counter objects are exactly identical; the ordinary-v9
control reports zero member-resolution work. Counters use overflow assertions,
shape totals reconcile to resolver requests and generic-parent totals, and all
source/object/artifact pins are checked before and after runs.

| Observation per typed compiler build | Count |
| --- | ---: |
| Member resolution requests | 48,259,862 |
| Compound graph-resolution calls within member resolution | 8,063,632 |
| Live core/nominal leaf-handle lookup hits, including dependencies | 38,743,463 |
| Handle allocation calls within member resolution | 12,050,627 |
| Core handle allocation calls within member resolution | 0 |
| Nominal handle allocation calls within member resolution | 3,983,881 |
| Collection handle allocation calls within member resolution | 8,066,746 |

Allocation counters increment immediately before malloc; these are calls, not
allocated byte totals or inferred execution time. Graph and leaf counts include
nested dependencies and cannot be added to request counts as disjoint work.
No performance conclusion is drawn from the instrumented binaries themselves.

| Constructor lookup origin | Core | Nominal | Parameter | Collection |
| --- | ---: | ---: | ---: | ---: |
| Record field | 26,534,347 | 5,678,209 | 0 | 9,742,867 |
| Variant payload | 2,491,379 | 952,093 | 2,425,809 | 434,612 |

There are also 546 non-constructor member lookups. Generic parents account for
2,425,991 requests, including the 182 non-constructor parameter lookups. The
29,025,726 scalar constructor requests motivated the bounded trial below.

## Isolated trial and checks

The trial borrows an existing live core handle only for a non-generic parent
with a valid zero-argument binder and a non-saturated cached handle. It performs
the same structural scalar validation and work increments, without temporary
resolution, retain or release. Generic, absent and saturated cases use the
original path. Owner closure, arity, Void rejection and error ordering stay in
the existing checks. No handle cache, extra Value field or memory pool is added.

This differs from the previously rejected scalar structural-check shortcut:
it leaves structural_check unchanged and targets temporary member resolution.
The scoped borrow cannot escape, and its scalar check invokes no user callback.
The candidate is an isolated schema object linked with the final normal VM
objects in the existing schema-last order; the baseline executable is unchanged.

The schema unit selection and full native module suites pass in normal and
ASan/UBSan builds. Sanitizers use detect_leaks=0 and halt_on_error=1; explicit
ownership/budget assertions run, but this is not a leak-detector claim. The trial
was rejected before product integration; no canonical make check, native fault
sweep or retained product-regression addition is claimed for it.

## Fixed before/trial comparison

Sixteen cells run four alternating-order pairs per compiler encoding. Format
order also alternates by round. There are no warmups, replacements or exclusions.
Both arms emit identical final v9 compiler artifacts from the pinned source.
No project build, test or profiling runs alongside the timed cells. Desktop load
is uncontrolled, and four repetitions provide descriptive evidence only.
Times are seconds; RSS is whole-process high water in MiB; instructions are
billions. Entries show median (minimum–maximum).

| Encoding | Arm | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| v9 | before | 14.685 (14.640–15.120) | 14.630 (14.600–14.960) | 582.352 (582.078–592.500) | 345.018 (344.913–345.122) |
| v9 | trial | 14.810 (14.610–14.930) | 14.620 (14.410–14.890) | 593.383 (592.922–593.969) | 344.643 (344.491–345.074) |
| v10 | before | 18.225 (18.160–18.500) | 18.175 (18.110–18.460) | 559.234 (556.594–563.922) | 421.100 (420.873–421.175) |
| v10 | trial | 18.305 (17.900–18.440) | 18.215 (17.840–18.370) | 553.914 (551.938–566.344) | 416.105 (415.980–416.290) |

Typed median instructions fall 1.19%, and every typed pair is lower by
1.16–1.19%. Typed median wall rises 0.44% and CPU rises 0.22%; two pairs improve
and two worsen in both measures, with overlapping ranges. Ordinary-v9 median
wall rises 0.85%, CPU changes by −0.07%, and RSS rises 11.031 MiB (1.89%). Its
RSS is higher in every pair, despite unchanged Value layout. The observation is
not attributed to a specific allocator or link-layout mechanism.

This evidence does not earn retention. Fewer instructions alone are insufficient
when the measured workload does not improve and the ordinary-memory result is
unfavourable. The unchanged product remains the baseline. The trial is retained
only as local diagnostic evidence, not installed or copied into source.

## Retained preparation failures

The first diagnostic link accidentally included compiler-observer.o when listing
all object files and failed on duplicate symbols. The next setup attempt used a
make --eval option unavailable in this Mac's make. Neither executed a census.
The final preparation uses a small additional makefile to obtain the exact
VM_LIBRARY_OBJECTS list, excluding the replaced schema object. All three attempt
directories/logs remain; neither failure replaced a measured observation.

## Evidence pins

| Artifact | SHA-256 |
| --- | --- |
| /tmp/panack-member-census-prepare-makefile-objects.cjs | 4c139300372bf80fa4ef5624fc8ce240ee0d51efa517bfe8a58618b2017a6d42 |
| /tmp/panack-member-census-makefile-objects/build.json | 75ec7ff7e41dce6ae36d73260f817e4c9731024800eeaf3fd41870a1ec144cb4 |
| /tmp/panack-member-census-makefile-objects/results/report.json | fd41769e2c26319624260255e13c3437a8a9a7ed7bada405f08ab5851f5bfba0 |
| /tmp/panack-member-borrow-trial.cjs | 9a47328f239ad1065d5d197bd63fe53a8015bcd4f94e2d56d773227422dfaa3f |
| /private/tmp/panack-member-borrow-trial/schema.c | 3f68ceae96c8824f93a80f5e59f3272fba3bfa628d5650f07c18ba0ee884ae5f |
| /private/tmp/panack-member-borrow-trial/build.json | 46f14a368a79ca082f41ead9b61f768deb6d8ce28d7649e679aa47a1fdf9f9c3 |
| /private/tmp/panack-member-borrow-trial/preflight.json | 12af86770ea2b7e51b28d628a48d73e3a59af46c3f2a183bdd19ef03c4504481 |
| /private/tmp/panack-member-borrow-trial/pairs/report.json | 7250e927f91f8da79df407ba9f4d1eadd388900f2eb14e266973f13cca947876 |
| /private/tmp/panack-member-borrow-trial/summary.json | e37f8b8736481b9b343b0b6e337dce26e5fd8ae3f48cb52ba7947cd847f6a939 |

## Compound-allocation follow-up

A second isolated census adds allocation arity and simple-array cache-state
counts, without changing the product or the scalar-borrowing trial. The fixed
v10/v9/v10 sequence again produces three exact artifacts, two identical typed
counter objects and an ordinary control with zero member work. The earlier
request, graph, allocation and leaf-hit totals are unchanged.

| Handle-allocation argument count | Calls |
| --- | ---: |
| Zero | 3,983,881 |
| One | 8,056,601 |
| Two | 10,145 |
| Three or more | 0 |

Among constructor member lookups on non-generic parents, 10,063,460 request a
simple Array whose raw element contract is Core or a zero-argument Nominal:

| Observed state before ordinary resolution | Requests |
| --- | ---: |
| Existing root handle | 2,013,087 |
| No root handle; element handle already live | 4,074,100 |
| Neither root nor element handle live | 3,976,273 |

The 8,050,373 misses are a specific construction target, not a proven saving.
The census does not yet measure parent/child lifetime overlap, the payload's
empty/nonempty distribution, or whether retaining a root would create an
ownership cycle. A general strong cache is therefore not selected.

**Next bounded experiment:** distinguish empty versus populated values within
these misses and establish the lifetime and budget requirements of an ephemeral
simple-array contract. Only trial avoiding graph/handle construction where the
same validation, work limits, owner-closure/error behaviour and resource bounds
can be demonstrated. Keep ordinary v9 and peak memory as paired controls. Do not
introduce per-Value storage, retain a recursive ownership cycle, or revive the
rejected scalar-member trial merely because its instruction count was lower.

The maintainer owns that follow-up. Performance acceptance, ordinary-memory and
worker-copy attribution remain open. The programme estimate remains 87%; no
release allocation, CI, merge, stable-tool update or website change is made.

Compound census artifacts:

| Artifact | SHA-256 |
| --- | --- |
| /tmp/panack-compound-census-prepare.cjs | 32761694976502d8f00fabfcfabc84cacd7b2e2e92272ef0247963c03261f001 |
| /tmp/panack-compound-census/build.json | 12dbc63bca8d4cdfee2750ef99daab36ee287f5608ffe6b5b234a436c61c0359 |
| /tmp/panack-compound-census/run.cjs | 0487dfc9186872e1f90aad900d19f9b4367b29722c3c1f27f4a652f497400f57 |
| /tmp/panack-compound-census/results/report.json | f66bff3126315e4ac9e935912755705c7fb333c56bcf1d53119170b023c2511c |
