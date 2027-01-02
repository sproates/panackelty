# Current examples coverage

Delivery and [release-handover consolidation](idiomatic-release-handover.md) are complete.
The handover maps downloads to evidence and identifies checks tied to the selected
release. Park further programme work pending release selection; GI#310 remains
open for those release-dependent steps. No new implementation is required by this
consolidation, and no publication is authorised.

The [release handover](idiomatic-release-handover.md) is prepared in website PR #100: 15 unpublished pages with
installation/version guidance and retained execution evidence. The owner accepted the preview. The [distribution assessment](idiomatic-distribution-readiness.md)
checks all six application archives. The follow-up corrects native crawler inclusion
and archive documentation, with an immutable source-workspace download. Version/lock
alignment and selected-release package acceptance remain. No publication is authorised.

GI#310, B3 completion and B5 agent replay, 1 January 2027. This reconciles the B1 baseline with
B2, A1–A6 and the final selected B3 lessons. The dated B1 and initial inventory
remain historical evidence; their lists of missing lessons are not current status.

There are **67 named learning units: B2-01–B2-28 and B3-01–B3-39**, plus six
implemented application slots. These are units of teaching, not source-file
counts or a readiness percentage. Reusing a unit in another guide does not earn
another unit. Supporting modules, the failing/repaired versions of one exercise
and fixture programs are not additional lessons.

The selected B3 curriculum is delivered on integration after its focused checks.
This is not acceptance of every public operation, independent teaching quality,
or the first non-alpha release. The [B5 agent replay](idiomatic-b5-replay.md) adds
three independent adaptations; the [installed-user replay](idiomatic-b5-installed.md) also passes. All three selected human review journeys are now accepted after guided walkthroughs; release-specific handover remains.
The [B5 review pack](../../guides/EXAMPLES_REVIEW.md), prepared on 2 January 2027,
connects three application journeys and the public worker catalogue to retained
evidence. Preparation is complete; no new human replay or execution is claimed.

The first human developer-tool review requested a substantial workflow and configurable timeouts. The [follow-up](idiomatic-developer-workflow.md) implements ledger project packaging and bounded per-step settings. The owner accepted the revised developer-tool example on 2 January 2027 through an assisted walkthrough; counts are unchanged.

The site-audit review requested configurable response and timeout budgets; the
[follow-up](idiomatic-site-audit-budgets.md) records that change. The owner accepted the revised example after its assisted walkthrough on 2 January 2027.

## All 24 strands

The worker-build human review also requested a real workload and configurable
per-file deadlines. The [ledger batch follow-up](idiomatic-worker-workload.md)
delivers both, reusing the existing application and worker API. The owner accepted
this worker workload as part of the developer example. The [review record](../../guides/EXAMPLES_REVIEW.md#developer-tool-acceptance-2-january-2027)
distinguishes assisted review from unaided discovery or execution. Site-auditor acceptance is also recorded. Exact-ledger acceptance is now recorded too; release-specific handover remains; no units or slots are added.

Each row names the current teaching surface and its evidence. “Covered” here
means that selected tasks have canonical source, explanation and failure/boundary
evidence. It does not mean that every exported symbol has a dedicated example.

| Strand | Current teaching | Evidence and remaining boundary |
| --- | --- | --- |
| I01 Numbers | [Language/data B2](../../guides/LANGUAGE_DATA_EXAMPLES.md), [ledger B2-25–28](../../guides/LEDGER_RECONCILIATION.md) | Exact arithmetic, display policy and reconciliation checked. GAP-006 is resolved on next by [checked Rat-to-Nat conversion](checked-numeric-conversion.md) and the numeric stock replay; alpha.20 remains unchanged |
| I02 Text | B2 strings/text-preview and [practical input](../../guides/PRACTICAL_IO_EXAMPLES.md) | Unicode scalar/byte distinction, escaped output and split UTF-8 input. No grapheme/locale promise |
| I03 Bytes/encoding | B2 decode-message, practical input, [B3 composition](../../guides/COMPOSITION_EXAMPLES.md) | Malformed/truncated UTF-8 and arbitrary transport chunks. Body byte counts do not decode chunks |
| I04 Collections | B2 persistent collections, votes, deduplication, grouped orders; ledger and inventory | Deterministic aggregation/comparison. GAP-007 is resolved on next by [Map keys/lookup](map-iteration-lookup.md), with the grouped-order replay retaining its transcript |
| I05 Control flow | B2 pattern-search; bounded traversals in [inventory](../../guides/FILE_INVENTORY.md) | Empty input, early exit and bounded iteration. No requirement to rewrite retained recursion examples |
| I06 Functions/methods | B2 generic functions/methods, owned methods and record updates | Inference, named/default calls and persistence have source/saved transcripts |
| I07 Callables/effects | B2 callables, body-fold callback, [State/context guide](../../guides/CALLABLES_AND_STATE.md) | Pure accumulation versus ordinary blocking fold and async suspension are explained explicitly |
| I08 Records/abstraction | B2 records/public facade, typed service, [public HTML handles](../../guides/HTML_EXTRACTION.md) | Contextual records, nominal identities and opaque consumers. API evolution is not a new language feature in this batch |
| I09 Option/defaults | B2 configured-port and Option lesson | Missing input is separate from explicitly invalid input; no new optional syntax |
| I10 Result/recovery | B2 policies, practical cleanup, stream/gzip closure | Propagation, error translation, saved Result before cleanup and combined failures; no finally block |
| I11 Validation | B2 domain policies, ledger and catalogue models | Multiple rules and boundary-to-domain conversion; guarded-port compiler defect GAP-008 is fixed |
| I12 Projects | B2 namespace units, [projects guide](../../guides/PROJECTS.md), six installable application workflows | Manifest/lock, public package imports and relocated execution. B5 independent agent creation/local HTML dependency replay passed |
| I13 CLI/console/environment | B3-01–10 practical input; six application command contracts | Missing/empty environment, stdin, output failure, argument and exit policy. Reuse the existing full fixture matrices |
| I14 Paths/files | Practical I/O and [inventory B3-22–25](../../guides/FILE_INVENTORY.md) | Confined reads, symlinks, lexical paths versus observed files, changing inputs and bounds. No atomic live-tree snapshot or arbitrary non-UTF-8 path guarantee |
| I15 Resource lifetime | Practical staged publication, inventory, raw stream and gzip | Acquire/work/close, create-only publication, cleanup and alias invalidation. Process termination is not source-level cleanup execution |
| I16 Subprocesses | [Developer tasks B3-11–16](../../guides/DEVELOPER_TASKS.md) | Explicit environment/arguments, stdin, bounded outputs, failure and partial sequence completion; source/saved/installed acceptance reused |
| I17 Time/async | [B3-30–31](../../guides/COMPOSITION_EXAMPLES.md), uptime service | Monotonic readings, exact durations, deadline equality, expiry and immediate versus suspending work; deterministic arithmetic and controlled slow peer |
| I18 State/concurrency | [Work queue B3-18–21](../../guides/WORK_QUEUE.md), catalogue routing/export, composition walkthrough, [public worker tasks](../../guides/EXAMPLES.md#run-concurrent-tasks) | Atomic mutation/results, snapshots, rolling admission, partial cancellation and completion order. GAP-001 resolved on next: public workers and developer pool accepted under GI#1013 |
| I19 TCP/HTTP clients | [B3-32–34](../../guides/COMPOSITION_EXAMPLES.md), diagnostic client, retained TCP exchange | Raw versus framed body bytes, limits, EOF, HTTP status and TLS detail. Existing transport conformance is reused, not rerun wholesale |
| I20 Services/contracts | [Work queue B3-17–21](../../guides/WORK_QUEUE.md), typed HTTP and listener lifecycle | Strict peer validation, concurrent calls, bounded state and orderly stop. Persistence/authentication are outside the selected application |
| I21 JSON | B2 round-trip/configuration/limits, ledger schema, inventory snapshots | Exact numbers, duplicates, escaping, budgets, NonFiniteDecimal and explicit domain conversion. Automatic record codecs are not promised |
| I22 HTML/crawl | Practical public-template migration, [extraction](../../guides/HTML_EXTRACTION.md), A1 and [A2 B3-26–29](../../guides/CATALOGUE_COLLECTION.md) | Sections/selectors/fragments, identity, policies and incomplete results. GAP-003 template migration and GAP-009 pacing fairness are resolved |
| I23 Digest/compression/formatting | Inventory B3-23, B2 exact formatting, [B3-35–36](../../guides/COMPOSITION_EXAMPLES.md) | Chunk consumption, output budgets, invalid/truncated gzip, close/finish ownership. Ordinary hashing only |
| I24 Testing/diagnosis | [B3-37–39](../../guides/COMPOSITION_EXAMPLES.md), application fixtures | Boundary mutation, reporting exit policy and source/saved trap repair. B5 source/saved failure replay passed; human acceptance remains |

## Evidence reuse

Application implementation and its accepted checks are unchanged by this batch.
Reuse their exact delivery evidence, rather than rerunning six application suites
because a guide links to them:

| Delivery | Accepted PR / relevant evidence |
| --- | --- |
| B2 language/data | [#1016](https://github.com/sproates/panackelty/pull/1016), [record](idiomatic-b2-language-data.md) |
| B3 practical I/O | [#1019](https://github.com/sproates/panackelty/pull/1019), [record](idiomatic-b3-practical-io.md) |
| A1 site audit | [#1018](https://github.com/sproates/panackelty/pull/1018), [record](idiomatic-a1-site-audit.md) |
| A3 developer tasks | [#1020](https://github.com/sproates/panackelty/pull/1020), [record](idiomatic-a3-developer-tasks.md) |
| A4 work queue | [#1021](https://github.com/sproates/panackelty/pull/1021), [record](idiomatic-a4-work-queue.md) |
| A5 ledger | [#1022](https://github.com/sproates/panackelty/pull/1022), [record](idiomatic-a5-ledger.md) |
| A6 inventory | [#1023](https://github.com/sproates/panackelty/pull/1023), [record](idiomatic-a6-inventory.md) |
| A2 catalogue | [#1024](https://github.com/sproates/panackelty/pull/1024), [record](idiomatic-a2-catalogue.md) |
| Pacing correction | [#1025](https://github.com/sproates/panackelty/pull/1025), Linux/macOS crawler and four-worker capacity acceptance |

The B3 completion gate checks new/retained teaching sources directly. It reuses
the existing HTTP peer, named transcript runner and wrong-host TLS fixture. No
compiler, VM, package API or application implementation is changed. Earlier
performance and cancellation evidence remains scoped to those original workloads;
these new examples do not establish a wider performance or security claim.

## What remains

The [B5 independent agent batch](idiomatic-b5-replay.md) completed discovery,
adaptation, project creation/local dependency addition, packaging and failure
recovery across three tasks. The [installed-user batch](idiomatic-b5-installed.md)
adds archive installation, relocated named use, recovery, update and rollback for
two representative applications. The owner has now accepted all three selected\njourneys through guided walkthroughs; unaided human execution is not claimed. Existing wider installer
checks are reused, not relabelled as independent evidence.
Follow-up documentation review is separate from the initial unaided discovery.

GAP-001 public worker creation is resolved on next: GI#1013 implementation,
functional acceptance and the performance scope are complete. See the [owner acceptance](public-worker-pw6-acceptance.md#owner-acceptance-2-january-2027).
This adds no counted curriculum units and does not establish human replay.
GAP-007 now has Map key snapshots and optional lookup on next. GAP-006 now has checked Rat-to-Nat conversion
and a numeric-quantity stock replay on next; other checked conversions are not
implied by that delivery. A missing capability
is not silently accepted because an example documents a workaround. Review other
baseline observations during B5 rather than converting all of them into required
language changes. The owner still selects the first non-alpha release scenarios.

Website curriculum and application walkthroughs need release-specific handover
and publication approval. B5 also corrects publisher lock validation on `next`;
the live site and published alpha.20 toolchain are unchanged. No new release
allocation is made.
