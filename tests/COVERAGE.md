GI#170 primary-cause diagnostics: `tests/primary_cause_diagnostics.sh` covers one source/saved positive program and 17 rejection controls, including independent errors, named/default forwarding, mixed callback requirements and exact source positions. Baseline acceptance is unchanged; existing callback, Map, value and worker coverage is reused. [Evidence](../docs/roadmap/records/primary-cause-diagnostics.md).

GI#170 nested guarded Map diagnostics: the Map suite now has twenty negative controls and six source/saved fixtures. Nested values/arrays, keys, reverse conversion and callbacks retain rejection with source-positioned messages; proven and runtime-validated payloads retain acceptance. The former internal-message exception is removed. [Evidence](../docs/roadmap/records/map-guard-diagnostics.md).

GI#170 Map insertion: `tests/map_context.sh` covers six source/saved execution fixtures, fifteen negative cases, exact ambiguity positions, imported generic context and cold/warm/rebound cache reuse. Empty constructors cannot hide callback or State keys; permitted callback values remain valid. [Evidence and diagnostic limits](../docs/roadmap/records/map-context-inference.md).

GI#170: named/default callback inference now has six source/saved execution
fixtures, eleven safety/ambiguity rejections and cold/warm/imported-body cache
checks in `tests/named_callback_inference.sh`. Existing named/default, value
ergonomics and 21 nested-worker cases retain guard, effect and lifecycle coverage.
See the [bounded delivery record](../docs/roadmap/records/named-callback-inference.md).

GI#1013 PW3 native owners: `worker-nested-check` covers tree admission,
root scheduling, deadline inheritance, task-owned cancellation, retained outcomes,
sibling/message isolation, 128 retire/recreate cycles and 64 owners. Its instrumented
variant sweeps 43 allocation sites. The focused worker-pool route also retains
68 public worker cases and 22 streaming cases with the unchanged compiler seed.
[Boundary and evidence](../docs/roadmap/records/public-worker-nested-owners.md).

GI#1013 PW3 ancestor budgets: normal/instrumented channel tests cover nested
quota exhaustion, sibling isolation, ancestor closure, immutable ceiling checks,
65-record depth refusal and retained-value destruction after owner retirement.
Fault injection covers the new allocation/lifetime paths. The focused worker-pool
route retains snapshot/scope regressions and all 22 PW2 fixtures.
[Evidence and remaining work](../docs/roadmap/records/public-worker-nested-budgets.md).

GI#1013 PW2 browser candidate: browser #25 pins core `b200b7fb` and adds
WASI/native artifact equality for the exact streaming module pair, source-free
normal/failure execution, and Chromium/Firefox/WebKit streaming, empty drain,
error, typed cancellation and Stop/restart checks. [Acceptance ledger](../docs/roadmap/records/public-worker-pw2-acceptance.md).
Native pressure/reclamation evidence is reused; no browser queue-timing or
performance claim is made. Browser #25 merged as `5d204aa7` after required
PR run 53202212639 passed on head `b5ba5203`; PW2 gates are integrated.

GI#1013 PW2 streaming acceptance: `sh tests/worker_pool.sh` runs 22 source/saved
or controlled-clock fixtures, native channel tests, queue-pressure observations
and separate normal-build timing. It covers empty input, 1/2/4/16 transforms,
capacity 1/2/8, 40 retire/recreate cycles, missing/duplicate/corrupt results,
admission refusal, task failure, trap, cancellation and deadline under pressure.
Seven instrumented repetitions return to the loaded-program allocation baseline.
The focused `worker-pool` hosted route runs Linux/macOS without rebuilding the
unchanged compiler. [Evidence and limits](../docs/roadmap/records/public-worker-pool-acceptance.md).

# Specification coverage

GI#1013 PW2 public integration: the worker route now covers 68 public source/saved
cases, including the capacity-one producer/consumer, close/drain/release and stale
aliases, same-scope endpoint delegation (including retired endpoints in transit),
cancelled senders/receivers, byte/node/work/depth limits, private control and
construction refusals, direction/type errors and capability-result escapes.
Independent generic-default coverage guards the compiler correction exposed by
`channel[Nat](scope, capacity: 1)`. Native mutation tests exercise the channel
operation contracts; native endpoint tests reject foreign-scope and wrong-direction
transfers while ordinary snapshots still reject endpoints. One-step channel
completion/cancellation replays restore live allocations/bytes, and the public
channel artifact runs through the allocation-failure sweep. See the
[integration record](../docs/roadmap/records/public-worker-channel-operations.md)
for the narrower delivery boundary and remaining PW2 acceptance.

GI#1013 PW2: `tests/unit/vm/worker_channels.c` checks the native registry and
shared root/channel snapshot limits, ordinary typed payload rejection, foreign
and stale identities, close/drain/Busy release, 256 retirement cycles, aggregate
operation pressure, cancellation on both sides of commitment, retained aliases
after channel/scope destruction, lazy scope attachment and normal/cancelled
scope completion. Fault injection covers all 20 registry/send allocation points
and six owner-attachment points with live-count/byte restoration. A 32-channel
workspace observation distinguishes shared traversal storage from per-channel
headers. `tests/worker_foundation.sh` runs these alongside retained PW1 cases.
This is a [native foundation](../docs/roadmap/records/public-worker-channels-foundation.md),
not public channel or streaming-pool acceptance.

GI#1013 PW1: the [final acceptance ledger](../docs/roadmap/records/public-worker-pw1-acceptance.md)
maps the six gates to 46 public source/saved cases, retained native contracts and
controlled one-step deadline/lifecycle replays. Public scope/spawn calls now reject
known capability-containing results after inference; generic forwarding tests retain
runtime refusal. The focused worker route also reports bounded native timings and
instrumented allocation/teardown measurements. This is scoped-task acceptance,
not completion of channels, nesting, host-service ownership or the whole programme.

GI#310 B5 installed-user replay exposed GAP-010: a stale present lock on a
dependency-free application passed packing but failed recipient restoration.
`tests/application_pack_lock.sh` covers absent/current/stale/refreshed locks,
unchanged lock and absent outputs on refusal, and corrected-archive restoration.
The publishing suite includes it; `application=pack-lock` selects only this
regression and documentation/workflow checks on Linux/macOS. The
[replay record](../docs/roadmap/records/idiomatic-b5-installed.md) distinguishes
independent installed-agent evidence from the focused correction checks.

GI#310 B3 composition uses `tests/composition_examples.sh` for exact source/saved
transcripts, controlled HTTP stream/body and TLS cases, gzip failure/ownership,
boundary-test mutation and source-diagnostic repair. The [current ledger](../docs/roadmap/records/idiomatic-coverage-current.md)
separates 67 teaching units from application and independent B5 acceptance.
The manual `application=composition` profile selects Linux/macOS only.

GI#310 B2 has a [24-unit language/data assessment](../docs/roadmap/records/idiomatic-b2-language-data.md)
and focused source/saved transcript checks in `tests/language_data_examples.sh`.
Eight new programs cover JSON round trips/schema/errors, port default/recovery,
exact formatting, grouped orders, pattern exits and record updates. Inventory
mutations protect the new registrations. The manual profile's
`language_data_examples` route checks Linux/macOS without full verification.
GAP-008 subsequently received its focused compiler correction in PR #1017;
GAP-006/007 remain separate API proposals.

GI#136 native failure capture has focused `failure-capture` selections in the
native module and allocation-fault binaries. They cover bounded instruction/call
coordinates, pre-entry and call-setup failure, sticky/reset behaviour, async
completion, nested-bytecode lifetime and separate task ownership. Normal and
address/undefined-sanitized runs pass. These are internal capture contracts;
source-map integration and public diagnostics remain open. See the
[implementation record](../docs/roadmap/records/runtime-failure-capture.md).

Release-efficiency tooling has focused checks separate from language validation.
`tests/release_evidence.sh` exercises receipt identity, producer/profile, exact
check coverage, expiry, malformed types/JSON, UTF-8 and input bounds. It does not
establish live positive acceptance or permit publication.
`tests/release_evidence_transport.sh` exercises acquisition with the GitHub boundary
replaced: exact source/run/attempt, ordered job steps, pagination, producer labels,
expired/changed artifacts, digest and inventory checks, metadata refresh and failure
preservation. Producer fixtures check pristine inputs, snapshot-only operation
and a cleared validation environment; the actual `make check` boundary is replaced
and no fixture capture is uploaded. The same suite exercises the production
release selector: blank/tag inputs select fresh validation; authenticated matching
evidence selects reuse; partial identifiers, wrong refs, network failure, skipped
producer checks and changed environments produce no successful selection. Reuse
does not execute `make check` or create a new capture. Workflow contracts preserve
the publication dependencies and keep reuse audits separate from producer records.
`tests/release_package_acquire.sh` exercises both platform archive paths with a
mocked GitHub boundary: exact bytes, original-build and attempt identities,
source/provenance/checksum checks, skipped checks, expiry, inventory bounds,
network/write failures and preservation of existing outputs. Workflow contracts
and `tests/release_delivery.sh` exercise independent platform inputs, exact asset
staging and attempt-isolated signing/publication downloads. No native build or
signing is performed by those fixtures; live archive acceptance remains pending.
Unpublished-rehearsal fixtures require all producer identities, reject fresh
validation/package modes, and verify that corrupt assets cannot produce a success
summary. Workflow contracts check the read-only rehearsal job, publication
exclusion and disabled fresh-work steps. Real signing and live producer reuse
remain outside fixture acceptance.
`tests/http_tool_pilot.sh`
uses published alpha.17 and an isolated home to cover independently packaged HTTP
installation, serving, errors, relocation, update, rejected-update preservation,
rollback and uninstall. The manual Installed toolchain checks `release_pilot`
mode runs these on Linux/macOS without core builds. See the
[timing and acceptance record](../docs/roadmap/records/release-boundaries-and-validation-reuse.md#first-implementation-batch-23-december-2026).

HTML document, end-tag recovery, foundation and worker/crawler validation use the
[bounded group runner](README.md#html-and-crawler-validation-scheduling).
All behavioural assertions, corpora, error paths and oracle mutations are
retained. A single prepared HTML program imports 54 test/generator/ownership modules.
CLI cases execute separately through source and saved bytecode; native ownership
consumes its typed result, and privacy retains both compile-failure checks. The catalogue,
product and identifier application matrices execute from prepared bytecode,
with explicit source success/failure integration cases. Direct leaf scripts
and `RUNTIME_VALIDATION_PREPARED=0` retain standalone HTML entry-point compilation
for relevant compiler investigations. Scheduling contracts check all 46 units exactly once, serial and
parallel operation, failure propagation and cache/fixture isolation. Real-compiler
contracts prove that alternating entry points can reuse compilation while changed
dependencies and invalid programs remain observable. These are harness changes,
not additional parser conformance or language coverage claims.
The eight foundation suites share immutable programs and generators. Their
changed generated reference fixture is still compiled independently, while
real-site projects keep their project source/saved checks. Explicit `html` and
`foundations` selections have independent inventories and failure tests.

Developer-tools acceptance covers configurable `*`/`?`/`**` matching, sorted
include/exclude discovery and symlink/limit policy; subprocess arguments, streams,
exit/signal/spawn errors and timeout cleanup; and clean/repeat/changed/failing
builds with atomic per-file output and separate roots. Complete source/saved runs,
pattern fixtures and packed-project relocation provide behavioural evidence. See
[the delivery record](../docs/roadmap/records/developer-tools-examples.md).


HTML/crawl documentation acceptance extracts the complete guide programs into
generated projects and checks source and verified saved-bytecode output against
independent local fixtures. `html_crawl_docs.sh` covers decoded text, empty
selection, invalid UTF-8/URLs, duplicate discovery and robots denial. Existing
handbook and catalogue suites cover the linked nested-section and structured
export applications. See the [public-surface inventory](../docs/internals/HTML_CRAWL_DOC_COVERAGE.md).
These checks establish repository example behaviour, not website rendering or
published-version installation acceptance.

Manager permission batching retains per-path type/ownership/link checks and tests
unsafe modes at every argument position, missing records, wrong types, symlinks,
empty batches and failed permission probes. Existing protected-entry, migration
and installed lifecycle tests exercise the grouped callers.

The joined install/run acceptance uses separate author/consumer homes, a real
packaged runtime, fresh-shell PATH discovery, the complete documented stateful
HTTP program, archive publication, named dispatch from another directory,
update/rollback and offline repair. Failure preserves working output. Bounded
asset and direct-VM timing fixtures report costs without claiming acceptance.

HTTPS application acceptance covers explicit offline URL/digest selection,
same-pin updates, cached locked remote dependencies, zero connection assertions,
missing/wrong pins and URL refusal, recovery-copy fallback, altered-copy refusal,
idempotence and expiry after cleanup. The source CLI and relocated installation
run the same controlled TLS fixture. See the
[offline source record](../docs/internals/APPLICATION_OFFLINE_HTTPS.md).

Dependency preparation adds ten focused CLI groups repeated through a relocated
installation, plus HTTPS/Git integration cases for automatic pinned restoration,
offline refusal and shared-pin conflicts. These include interruption boundaries,
external edits, invalid project selection and exclusive process coordination.
The three new package-policy modules are explicitly unmeasured in the bounded
source corpus; [the delivery record](../docs/internals/PROJECT_PREPARATION.md)
describes their functional evidence without claiming a coverage percentage.

Project creation adds five end-to-end groups, repeated through a relocated
installation, plus protected-runtime creation and bundled-command checks.
`project_init.panack` is explicitly unmeasured in the source coverage corpus;
functional evidence is recorded in [project creation](../docs/internals/PROJECT_CREATION.md).

Application publishing coverage adds six source/pack/Git integration groups,
relocated installed publishing and directory installation, and manifest file-list
validation. `application_sources.panack` is explicitly unmeasured in the bounded
coverage corpus; these functional checks do not imply a line-coverage percentage.
See [acceptance evidence](../docs/internals/APPLICATION_PUBLISHING.md).

The report inventory explicitly accounts for the application metadata,
application installation and toolchain version-ordering modules as unmeasured
in the bounded source-execution corpus. Their package-tool and installed
lifecycle checks provide functional evidence without a coverage percentage.
Existing measured files, exclusions and assertion sessions are unchanged.

Protected-entry coverage now includes installed public launchers, protocol-2
migration, exact pre/postcommit recovery, unknown-record preservation,
already-admitted mutation races, OS admission release and atomic marked-lock
publication. Runtime retirement tests cover retained roots, explicit intent,
before/after-move retry, changed survivors, tombstone reinstallation and failing
application inventories. See [focused evidence and limits](../docs/internals/PROTECTED_ENTRY_COORDINATOR.md).

Exact update and rollback coverage adds no-op history, retention intent, current
application preservation, downgrade refusal, selector/projection faults and
concurrent selection revalidation. The pure version-order probe has 18 assertions.
Protected runtime removal is covered above; published-release interoperability remains open.

`toolchains.sh` covers exact-version install/use/list, official and local receipts,
offline hits/misses, explicit retention, pin/history preservation, executable-mode
and content corruption, shared locks, retained legacy listings, projection-file
preservation and conflicting/unsupported releases. See the
[acceptance limits](../docs/internals/EXACT_TOOLCHAIN_COMMANDS.md).

`manager_generation.sh` covers shared runtime/application publication, migration,
core leases, versioned dispatch, conflicting release identity and retry,
interrupted completion and stale-reader/legacy-installer races. See the
[scope and limits](../docs/internals/SHARED_MANAGER_FOUNDATION.md). It uses real
installed artifacts in temporary homes; published-version interoperability remains a release gate.

`application_admission.sh` exercises the adapter without bootstrap filtering:
current and distinct pinned generations, malformed/duplicate/oversized registries
with correct digests, damaged digests and legacy storage. Protocol-3 fault
injection changes the registry after initial admission and requires fresh
refusal under invocation/listing and mutation gates. This covers the removal of
duplicate checks within a phase without caching results across those gates.

Application installation has [focused acceptance](../docs/internals/APPLICATION_INSTALLATION.md)
for local/HTTPS archives, publisher locks, command collisions, failed publication,
concurrent mutations, complete revision integrity, caller process behaviour and
execution across uninstall. Relocated installed-toolchain coverage verifies the
real Makefile inventory. The [lifecycle suite](application_lifecycle.sh) adds
updates, previous-revision retention, interrupted-deletion recovery, altered
retirement contents, signal delivery and uncertain supervisor death.
The [independent HTTP suite](http_command_ownership.sh) covers official command
ownership, opt-in and bundled recovery, exact retained-copy repair, immutable
release receipts, failed publication, and installer/toolchain compatibility.
It also deletes/corrupts both HTTP payload copies and reconstructs a locked-dependency
application from a local TLS publisher fixture with its pin, runtime and history intact. Negative cases
cover unavailable or changed release metadata, archive mismatch, missing runtime
or record, symlinked/altered control files, offline refusal and failed activation.
Only the test distribution redirects the fixed official archive request to the TLS
fixture; production has no publisher-override switch.
[Local TLS extraction](http_release_transport.sh) verifies the official preparation
path without granting ownership to a local URL. The metadata unit fixture rejects
drafts, other publishers, mismatched versions/assets and malformed identities.
See [acceptance limits](../docs/internals/INDEPENDENT_HTTP_TOOL.md).
The [HTTP publication fixture](http_tool_release.sh) assembles tracked source,
locks the vendor closure and tests extracted saved-bytecode serving. Mocked GitHub
writes cover create-only publication, existing tags/releases, API ambiguity,
changed uploaded digests/targets and invalid invocation context. Workflow contracts
require both platform checks, producer-bound digests, attempt-specific artifacts,
main-only explicit publication and no core rebuild in release jobs. These tests
do not claim real GitHub publication or published-runtime interoperability.
The [recovery suite](application_recovery.sh), also run through relocated installed
artifacts, covers offline exact repair, repeated rollback, complete command sets,
damaged/missing originals and recovery copies, legacy no-op, collisions, failed
activation, interrupted recovery deletion and live assets. Managed tests cover
generation publication and runtime retention using verified recovery metadata.
Protected-entry and installed acceptance also cover invocation lifetime locks,
live orphan/descendant refusal, direct-source/project/named-tool recovery, old
bootstrap fallback and refusal of older runtimes without descriptor discipline.
Native fault tests interrupt record archival and race normal cleanup against
recovery; project stdin tests retain the lifetime descriptor through preparation
and compilation. See the [contract](../docs/internals/INVOCATION_RECOVERY.md).
Other-runtime acquisition and root Git sources have focused toolchain/publishing
coverage; clean supported-platform release acceptance remains open.

Installer foundation checks run through `make installer-check`: existing verified
download/rollback cases, Bash/zsh PATH configuration, shell/ZDOTDIR changes,
quoted paths, local archives, abrupt interruption and failed-lookup rollback.
On macOS arm64, [package tests](macos_installer.sh) build/expand a real unsigned
product package and test its scripts in a disposable filesystem, including
restrictive build permissions and isolated first use. This does not establish
signed Gatekeeper, graphical installation or real administrator acceptance.

Nightly harness controls cover the exact comparison-source allowlist, excluded
unlisted/cache/symlink cases, required native tools inside the isolated PATH and
failure-phase/output/status reporting for catalogue and lifetime fixtures. These
checks include a clean temporary checkout. Project launcher controls reproduce
and prevent lost background-child stdin under `dash`, covering file/pipe bytes,
EOF, closed input, cache dispatch and child failures. The manual crawl-regression
profile covers the affected nightly platforms; PR #922 records its exact-source
hosted result separately from full-nightly acceptance.

The [crawl lifetime gate](crawl_lifetime.sh) runs eight 32-page concurrent crawls,
deterministic handler/sink/finalisation/request-limit outcomes and a fresh recovery
crawl in one process. It checks exact retained records, delivery/frontier counts,
closed registries, one finaliser, HTTP request totals and overlap. Source/saved
transcripts agree; acknowledged checkpoints record held/released RSS without
treating resident allocator storage as proof of live memory or a leak.

Prepared navigation now has an independent oracle for every parent, child and sibling link across 32-slot and 1,024-slot table growth. The [recovered-preparation suite](html_recovered_preparation.sh) retains template isolation, recovered/deep ordering, exact work and storage boundary checks alongside the new case.

The opt-in [extraction scale profile](html_extraction_scale.sh) checks every ordered four-field record for 128, 512 and 1,024 generated cards through the public HTML API with unchanged limits. Saved-v10 checks include a deliberately wrong oracle. Optional Beautiful Soup/Parsel comparisons and whole-process RSS are evidence, not normal CI timing gates or general conformance claims.

The [real-site gate](html_real_sites.sh) checks four pinned production response
bodies from three origins. Hand-written title/heading/href/absolute-URL records,
input caps and a deliberately wrong expected record run in source and saved v10.
Normal runs are offline; the fixture's explicit capture mode supplies separate
bounded native HTTPS/robots/pacing/discovered-link evidence. Optional external
parser comparison is recorded separately and does not establish full DOM equality.

The [catalogue application gate](crawl_acceptance.sh) checks typed pagination,
cyclic/repeated links, redirected starts, exact CSV records, robots exclusion,
retry recovery, actual request overlap, Unicode/quoted/multiline fields, missing
fields and invalid UTF-8 in saved v10. Separate source cases retain successful
CSV extraction/server statistics and invalid-input JSON Lines failure. A causally gated later failure
checks retention of a row already written to stdout. Template decoys precede
visible fields so exclusion is observable. External Beautiful Soup/Scrapy
comparison is optional and does not add normal CI dependencies.

The wider tree adapter checks all 115 cases in pinned `tests2.dat`/`tests6.dat`
(102 documents and 13 fragments), in both scripting modes. These include 17
previously selected frameset documents. Full-tree comparison now retains doctype
public/system identifiers, with independent serializer controls for empty, missing
and wrong values. Source and verified saved-v10 checks exercise deliberately
wrong document and fragment expectations. Historical diagnostic strings are not
compared. See the [wider conformance record](../docs/roadmap/records/html-wider-conformance.md).

The pinned document-tree corpus selects 109/112 complete trees. The three
exclusions are historical processing-instruction expectations, covered by the
separate 124-tree current corpus. New stray `image`/`plaintext` end-tag checks
exercise strict mode, diagnostic caps/spans, early document phases and two
complete body/table closing-tag sweeps.

The fostered-table profile now enforces the unchanged 16,777,216-unit allowance
at 512 rows, complete-tree parity, exact-budget success and one-short failure.
Topology tests independently account for eight ancestor inspections and 48 output
copy units in the six-node remapping sample, alongside malformed/detached forest
and reordered-ID checks.

Registered route capture tests cover records/arrays, escaped generic factories,
named-handler coexistence, concurrent dispatch, cancellation, State and nested
callable rejection, shared byte limits and partial-copy rollback. A native probe
mutates the original capture and destroys the registry before running its page,
checking snapshot isolation and frame-owned lifetime. The catalogue example
uses captured selectors in both source and verified saved-bytecode execution.

Concurrent crawling adds a two-request HTTP rendezvous, serial-sink and one-finalisation checks, ordered reports, 1/16-context boundaries, partial-admission rollback, completed-peer preservation, deadline/uncertain-write cases, typed signature negatives, verifier mutations and two-request cancellation with descriptor balance.

Pacing checks use client elapsed time for complete retry/batch sequences rather
than server receipt gaps. A deliberately delayed first server observation covers
the former false failure. The native fault-test clock checks exact admission
boundaries, nanosecond rounding, shared callers, repeated waits and late callers
without depending on host scheduling. Server gaps remain failure diagnostics.

The linked-page gate adds URL resolution/identity and frontier bound assertions, a 512-URL duplicate/drain workload, cyclic source/saved traversal, explicit capacity stop, later-page partial output, redirect refusal and relocated package resolution.

The source crawl bridge adds ordinary/saved invocation, async sink outcomes,
finalisation, deadline and admission cases. Native embedding probes check grants,
foreign completion rejection, sink HTTP cancellation and verifier mutations.

The crawl HTTP-worker gate exercises real fetching/parsing through captured typed
routes, native transport grants, denied/late/foreign grants, child non-inheritance
and cancellation/deadline cleanup. Source/saved output and wrong-context rejection
are covered by the focused launcher. The single-page invocation cases also check
first-stop preservation, exact handler result admission, copied UTF-8 sink
diagnostics, and finalisation failure after successful delivery or earlier failure.

Live HTML extraction adds a complete source workflow and fourteen verified
saved-v10 HTTP scenarios using a local Panackelty server, including empty
selections, exact UTF-8 output boundaries and bounded failures.

Recovered-page preparation adds five groups for complete 512/1,024-row
extraction, template isolation, exact work/storage boundaries and independent
breadth-first-to-preorder oracles at strategy boundaries, plus a deeply reordered
arena that avoids document-depth assembly recursion.

HTML package acceptance checks installed inventory, local dependency locks,
source and verified saved-bytecode extraction, unexported-module rejection and
opaque-field/constructor rejection outside the checkout. The archive smoke
suite owns relocation acceptance; existing component assertions remain intact.

Opaque-record coverage checks owner access and external rejection through aliases,
re-exports, contextual literals, updates and destructuring. It also checks public
guard validation without leaking field access into caller code, compiler-cache
invalidation, library/explanation/source-map tooling, generic conversions and
source/saved-bytecode behaviour. Native fixtures cover malformed `OPQ1` metadata,
nested display redaction, retained snapshots and hidden-field snapshot eligibility.
See the [implementation record](../docs/roadmap/records/opaque-record-implementation.md).

Select/option recovery adds eight groups for complete trees, ordinary children,
omitted endings, nested/input recovery, separators, scope and resource limits.
The focused native runner contains 369 assertions; 66/112 pinned trees are now
selected (46 exclusions). Full-field option profiles and complete extraction
transcripts run in source and saved v10, with wrong-oracle controls. See the
[select/option record](../docs/roadmap/records/html-select-option-recovery.md).

Form/input recovery adds seven groups for pointer identity, scope, retained
descendants, table forms, hidden matching, formatting and resource boundaries.
The focused native runner now contains 361 assertions. The pinned tree selection
remains 63/112 (49 exclusions); complete extraction and retained source/saved
controls accompany the slice. The [form/input record](../docs/roadmap/records/html-form-input-recovery.md)
links the focused native evidence without changing published coverage policy.

Foster recovery adds six groups for complete trees, text merging, ordered
insertion, formatting/adoption, nested tables, lexical diagnostics, provenance
and resource bounds. The focused native runner contains 354 assertions and the
pinned selection is 63/112 (49 exclusions). Complete extraction and full-node
source/saved profile oracles accompany the slice. See the
[foster-recovery record](../docs/roadmap/records/html-foster-recovery.md).

Structured tables add eight groups covering captions, columns, sections, rows,
cells, omitted wrappers, nested contexts, formatting isolation and resource
boundaries. Source/saved tests include five-link extraction and complete-node
profiles with wrong-oracle controls. That checkpoint contained 348 native
assertions and selected 55/112 trees with 57 exclusions. See the
[table delivery record](../docs/roadmap/records/html-table-structure.md).

The preceding formatting-marker slice added seven groups for applet/marquee/object and buttons, with
complete nested trees, scope barriers, adoption interactions, strict resource
precedence and a mutation-sensitive failure offset. That checkpoint contained
340 native assertions and selected 47/112 trees (65 exclusions). See the
[marker delivery record](../docs/roadmap/records/html-formatting-markers.md).

Adoption recovery adds six groups for complete subtree moves, fourteen formatting
names, nested-anchor/nobr ordering, inner-loop eviction, bookmarks, repeated and
eight-pass recovery, text edits, source provenance and resource limits. The pinned
tree selection grows to 41/112, with 71 exclusions. The focused native runner
contains 333 assertions. See the [adoption record](../docs/roadmap/records/html-adoption-recovery.md)
for final validation and scope; marker contexts remain open.

Formatting reconstruction adds ten groups covering the supported-name pair
matrix, all ordinary inline closure families, structural recovery, clone resource
limits, equivalent attribute sets, original provenance and extraction. Complete
source/saved profiles exercise 32/128/512 repairs with a wrong-text oracle.
Upstream tree cases 53 and 58 expand the pinned selection to 22 of 112; the 90
remaining cases are excluded. The focused native runner has 327 assertions.
Full adoption and marker contexts are not claimed. See the
[F1 delivery record](../docs/roadmap/records/html-formatting-reconstruction.md).

Ordered tree repair adds ten source/saved groups and complete-output profile
controls at 32/128/512 nodes. These cover activation of noncontiguous parents,
subtree and child moves, sibling order, detached allocation, reciprocal forest
checks, remapped parent/depth output, source provenance and extraction. Exhaustive
insufficient insert budgets and late compound failure check atomic results.
The focused native runner now has 317 assertions. The unchanged ten HTML parser
suites reuse the `2d5fe0b3` evidence retained in the prior topology delivery;
parser production code has not changed. See the
[repair record](../docs/roadmap/records/html-tree-repair.md) for current validation.

Ordered-text tests cover arbitrary update order against an independent map oracle,
explicit UTF-8 work charges and linear 8/16/32-document work growth. The old parser
fails exactly the new scaling assertion. The structural suite now has 22 groups;
the new internal text-edit module is included in focused production coverage.

Deferred text tests cover multiple pending nodes, element barriers, late body
coalescing across a root comment, exact node/output capacity, final work-budget
failure and strict EOF precedence. The earlier deferred-update slice added five groups.

Indexed-attribute regressions check all 32 first-match positions, exact baseline
work budgets, ordered first values, unequal-length Unicode names and complete
work-limit errors during duplicate comparison in strict and permissive modes.
The attribute suite now has 22 groups; the optional scaling profile verifies
long-name attributes and split whitespace outside the timer.

The structural suite adds an exact text-parent/coalescing tree and a deterministic
16/32/64-section work-scaling check. The original fourteen structural groups pass after
bounding sibling scans at the parent; the same suite against the baseline fails
exactly the scaling assertion. The optional saved-page profile also measures
recovery-heavy inputs and verifies their tree and diagnostic count outside timing.

The [end-tag suite](html_end_tags.sh) adds ten generated groups for scoped
structural endings, ignored absent targets, implied p/li endings, original
diagnostic order/positions, strict/capped recovery, EOF and resource boundaries.
The pinned tree adapter now selects sixteen cases, including six original EOF
trees; its wrong-oracle control remains required. A saved-page recovery fixture
keeps two links and reports three diagnostics.

The [page-structure matrix](html_page_structure.sh) adds six generated assertion
groups covering eighteen semantic containers, nine body void names, horizontal
rules, pre/listing initial tokens, exact tree parentage, independent resource
limits and explicit unsupported repair. Source and verified saved bytecode must
agree. The semantic saved-page fixture extracts five links through containers,
void elements and preformatted markup.

Attribute recovery adds twenty focused groups for complete ordered attributes,
duplicate retention, malformed names/values, end-tag emission, strict/capped
diagnostics, original positions and temporary/work/count limits. The
[attribute corpus](html_attributes.sh) checks 266 accepted and 24 explicitly
unsupported upstream cases, accounts for 1,316 excluded cases, and requires a
wrong oracle to fail in source and verified saved v10. Saved-page extraction
keeps the first duplicate href and reports all four fixture diagnostics.
See the [delivery record](../docs/roadmap/records/html-attribute-recovery.md).

Tag-opening recovery adds invalid starts, EOF-before-name, ignored empty end tags
and bogus comments with strict/capped diagnostics, original positions and bounded
assembly. The [opening corpus](html_open.sh) checks four upstream cases and
explicitly excludes 65 cases concerning other states, with a wrong-oracle control.

Script-data coverage adds ordinary, escaped and double-escaped boundaries, inert
content, tree contexts, strict/capped NUL and EOF diagnostics, positions and limits.
The [script corpus](html_script.sh) accounts for 19 accepted, three explicitly
unsupported and 18 inapplicable cases, in source and saved v10 with a wrong oracle.

The text-element slice adds title/textarea/style/xmp mode boundaries, leading-LF
handling, NUL/EOF recovery, strict diagnostics, original offsets and exact limits.
[Text-mode corpus checks](html_text.sh) use pinned upstream data and a Panackelty
JSON adapter: eleven accepted, one explicitly unsupported and twelve classified
inapplicable states, with a deliberate wrong expectation required to fail.

The [JSON checks](json.sh) run 88 focused assertions, all 318 pinned JSONTestSuite
cases and a file-inspection program in source and verified v10. They assert exact
values, Unicode, duplicates, source offsets, limits and independent calls. The
[corpus policy](fixtures/json/README.md) records every implementation-defined
outcome and the stricter duplicate-key policy. An intentionally wrong expectation
must fail exactly once. [Relocated installation checks](json_installed.sh) pass
the same focused tests and example outside the source checkout. This is parsing
coverage, not acceptance of JSON encoding or typed decoding. The new module and
HTML generator support remain unmeasured in the source-coverage collection;
all 86 report-integrity checks pass after inventory updates.

The [HTML document tests](html_document.sh) exercise 148 focused contracts plus
the saved-page extractor in source and verified v10. They cover explicit and omitted structure,
attributes, references, RCDATA, tree relationships, limits, extraction and rejection
of unfinished HTML constructions. The [reference corpus](html_references.sh) additionally checks all 2,231 pinned
names in text and attribute contexts (4,462 assertions per execution mode) and
requires a deliberately wrong expected value to fail. Numeric recovery, legacy
attribute exceptions, quirks mode and strict diagnostic order have focused tests.
The project fixtures are not upstream tree-corpus
conformance. The new sources remain explicitly unmeasured in coverage collection.
The preceding 55-test batch passed full local validation in 1,137 seconds at
`5b4fc884`. The expanded batch passes focused local validation and all applicable hosted
checks at `b1f630df`, with 86 coverage-integrity tests passing. Its broad local
run was stopped; no full-suite result is claimed.

The internal [HTML tokenizer checks](html_tokenizer.sh) run 40 focused contracts
and 198 pinned upstream comment cases through source and saved-v10 CLI execution.
They cover comment recovery, original UTF-8/scalar positions, strict error order,
diagnostic truncation, resource limits and oracle sensitivity. The
[fixture record](fixtures/html_tokenizer/README.md) distinguishes the 183 cases
with diagnostic expectations and the explicit coordinate conversion. This isn't
full HTML tokenisation or tree-construction coverage. Full local `make check`
passed in 1,149 seconds. The HTML sources are explicitly unmeasured in the source
coverage manifest; all 81 report-integrity checks pass after that inventory update.

The [installer transport regression](installer_retry.test.cjs) exercises the
actual download function against a local HTTP/2 TLS peer with real curl. It
checks transient recovery, permanent-error rejection, bounded exhaustion and
replacement of failed response bodies. The installer harness separately covers
integrity checks and preservation of the installed toolchain after failures.

The [seed refresh tests](seed_refresh.sh) reject a legacy stage even when
the verifier accepts it. The [probe harness](unit/harness/probes.sh) checks
that changing output format invalidates a cached compilation. The
[nested compiler test](coverage_compiler_session.sh) registers the
checked-in v10 compiler with its source inventory. It checks execution
counts for both compiler entry points and the unused aggregation command.
The [baseline collector](../scripts/source_coverage_baseline.cjs) checks
the plan against the v10 seed and requires the instrumented compiler
to reproduce the checked-in v10 seed.

The [launcher tests](unit/harness/typed_writer.sh) inspect the generated
version bytes, reject v9 rollback and invalid selections and check
that a numeric digest handle cannot close a typed context. The HTTP
listing test checks native v10 instructions for reachable operations
and compares the full listings from the launcher and direct compiler.
The native HTTP package test constructs typed writer and connection handles
from the verified function signatures. State tests check generic payloads
through direct calls, relays, closures and edits to a cached helper’s caller.
The source and saved-program fixtures cover imported guard predicates,
the async test reader and unqualified constructor names in v10 output.

The [cached assembly tests](../docs/roadmap/records/balanced-cached-assembly.md)
check the header without records, out-of-order inputs, transitive core
dependencies and unused records. Unequal payload lengths exercise both
even and odd partitions. Existing fixtures compare cached and fresh
output byte for byte.

Typed variant matching tests exercise consecutive arms with a subject
that owns the last reference to its type. They cover foreign owners,
a different declaration, wrong value kind, invalid expression and arm
indices, equivalent generic applications with distinct expressions,
budget closure and complete release of schema charges. Checked variants
and snapshot copies keep the name and local index together. Tests match
a copied second variant against both the first and second arms.

The native result classifier tests pin all six operation IDs and reject
null, empty, truncated, single-byte substituted and extended names.
Typed native execution also tests malformed result identities, ownership
and allocation rollback. Schema call tests cover generic ownership and
partial parameter and result construction.

Structural checks cover the exact work counter at each step of scalar
set and nominal map validation, including early mismatch, missing stamps,
null entries, odd lengths and limits reached during handle comparison.

Nominal handle tests distinguish an empty record from an uninhabited
enum and exercise a sparse enum after dropping the caller's owner reference.
They check snapshot eligibility and matching after budget closure and
verify the final budget balance.

The schema call tests exercise dense tables, missing IDs and sparse tables.
A valid ID that indexes a different contract must resolve to the correct
slot and enforce that slot's generic arity. See the
[lookup comparison](../docs/roadmap/records/typed-call-cost.md#product-comparison).

Packed named-value tests cover independent name copies, differently sized and
UTF-8 field names, repeated children, nested lifetime, empty records/variants,
ordinary closure cleanup and impossible counts. Fault tests require exactly one
allocation, unchanged child references/live allocations on failure, balanced
cleanup and overflow rejection before allocation. Existing typed/untyped
constructor sweeps pass. The console-read fault sweep now verifies actual
allocation coverage rather than a historical minimum allocation count; recovery
and leak assertions remain. Full canonical validation passes in 1050 seconds;
see the [packed-storage record](../docs/roadmap/records/packed-named-value-storage.md).

Empty-array member checks are compared with explicit public resolution and
runtime validation across core, nominal and nested element contracts, missing
and live handles, tight budgets, null/mismatching/populated values and work-limit
boundaries. Allocation-fault tests require eligible checks to allocate nothing
and preserve ownership/budget state. Mutations disabling that path or changing
its work charge are rejected. Full canonical validation passes in 1217 seconds;
see the [specialisation record](../docs/roadmap/records/empty-array-member-specialisation.md).

The typed-origin fixture checks [unique functions in emitted name order](../docs/roadmap/records/typed-function-ordering.md),
mapped/unmapped artifact equality, complete ordered
PC coverage against native disassembly and nearest source spans across imported
modules, generic widening, closures, matches, loops, early exits, callbacks and
awaited calls. Generated epilogues are labelled; saved execution survives source
removal. The subsequent public typed map tests add exact replay, forward/reverse
lookup, imports, Unicode, generic bodies, closures, ambiguous selectors, stale
sources/artifacts/maps and inspection failure without publication. Parser tests
reject incomplete, duplicate and non-dense listings and invalid UTF-8; native
stdin inspection checks listing equality and invalid/oversized input rejection.
Both updated compiler fixed points, origin/parser probes and all six launcher
groups pass under v9 and v10. Canonical make check passes in 1157 seconds; see the
[replay validation record](VALIDATION_PROFILE.md#gi789-typed-source-map-replay-12-december-2026).
The earlier origin-capture checkpoint includes a parent-overwrites-child negative control,
compiler fixed points and canonical make check (1199 seconds) pass. See the [validation record](VALIDATION_PROFILE.md#gi789-typed-source-origin-capture-12-december-2026).

The production typed-writer harness covers rejection of a digest-valid v9 cache entry, cold/warm and
edited builds, invalid input without publication, resolved local dependencies,
exact source/saved output and typed source-map replay through the panack launcher. The added sixth group checks typed source/saved disassembly equality,
source-free inspection, composite/generic schema operands, no execution, invalid
input and v9 rejection, and temporary-file cleanup. The native renderer unit
checks all 37 opcodes, each constant kind, control/NUL escaping and output failure.
All six launcher groups pass with both v9- and v10-hosted compilers. The renderer
also passes ASan/UBSan; a deliberate constant-truncation mutation fails its test.
Canonical make check passes in 1207 seconds for this disassembly change.
The edited-build group also covers transitive invalidation, reuse of one
sibling, newly reachable code, shifted type indices, a truncated snapshot
and rejection of an invalid pure caller. Each successful edited artifact
must match a fresh build byte for byte. See the [integration record](VALIDATION_PROFILE.md#gi789-production-writer-integration-12-december-2026)
for both fixed points, the refreshed v9 seed and full-suite validation (1158s).
Indexed and typed compiler watchdog phases retain deadlines, with real-stall,
recovery and phase-mapping mutation coverage. Anonymous interpolation lexing now
remains within its enclosing parser's allowance, with no deadline renewal and
checks for unmatched events and missing identities outside parsing.

The [selected synchronous worker file backend](../docs/roadmap/records/worker-application-completion-acceptance.md#selected-synchronous-file-backend-contract-12-december-2026)
adds ten source-free real-file scenarios to the eighteen controlled application
cases. Normal and supported ASan/UBSan checks pass. Physical file contents,
exclusive creation, negative Ack, finalisation, cancellation boundaries and
stream closure are checked independently of the owner ledger. Truncation and
readback-bypass mutations are rejected. Canonical make check passes in 1173 seconds.
This establishes the selected synchronous contract, not fsync durability, atomic
batch publication, crash recovery or asynchronous host cancellation.

The [fixed typed workload comparison](VALIDATION_PROFILE.md#gi789-typed-order-performance-comparison-11-december-2026)
retains twenty successful fresh-process cells with exact oracle outputs and
worker accounting. All four measurement branches also pass untimed normal and
supported ASan/UBSan checks. This validates the reported fixed-batch evidence,
not performance acceptance, per-record latency, copy-cost attribution or multicore
execution. Original zero-cell guard failures and the serial-alias fixture mistake
are retained.

The isolated [cooperative order preflight](VALIDATION_PROFILE.md#gi789-typed-cooperative-order-preflight-11-december-2026)
now passes W1/W2/W4 exact outputs, 1024 unique operation outcomes and 512 unique
lease releases per mode, plus held-output-lease cancellation. Normal and supported
ASan/UBSan runs agree. Successful results remain valid after service/group
teardown; retained charge is checked before destruction. Cancellation directly
checks zero queue charges before destruction. The original four-wait-record
failure is retained; the reviewed eight-record assessment capacity passes.
These are untimed assessment results, not canonical registration or performance
acceptance.

The isolated [typed order preflight](VALIDATION_PROFILE.md#gi789-typed-order-capacity-preflight-11-december-2026)
checks exact/one-short snapshot work bounds, all 256 pure and serial results
against an independent oracle, two invalid-discount paths and 256 retained
snapshot charges returning to zero. Normal and supported ASan/UBSan runs pass.
This is retained assessment evidence, not a newly registered canonical test;
the later cooperative checkpoint above covers W1/W2/W4 and cancellation.
The fixed comparison above now supplies wall/CPU/RSS evidence;
the separate [instrumented latency observation](VALIDATION_PROFILE.md#gi789-typed-order-latency-observation-12-december-2026)
is complete. The original capacity rejection and source-proof failure are
preserved alongside their reviewed dispositions.

The [composite acceptance reconciliation](../docs/roadmap/records/worker-composite-acceptance-reconciliation.md)
adds shared scalars in plain/refined fields in both orders, valid and invalid
guards, exact shared-copy charge and unchanged quota on rejection. Existing five
source-admission modes now use a small prefix with a 1 MiB hidden backing suffix;
they distinguish live sender-frame and independent peer ownership from adapter
retention. Real State and derived-array holders retain a copied child in both
release orders, keeping its reservation until the final holder is released.
Focused normal and supported ASan/UBSan checks pass, as does canonical make
check in 1149.5 seconds. A saved-v10 probe identified over-rejection of resource-bearing phantom arguments.
The correction now tests 49 nominal instantiations, the highest parameter bit,
regular/expanding recursion and parameter swapping, plus saved-v10 phantom queue
round trips. Normal and sanitizer checks pass; canonical make check passes in 1228 seconds.
The unchanged baseline fails the new regression as expected. See the
[validation record](VALIDATION_PROFILE.md#gi789-stored-parameter-eligibility-correction-12-december-2026).

The [application-completion fixture](../docs/roadmap/records/worker-application-completion-acceptance.md)
adds eighteen saved-v10 schedules composing typed Response, Output and Ack
records with the native owner. It checks exact ASCII normalisation, full data
and completion-ring pressure, same-generation delivery retry, per-operation
transport dispositions, lease release, rejected/duplicate acknowledgements,
known and unknown sink outcomes, cancellation, finalisation failure and shared
deadline expiry. Explicit fake-host barriers prevent cleanup from treating a
late completion as proof of quiescence. A negative Ack deliberately retains its
snapshot through Error(ack.message); its charge is checked separately and the
error remains valid after service destruction. Registered normal and supported
ASan/UBSan VM checks pass, as does canonical make check in 1170.5 seconds. The
[validation record](VALIDATION_PROFILE.md#gi789-typed-application-completion-fixture-11-december-2026)
also retains the source mutation that fails the premature-progress assertion. This is bounded
correctness coverage, not UTF-8, real durability, backend quiescence, throughput
or multicore acceptance.

The task-owner polling regression uses a supported State reservation wait to
exercise the same-time, zero-budget READY transition. It checks repeated polls,
return to WAITING while the reservation is held, exact completion after release,
and cancellation from WAITING and READY. Cancellation must preserve the separate
owner's reservation; terminal counts and reference ownership are checked after
cleanup. This closes the polling/count assertion gap, not real-network task
integration. VMTasks has no supported network capability grant; adding one
requires a separate design decision. Normal and supported sanitizer native suites
pass, and an isolated mutation fails the intended new assertion. Canonical make
check passes in 1153.8 seconds; results are recorded in the
[validation profile](VALIDATION_PROFILE.md#gi789-state-poll-readiness-regression-11-december-2026).

READY-root counting has regressions for failed initial admission and capacity
rejection, root/descendant separation, repeated wait/wake cycles, two independent
roots receiving success/error completions together, deadlines after delivery,
normal completion and cancellation from READY, WAITING and terminal states.
Final normal and supported ASan/UBSan native suites pass. All 48 fixed pipeline
observations preserve exact output and lifecycle accounting. At that trial the
polling transition was source-reviewed without a dedicated count regression;
the supported State-poll case above now supplies that coverage. No real-network
task fixture is claimed. Canonical full validation for that trial passes, including unit, bootstrap,
functional, release-smoke and quick-start checks. The
[trial record](VALIDATION_PROFILE.md#gi789-ready-root-trial-11-december-2026)
retains mixed serial/four-worker timings and the small RSS increases.

The settlement guard has regressions for repeated clean zero-budget pumps, late
success, completion at a deadline and a lower-index failing child cancelling a
higher-index sibling already visited by the reverse traversal. Parent settlement,
repeated cancellation and stale completion rejection remain checked. The package
inventory includes the internal typed-worker module; removing that expected entry
reproduces the earlier archive-list failure. The typed worker native registry
expectations now explicitly include both operations, exact generated ABI rows,
metadata and internal adapter owners. All 764 native-contract compiler assertions
pass, including the existing rejected-owner and hidden-source checks.

The terminal-outcome collection guard has native regressions for JOINING versus
settled terminal states, successful/error zero-budget delivery, normal/trap/exit
outcomes, deadline and explicit cancellation, repeated cancellation, later
admission and exactly-once group outcomes across stop. Existing sibling-failure
and event-pressure checks remain enabled. Full normal and supported ASan/UBSan
native suites pass. The combined 72-cell comparison preserves exact outputs and
complete transfer accounting in every observation. The first full check failed
on stale package and registry expectations, now corrected. Final combined
make check passes, including unit, bootstrap, functional, release-smoke and
quick-start coverage. The
[performance record](VALIDATION_PROFILE.md#gi789-combined-scheduling-guards-11-december-2026)
keeps the adverse serial control, small RSS differences and broader acceptance
limits explicit.

The [worker execution attribution controls](VALIDATION_PROFILE.md#gi789-worker-execution-attribution-11-december-2026)
pass 25 separate fixed runs through direct, resumable, queue-free group and two
pipeline observation modes, all with the same saved artifact and exact outputs.
Lifecycle/ownership and cancellation preflights pass. These evidence-only controls
identify task/group execution as the next performance target; they do not change
runtime behaviour or default coverage, establish additive cost shares, or satisfy
the outstanding performance acceptance gate.

The [cooperative byte pipeline assessment](VALIDATION_PROFILE.md#gi789-cooperative-byte-pipeline-assessment-11-december-2026)
checks a fixed 256-record source workload through serial and one/two/four-handler
native-owned execution. All 16 measured runs preserve exact outputs; worker runs
check 1,024 transfers, 512 lease releases, expected task completion and zero queue
usage. Untimed literal-transform, invalid-UTF-8 and held-lease cancellation/drain
controls pass after independent review. These standalone evidence fixtures add
no default test target and establish no v10/composite performance, per-record
latency, public owner API or multicore scaling acceptance. The measured execution
cost remains unresolved; runtime and existing tests are unchanged.

Signature lookup regressions cover both indexed body lookup and the public
record-emission path: positions, empty/missing lookups, duplicate identities,
module/package identity and independently constructed equal strings. Eight new
checks cover ordered traversal, collision order, rebuilt same-length sets and
derived contexts, including use after their creator returns. Six further checks
cover alias identity and generic substitution. The module-bindings suite passes
4,071 assertions; its 38 lookup-related assertions include 12 unchanged emission
checks. The exact isolated saved-v10 fixture passes 32 of those assertions; six
alias/substitution checks run only in the broader suite. Compiler contracts and
intrinsic contracts pass 467 and 14 assertions. Candidate self-compilation and
typed-writer parity preserve exact compiler bytes. The
[performance record](VALIDATION_PROFILE.md#gi789-shared-body-signature-index-11-december-2026)
retains measurement limits and pending full-programme acceptance.

Terminal equality regressions cover exact scalar and byte comparisons, empty
named/sequence values, resource identity, mixed and shared children, and ordered
array/set/map comparisons. Depth-boundary fault tests at 31/32/33/64/65 frames
check exact growth attempts, early and deepest mismatches, rollback and identity
shortcuts. Existing 30,000-deep values and worker-endpoint tests remain.

Call-environment regressions cover 64 generic arguments and 64 parameters,
including first/last aliases, invalid final arguments, public resolver validation
and output clearing, closed-budget error precedence, partial parameter/result
allocation failure, rollback and retry. Existing exact-budget and depth rollback
cases remain in the same schema suite.

Schema work and resolution regressions check identical-handle and root-scalar work charges,
including exact-limit and overflow behaviour. Shallow resolution cases cover
duplicate expression IDs, distinct expressions sharing handles, eight/nine-argument
boundaries, foreign/closed owners, depth and exact quotas, and allocation failures
before later binder errors. Existing guarded/nested resolution cases remain.

Verifier-derived direct-call indices are covered for CALL, AWAIT_CALL, TYPED_CALL
and TYPED_AWAIT_CALL at first/last function-table entries. Native schema tests
reject out-of-range or mismatched indices and foreign, null or one-past cached
function pointers before signature access, preserving schema-budget cleanup.
They also check unpublished-cache fallback, argument mismatch, re-verification,
failed-verification flags and builtin result-schema/user-index transitions.

Typed frame lookup is covered by native schema tests for first/last table members,
foreign functions with matching, unknown or null names, unsorted unverified tables
and null-name membership fallback. Direct generic and async entry retain their
contracts and restore the schema budget. Existing typed closure and callable
suites cover indirect entry; admission rejection coverage remains unchanged.

The [frame storage tests](../docs/roadmap/records/frame-storage.md)
grow an operand stack past 16 and 32 slots with indexed and named locals.
They check subsequent loads, operand order and reference counts. The
indexed frame allocation sweep forces failures at both growth points
with live references on the stack and in locals. It grows a
[reused block](../docs/roadmap/records/live-call-frame-setup.md). Sibling calls
check allocation and reference counts with and without a yield.
Another callee skips a store to check that reused locals start unbound.

The [idle call tests](../docs/roadmap/records/scoped-call-reuse.md)
exercise sparse contract reuse, wrong arity, collision eviction, live
references, nested scope rejection, a second owner at the exact budget
limit and closure with idle calls. Synchronous and asynchronous typed
execution tests stop immediately after a callee returns and check that
the idle charge is gone before cancelling the caller.

Live nongeneric call-contract sharing is covered by native schema tests for sparse
function IDs, distinct owners/functions, unchanged generic calls, validation before
reuse, closed-budget rejection, overlapping references and owner-first teardown.
Every quota shortfall through complete construction is checked, including reuse
at a fully charged budget. Allocation preflight sweeps parameter/result failures,
retries on the same owner, verifies allocation-free live hits and restores the
owner-only charge after final release. Existing aggregate-work limits and their
assertions remain unchanged.

Constructor operand ownership is covered by the native fault suite for typed and
legacy records and variants at arities 0, 1, 8, 9 and 16. Successful cases check
member order, field names, schema stamps and retained references. Nonzero arities
also exercise runtime stack underflow. Every reached allocation failure must
restore the allocator baseline and schema budget, across both the fixed local
buffer and heap fallback. The focused `test_faults constructors` selection runs
the same 36 cases included in the default suite.

Typed outbound HTTP coverage uses `typed_http_transport_contracts.cjs` to check
all ten native signatures independently of compiler emission. Cases distinguish
legacy Nat tokens from opaque streams, Nat timeouts from Duration, blocking
operations from async operations, and canonical Result payloads and identities.
Legacy call bypasses, wrong host tags/arity/binders and invalid operand schemas
reject without opening a connection.

`typed_http_transport.cjs` compiles the real public client and stream adapters,
removes their source and executes saved programs against an independent local
peer. Cases cover complete exchanges, sync/async streams, legacy body folding
with a generic callback, EOF, close aliases, invalid port/timeout and response
limits. Effect and type negatives retain the blocking/async, pure/impure and
resource-capture boundaries.

Native stream contracts distinguish foreign Programs from foreign invocation
tables using live handles, reject raw/legacy crossings, preserve escaped metadata
after teardown and exclude streams from captures and snapshots. Quota failure
during open leaves the next slot number unchanged. Backend read leases and an
actual opcode35 execution are cancelled while pending. Allocation sweeps cover
checked handle/result construction, slot publication and suspended execution
cleanup, including checked read-error completion. Pending leases also finish
safely after their invocation ends.

Typed routed HTTP coverage uses independent `typed_http_contracts.cjs` vectors
for all 24 host operations, canonical Option/Result wrappers, invariant host
arguments, caller binders, callback relationships, effects and operand bounds.
These format checks open no sockets. `typed_http.cjs` loads the real HTTP package
through resolved manifest identities, then removes source before saved execution.
Loopback fixtures cover ordinary captured handlers, generic contextual State,
headers, body reads, fallback, callback errors, setup failures and server aliases
after close/destroy. An Expect:100-continue request with a truncated body checks
the native Bytes result and public Unit adapter without invoking the route.
Source negatives reject recursively widened host arguments and resource capture;
an unrelated numeric field may still widen beside an unchanged host contract.
Imported blocking operations remain forbidden in async callers, and HTTP
mutation remains forbidden in pure callers after cross-module effect checking.

Native HTTP contracts check raw, foreign and legacy ownership rejection,
expired request aliases, route registration, hidden-host snapshot exclusion,
quota rollback and metadata lifetime after Program release. Source cancellation
requires observed listener, pending client and shutdown states. Native allocation
sweeps cover host creation, accepted requests and checked worker frames; detached
diagnostic logging must finish before allocation baselines are compared.

Typed TCP bridge coverage uses independent `typed_tcp_contracts.cjs` metadata
vectors for all five operations, caller-bound generic context and readiness
contracts. Negative cases cover callback effects, invariant context agreement,
canonical Result and TCP record identities, field shapes, binder scope, native
aliases, legacy await bypasses, operand bounds and truncation. These format checks
open no sockets. `typed_tcp.cjs` covers public Duration/TcpError adapters, generic
contexts and saved execution after source removal. Loopback cases exercise bounded
and streaming workers, chunk reads, exchange, continuous service readiness and
summary results. Callback-error cases preserve exact worker/readiness error strings
through native wrappers and public error conversion.

Native contracts check fresh completion reconstruction, wrong/foreign/raw callback
rejection, registration failure, cancellation, repeated completion and escaped
result ownership. Source execution uses single-instruction scheduling and cancels
at caller yields and live listener waits. Allocation-failure sweeps include retained
contracts and completion construction.

Typed compiler-capacity checks in `typed_core_enums.cjs` accept 2,048 binders,
reject 2,049 with counted diagnostics, and separate dependency discovery from
the remaining body-emission depth limit. Native schema and allocation tests cover
the final generic binder, decoder boundaries, exact metadata quotas and rollback.
Shared-workspace tests alternate large and small owners with snapshot, arithmetic,
equality and failed-resolution operations between calls. The final declaration
index exercises the derived guard bitmap.

Resolver fast-path coverage retains owner/binder/closed-budget rejection and
substituted depth limits. A shared-budget regression resolves forward guard
dependencies, then forces arithmetic scratch to overwrite an unresolved parameter
slot before a compound resolution fails. It requires NULL output, exact budget
restoration and a successful retry, covering cleanup of only the completed
resolution prefix. Native fault cases retain partial-parent allocation rollback
and failed leaf allocation checks. No schema budget or validation bound is relaxed.

HTTP operation classification checks all 34 fixed operation IDs and rejects
NULL, empty/short strings, unrelated builtins, case/prefix/suffix near matches,
backend aliases and unknown HTTP helpers. These run within the native HTTP
contracts; an early namespace check must not change exact-name admission.

Direct typed-call cleanup coverage resolves an owned Array[Nat] handle before
a later generic expression fails, then requires exact budget restoration and a
successful retry. Both synchronous and awaited direct calls also exercise a
count above the bound, a missing generic vector and zero generic arguments.
The regression is part of the existing native closure contracts. Nullable
metadata cleanup retains the ownership, snapshot and fault coverage above;
there is no program-version shortcut for releasing actual resources.

The [direct compiler helper](compile_direct.cjs) clears the format override and
checks the v10 header. Where the driver and the writer probe compile the same
source, the tests compare the bytes before running the saved programs. Both
paths share the typed writer. Fixed outputs, independent metadata vectors and
native assertions check the results. Rejected compilations must leave no file.

The compact Value header is covered by rerunning native module contracts, all
6,828 native allocation-failure cases and snapshot normal/fault tests, normally
and under ASan/UBSan. Source-free large-array and retained nominal-tree v10
cases also pass in both configurations; public CLI collections and stdlib
outputs match their fixtures. This reuses substantive ownership, quota and
rollback coverage without adding a test that merely asserts field order.

`typed_boolean_chains.cjs` checks 80-operand AND/OR chains through source-free
v10 execution, exact side-effect order, skipped operands and early returns,
including loop exits with pending outer operands. Mixed and right-nested depth
limits remain negative cases. Short-chain artifacts were compared byte-for-byte
with the preceding writer during this change.

`typed_compiler_digest.cjs` checks the real compilation-cache and package checksum
callers against independently calculated SHA-256 values for empty, split and
multi-chunk input. Saved v10 programs exercise consumed aliases, explicit close,
unchanged diagnostic text and sticky errors after source removal.
`typed_cache_intrinsics.cjs` exercises the generated decoder for all 37 intrinsic
tags, fixed wire values, invalid tags, truncated words and preserved reader state
through source-free v10 execution. The compiler cache integration harness also
checks reuse, corruption fallback and input changes with the rebuilt candidate.

`typed_retention.cjs` retains 262,143 distinct variants in a shallow tree, traverses
them and repeats the operation through source-free v10 execution, including
ASan/UBSan runs. Native schema tests cover owner-local nominal and all 13 core-type sharing, exact-budget
cache hits, independent generic handles, invalid and foreign warm-cache requests,
closed budgets, escaped values and iterative child release. Fault preflights check
partial-parent rollback, allocation-free reuse and fresh allocation after the final
release; full normal and sanitizer sweeps check every reached allocation failure.
Core cases include duplicate expression IDs, one-byte-short rejection, hits after
budget closure, owner lifetime and all-target release/recreation. The aggregate
nominal-member and phantom-identity work-limit fixtures use distinct composite
arguments so shared core identity cannot remove their intended traversal; their
original limits, acceptance/rejection and rollback assertions remain.
The smaller compiler retention reproducer passes. Collection validation retains
its independent 65,536-visit bound.

The [scalar array checks](../docs/roadmap/records/scalar-array-validation.md) in
`structural_value_contracts` exercise a mismatch on the last allowed
element and work exhaustion immediately before and after that position.

`typed_large_arrays.cjs` covers source-free v10 execution with 70,000 distinct
records, repeated checked calls, shared append prefixes, concatenation, large
aliased arrays and enum variants. Native tests check constructor-proven uniform
nominal summaries without accepting late mismatches, foreign owners, raw records
or mixed kinds. Generic arrays and guards retain their traversal controls. A large
aliased snapshot regression requires copied values to pass runtime revalidation;
copying must preserve the summary as well as the data and nominal stamps.

Typed nested-invocation coverage combines `typed_nested_invocation.cjs`,
independent `typed_nested_invocation_contracts.cjs` metadata vectors and native
lifetime fixtures. It checks ordinary Bytes/Array[Str]/Void contracts, source-free
driver and probe parent and child combinations, argument and environment forwarding,
discarded child results, child errors and process exit. Resumable rejection stays
explicit, including when an embedder supplies a host adapter.
Native allocation-failure sweeps cover child decoding, verification, execution,
schema ownership and cleanup of unclosed SHA-256 and gzip resources. Both nested
entry points are exercised, including recovery of the parent VM after a trap.

Typed compiler-helper coverage combines `typed_compiler_helpers.cjs`, independent
metadata vectors in `typed_compiler_helpers_contracts.cjs` and native execution
fixtures. It covers five pure lexical-path helpers and eight ordinary file, path,
output and exit services, saved source-free v10 behaviour, file and encoding
errors, generic output and effect restrictions. Native checks cover host-adapter
admission, exact result contracts, suspended print acknowledgement and cancellation,
and terminal exit without a returned value. The output fixture checks the canonical
record name and field value exactly.
Allocation-failure sweeps cover pending output, terminal exit and synchronous
read/write calls, checking file contents and cleanup at each allocation site.

Typed Void coverage combines `typed_void.cjs`, independent bytecode vectors in
`typed_void_contracts.cjs` and native schema/execution fixtures. It checks exact
Void versus Unit identity, empty and statement-only returns, direct and indirect
calls, inferred generic returns including async completion, and stack cleanup
through branches and loops. Empty and dormant inferred types remain valid; actual
Void data is rejected at argument and storage boundaries. Allocation-failure tests cover admission and
completion without changing the existing one-slot return convention.
An exact statement instruction-count check and the existing HTTP work limit
cover unnecessary completion instructions on ordinary statement paths.

The typed invocation vectors also check async exit and pure UTF-8 decoding,
including incorrect operand, effect and result metadata. Saved v10
programmes exercise exit boundaries, malformed UTF-8 and decimal output in
`typed_nested_invocation.cjs`. The HTTP fixture verifies that exit stops an
active listener owner with the requested status. The map and native-result
tests distinguish user functions and callable references from native calls.

Typed invocation-service coverage combines `typed_invocation_services.cjs`,
independent bytecode vectors in `typed_invocation_services_contracts.cjs` and
native invocation fixtures. It checks eleven time, environment, argument and
async-output operations, canonical ClockError/Option/Result identities, saved
v10 behaviour, missing versus empty environment values, invocation grants,
delayed timer publication and cancellation. Allocation and metadata-budget
failures exercise the retained completion contract.

Typed filesystem staging coverage combines `typed_filesystem_staging.cjs`
source parity and independent `typed_filesystem_staging_contracts.cjs` metadata
vectors with native lifecycle and allocation-failure tests. All fourteen operations
retain canonical error results, DirectoryStage identity and effect restrictions.
Tests use owned temporary directories for publish/discard, alias expiry and
cancellation. Native cases check worker/VM ownership boundaries, unaccepted
creation cleanup and retained filesystem effects after acknowledgement failure.

Typed CPU-resource coverage combines `typed_cpu_resources.cjs` source parity,
independent `typed_cpu_resources_contracts.cjs` metadata vectors and native
ownership/failure tests. Contracts cover all fourteen resource operations,
opaque family separation, canonical GzipChunk fields and effect restrictions.
Source cases compare synchronous and asynchronous v10 execution, public error conversion
and one-shot SHA-256. Native tests cover stale and foreign aliases, failed
publication, lost acknowledgements and allocation cleanup.

Typed console/process coverage combines `typed_console_process.cjs` source
execution, independent `typed_console_process_contracts.cjs` metadata vectors
and the native `console-process-contracts` harness. The wire suite checks all
eight signatures and every operand, exact Option/HostError/legacy ProcessOutput
identities and field shapes, effects and invalid result contracts. Source cases
use controlled local input and a fixture child process, compare driver and probe
execution, and exercise public error and termination conversion. Native cases
cover input acceptance, checked result ownership, capability separation,
cancellation and backend quiescence. Allocation-failure sweeps exercise result
reconstruction and pending-operation cleanup.

Typed filesystem coverage combines `typed_filesystem.cjs` saved-source execution,
independent `typed_filesystem_contracts.cjs` metadata vectors and the native
`filesystem-contracts` harness. The wire suite checks all 30 stateless native
signatures, ordinary/async effects, exact canonical record and enum identities,
field names and types, malformed operands and v9 rejection. Source fixtures compare driver and probe execution in isolated temporary
directories and retain public filesystem error conversion.
Native checks cover fresh result reconstruction, retained completion contracts,
capability restrictions, cancellation and temporary-result ownership. Allocation
failure coverage includes checked completion construction.

`typed_destructuring.cjs` compares existing record parameter destructuring with
direct compiler execution and ordinary/explained identity checking. Cases include
renamed and empty patterns, generic fields captured by closures, collection
callbacks, imports, single argument evaluation and async State calls. Invalid
fields, non-record patterns and duplicate bindings retain existing rejection.

Typed decimal guards add `typed_decimal_guards.cjs` direct compiler parity checks for
exact arithmetic, scale and signed zero, canonical validation errors, generic
callbacks and State. Existing mixed-number, division/remainder validation and
source proof restrictions remain explicit negative cases. Independent
`typed_decimal_guard_contracts.cjs` vectors use a fixed-point BigInt oracle,
comparison boundaries, malformed and unused metadata, maximum literal size and
lazy work-limit cases. The native `decimal-guard-contracts` harness checks bounded
arithmetic, allocation-free admission, retained metadata and State/snapshot
ownership; allocation-failure sweeps exercise the same decimal metadata path.

Typed arithmetic guard coverage adds independent
`typed_arithmetic_guard_contracts.cjs` vectors for exact addition, subtraction,
multiplication, fractional division, positive-divisor Euclidean remainder and all
six comparisons. Cases distinguish Nat underflow from signed subtraction,
including a Nat representation admitted by an Int contract. Boolean short-circuit
cases skip both invalid subtraction and work-exhausting repeated squaring.
Metadata cases reject wrong operand kinds, non-Boolean roots, invalid literals,
reserved operands, forward/self references and unreachable nodes, including when
the guard is unused. State admission rechecks the arithmetic predicate.
`typed_arithmetic_guards.cjs` exercises canonical validation diagnostics, imported
guards, callbacks, synchronous/asynchronous State and composite worker payloads.
Source and wire cases preserve ordinary Nat/Int equality, rational promotion and
signed zero, while keeping legacy comparison-node semantics. A source regression
records an existing mathematical-proof limitation: ordered bounds can prove an
Int value equal numerically to a Nat literal even though ordinary equality is
false. Typed runtime admission rejects that unsatisfied guard; this batch does
not change the source solver.

The native `arithmetic-guard-contracts` harness checks exact arithmetic against
the existing bigint operations, scratch/work limits, lazy evaluation and retained
metadata after budget closure. It distinguishes false predicates, invalid
arithmetic and resource limits. Allocation-failure sweeps cover metadata creation,
State/snapshot integration and allocation-free predicate checks.

Typed domain guards are covered by `typed_domain_guards.cjs`, independent
`typed_domain_guard_contracts.cjs` vectors and the native `domain-guard-contracts`
harness. Source fixtures combine Unicode string requirements, Array/Map/Set
cardinality, guarded collection operations, Nat/Int/Dec/Rat record relationships,
record replacement, nested State and worker transport. Ordinary/explained checking
retains its existing results; the typed path adds explicit guarded receiver and
constructor conversions. Unproved requirements and hidden mutable widening reject.

Independent wire checks cover scalar versus byte counts, White_Space and C0/C1
boundaries, map replacement/set deduplication, concrete generic field types,
guarded nominal members, exact decimal/rational ordering and underlying composite
widening. Hidden base chains and enclosing collections accept depth 32 and reject
33. Native cases cover structural-only exclusions, foreign or unstamped records,
hidden State in empty collections and unused variants, failed conversions and
State commits, retained base handles after budget closure, and shared scratch
reuse between rational comparisons and schema operations. Fixed-storage rational
products are checked against ordinary exact multiplication, including carry,
capacity and work-limit cases. Allocation-failure sweeps cover the combined
base-graph, conversion, snapshot and State paths.

Typed numeric guard coverage combines `typed_guards.cjs` source fixtures with
independent `typed_guard_contracts.cjs` saved-artifact vectors and the native
`guard-contracts` harness. The bounded Nat/Int profile covers literal comparisons,
Boolean combinations, transparent scalar conversion, structured validation,
generic/container use and State. Independent vectors cover every comparison
boundary, signed values, maximum literal/node sizes, multiple guard-table offsets,
literal storage beyond the name budget and malformed metadata. Native checks
cover shared work limits, exact owner quotas, failed State commits, snapshot
rejection and metadata retained beyond the Program. Allocation-failure sweeps
exercise owner construction, callbacks, State and snapshots. Standalone Rat
guard bases remain unsupported by the source language.

Typed State fixtures in `typed_state.cjs` use the canonical synchronous and
asynchronous library APIs, generic captured aliases, immutable read widening and
updates. Rejection fixtures cover direct, nominal, collection, branch and recursive
payload widening; a recursive fixed-cell positive preserves unrelated numeric
conversion. Independent `typed_state_contracts.cjs` vectors check descriptor
shape, creation, effects, callback contracts, payload mismatches and v9 rejection.
Typed State remains a development checkpoint; raw-v9 compatibility is unchanged.

Typed Array.map/reduce coverage lives in `typed_collection_callbacks.cjs`.
The source-free fixtures exercise checked callback invocation and conversion,
empty inputs, evaluation order and nested operations. The native
`collection-callbacks` mode checks budget-one execution and escaped result lifetime;
`typed-collection-artifact` combines allocation-failure checks with cancellation
at every instruction boundary and exact live-allocation baselines. Both modes run
on selected compiler-produced fixtures through `typed-execution-check`.

The opt-in v10 captured-closure checkpoint adds `typed_closures.cjs` source-free
execution fixtures for nested and returned captures, enclosing generic and phantom
arguments, imported dependencies, callable captures, effect weakening, distinct
lexical owners, loop snapshots and worker suspension. Independent
`typed_closure_contracts.cjs` vectors exercise opcode 32 metadata, generic scope,
capture types, effects, truncation and v9 rejection. The native `closure-contracts`
mode and default allocation-failure suite cover retained environments, native
entry, conversion, limits, accounting and escaped lifetimes.

The in-progress native schema module is exercised by `test_modules schemas` and
`test_faults schemas`, also included in the corresponding default native runs.
Coverage includes copied metadata ownership, regular declaration recursion, generic
binder scopes, foreign environments, phantom argument distinctions, closed-handle
substitution, depth/work limits, exact/exhausted budgets and retained handles after
Program/host teardown. Allocation injection covers budget, owner and partial handle
resolution. Schema-section decoding has independent literal byte vectors, every
truncated prefix, invalid tags/UTF-8/NUL/references, trailing bytes, count/name/text
limits, exact quota, retained owners, closed budgets and allocation-failure sweeps.
Review regressions distinguish long-name truncation from text-limit exhaustion,
reject embedded NUL after a nonempty prefix, preserve distinct manifest name/version
fields after input teardown and assert zero allocation attempts for impossible
table counts within the configured limits. Independent mutations of all four
behaviours are detected by these regressions.
Function-contract checks cover copied ownership, parameter/result references,
nested binder scopes, separate declaration/function binders, canonical function
ordering, limits, exact quota and allocation rollback. Structural verifier tests
check function existence, ordinary arity, pure/async effects and rejection of typed
execution with derived verification flags cleared. These are metadata tests, not
typed call or return execution coverage.
Function-contract review regressions use sparse executable indexes with an
incompatible intervening function, isolate index and binder bounds from ordering
and scope failures, and require structural mismatch diagnostics and cleared derived
state through the main verifier itself.
Combined schema/function decoding uses independent byte vectors with a sparse,
generic async signature, copied inputs, closed-handle resolution and structural
signature matching. Tests reject every truncated prefix of either section, trailing
bytes, invalid effects, references and scopes, and exhausted/closed budgets. Fault
injection covers both added contract allocations and malformed schema rollback;
fixed-width count/length preflight is checked before any allocation attempt.
Combined-reader review tests decode multiple independent contracts with pure and
impure effects, an executable index above 255 and a nonzero parameter slice.
They check copied fields and executable signatures, sweep allocation failures for
malformed contract effects, and distinguish exact count limits from one beyond
without allocating scratch storage.
Hidden call-environment tests cover sparse lookup, generic and nongeneric contracts,
maximum/unused generic arguments, foreign and missing arguments, copied handle
references, parameter/result substitution, retained calls and escaped handles after
Program/host teardown. Quota and depth failures roll back partial parameter resolution;
allocation injection covers call construction and every resolved handle allocation.
Review regressions distinguish generic slots using `(U, T) -> U`, isolate the call's
own budget charge from handle allocations, and reject an exhausted initial budget
before any allocation attempt. Mutations of copying, getters and accounting are caught.
Frame-entry tests reject schema-bearing programs through synchronous, resumable,
pending, async and named/closure callable entry APIs even when the caller bypasses
verification. A v9 control executes successfully before and after rejection.
Collection-schema tests cover Array/Map/Set/Range byte vectors, nested generic
substitution, key/value order, distinction from nominal records, foreign/mixed
binders, exact depth bounds and allocation rollback. Retained collection handles
survive owner/host teardown; these checks do not validate actual collection values.
These checks do not establish full artifact decoding, typed execution, guard handling
or composite queue coverage; those remain part of the open batch.
Review regressions independently reject foreign parameters nested in nominal
applications, applications mixing binders and duplicate field names. The duplicate
case first accepts the otherwise identical valid declaration. Mutation checks
confirm that removing the corresponding validation is detected. The browser-runtime
bundle target verifies inclusion of the new module and its header dependencies.

The [historical worker payload experiment](experiments/worker_payload/README.md)
is retired. Its descriptor pin was an external trust assumption, and its v9
wrappers were forgeable. Those prototypes are not current transport coverage.
Production snapshot tests cover exact retained-allocation accounting, shared
nodes, escaped aliases, hidden backing storage, cycles, limits and fault rollback.
Typed conversion tests cover phantom widening, equality and preserved aliases.
Typed worker tests cover schema admission, invocation lifetime, source-free
execution and rejection of invalid contracts. The historical record maps these
checks and retains the earlier erasure/false-metadata findings as design evidence.

Source worker endpoints are exercised by `worker_source.c`, the native allocation
fault sweep and `worker_endpoints.sh`. These cover compiled typed handlers that
suspend on byte queues, explicit recovery after permission revocation, bounded
rejection under event/bridge pressure, ownership and stale-handle checks, admission
exclusion, partial setup cleanup and source resource restrictions. See the
[implementation checkpoint](../docs/roadmap/records/source-worker-endpoints.md)
for evidence and the remaining crawler/sink acceptance boundaries.
Review regressions cover competing rejection delivery, teardown before first poll
and with queued wakes, repeated/recursive generic resource restrictions, and fatal
send-copy/result/completion allocation failures with balanced ownership.
The byte and typed worker adapters are explicitly unmeasured in the
[manifest](source_coverage/manifest.json). Native embedding executions
are outside the collection corpus. The manifest regression checks the
[stdlib inventory](../docs/STDLIB_COVERAGE_INVENTORY.json) against all
73 tracked library modules.

For PR #808 the measured inventory grew from 114 to 119 files.
It includes format selection, typed writing, constants and map inspection.
The bounded default-format corpus executed format selection but recorded
no hits in the four typed-only files. Their focused tests remain separate.
The local development report passed integrity checks with 80 sessions and
123 executions. All 88 coverage regressions passed. This is inventory
evidence only. No new report was published.

Context-bound worker admission is covered by `worker_callable.c` and
`worker_dispatch.sh`: captured async suspension, cancellation before/after queued
completion, deadlines, token expiry, retained-value release and admission failures;
plus source/saved-bytecode parity, wrong-context rejection and native execution
of two differently typed bound handlers from that artifact after source removal.
The compiled handlers do not yet use source queue capabilities. See the
[checkpoint](../docs/roadmap/records/contextual-worker-dispatch.md).
Null-element argument tests also force partial captured-frame construction to
fail, check balanced references and reuse the same one-slot group. The
`coverage-session` suite verifies separate closed trap/completion records for
the rejected and successful admissions.

Native invocation-authority contracts cover active cross-worker/service rejection,
per-queue permission narrowing, revocation on both sides of commitment, typed
receive cancellation, terminal/deadline expiry, bounded capacity and 200 worker
reuse generations. They run under `worker-execution` with the service contracts.
These exercise trusted native operation IDs, not an exposed source capability.

`worker_service` native contracts cover binary and empty typed results, event-ring
pressure, copied-value lifetime after lease release, automatic shared-queue
cancellation barriers, independent sink draining after producer stop/deadline,
typed close/abort errors, queued-result cancellation, discard correlation and
destruction with pending accounting. They run with `worker-execution` and in the
normal native suite. They do not establish application-record dispatch, invocation
permissions, sink acknowledgement or real HTTP cancellation.

The native `worker_execution` contracts cover owned-worker terminal outcomes and
bounded byte-message lifecycle/accounting, plus queue-to-Void-wait bridging under
event-ring pressure, cancellation on both sides of commitment, retained receive
leases, terminal errors and repeated generation reuse; see the
[implementation record](../docs/roadmap/records/owned-worker-implementation.md).
They do not establish source-level scheduling, typed crawler dispatch, real HTTP
integration or sink finalisation. The focused entry point is
`build/vm/test_modules worker-execution` and the normal native suite includes it.
Shared-queue barrier regressions cover explicit stop and deadline expiry for both
pending sends and receives before a second bridge submits a transfer. They test
the required native service ordering, not automatic cancellation notification.

Complete-example acceptance runs both HTTP State handler styles through source
and saved bytecode, covering absent/valid/invalid port input, startup and request
clock failures, concurrent counts, uncounted routes and occupied listen ports.
`ergonomic_examples.cjs` runs fault-injected copies of the temporary-note example
through every work stage, all four work/cleanup outcomes and failed console
reporting, asserting output, exit status and execution order. The real filesystem
success case remains in the functional inventory. `validation_policies` demonstrates
error conversion, a valid fallback and unchanged typed validation errors.
Four checker regressions distinguish non-completing guarded recovery arms from
value-producing arms that must still satisfy the success guard.

The strings/local-updates batch adds source and saved-bytecode fixtures for
compound/postfix arithmetic, concatenation, expression ordering, nested strings,
multiline blank lines, tabs and CRLF. Checker cases cover invalid syntax, types,
guards and effects. The interpolation failure fixture asserts original Unicode/
escape and dedented coordinates; source-map and cache tests retain exact mapping
and bytecode parity.

The `named_arguments` and `named_arguments_async` fixtures cover reordered
arguments, defaults referencing earlier parameters, explicit None, private
declaration lookup through imports/re-exports, retained closures, known methods,
destructuring and async evaluation order. Checker cases reject invalid labels,
arity, defaults, guards, effects, patterns and erased callable metadata.
`named_arguments.sh` verifies warm reuse and invalidation after label/default
changes. Checked-body cache tests compare full and summarised effect diagnostics
for both fixtures and compare bytecode from fresh and restored bodies.

The `ergonomic_values` and `ergonomic_values_async` functional cases exercise
lazy defaults, right-associative grouping, source-order record evaluation,
updates without mutation, imported values, direct and returned callables,
method/field precedence and explicit async invocation. The checker matrix covers
fallback guards and effects, nested Options, contextual generic records,
missing/duplicate/unknown fields and cross-field guard proof on updates.
The cache regression verifies that reordered imported record fields and changed
fallback bodies invalidate prior caller artifacts while warm unchanged builds agree.

This page records test evidence and the specification-to-test map. Dated runs and
trial results below describe their recorded revisions, not a fresh measurement
of the current checkout. For measured reports and their exact source identity,
use the [coverage publication guide](README.md#public-coverage-publication).

## Result handling and control flow

`functional/cases/control_flow` checks return paths, unchanged errors, recovery,
discarded success, conditional patterns, zero/many loop attempts, nested exits,
callback-local propagation and all four explicit-cleanup outcomes. The
expression-stack cases require loop exits to discard inner pending operands
while preserving the enclosing expression's operand. The imported
async exit wrapper is exercised by `control_flow_exit`. The fixture runner checks
source execution and saved bytecode against fixed output.

The checker suite rejects incompatible returns and recovery values, non-Result
extraction, escaped pattern bindings, invalid error binders, exits outside a
function's loops, stale loop-carried guard facts and false termination claims.
`control_flow.sh` checks cached wrapper completion evidence, caller edits and
invalidation when a wrapper starts returning normally. These describe coverage;
the current implementation's final validation is recorded separately.

## Stdlib coverage acceptance

The [stdlib inventory](../docs/history/stdlib-coverage/STDLIB_COVERAGE_INVENTORY.md) tracks the current
completed assertion review and expanded collection. Core PR #721 merged as `c85039c`; [hosted collection 46209316883](https://github.com/sproates/panackelty/actions/runs/46209316883) passed with 78 sessions over 103 production sources. [Publication 46210239490](https://github.com/sproates/panackelty-coverage/actions/runs/46210239490) passed, including live-file verification. The public source provenance identifies that exact core commit.

Native coverage-session regressions now check that explicit exit seals the root
record, preserves exit status 0 or 7, and seals both nested and parent records
when nested bytecode exits. This fixes the missing root record found when the
routed HTTP fixture shut down through the same exit path. Handler records remain
subject to the reader's existing completeness and counter checks.

## Source report scope repair — 28 November 2026

The source-coverage scope fixture explicitly imports the canonical `stdlib/process`
module after the ordinary/async reorganisation removed its transitive import.
The eligible measurement set is unchanged. Missing-inventory diagnostics now name
all missing source paths; the reader regression checks a two-file omission.
Focused coverage tests and a fresh local collection passed: all 31 sessions
executed and report integrity was valid. After PR #718 merged, hosted collection
[46160227297](https://github.com/sproates/panackelty/actions/runs/46160227297) passed
on `next` commit `72d7d1cd0607f78e598c988649a244cd8528f435`. Coverage publication
[46161451831](https://github.com/sproates/panackelty-coverage/actions/runs/46161451831)
passed deployment and live-byte verification. The live source provenance identifies
that exact collection and commit. The repair is accepted; no compiler or VM changes.

[Persistent compilation reuse](../docs/internals/COMPILER_PERSISTENT_REUSE.md) adds
fresh-process edited-build tests to the CLI cache harness and codec round-trip/
truncation tests to the module-bindings suite. All 117 focused checks and 15 CLI groups passed against the candidate;
full local `make check` passed in 551 seconds. The help transcript is also
verified from source and saved bytecode.

The [checked-module trial](../docs/history/performance/COMPILER_MODULE_REUSE_TRIAL.md) compares
retained snapshots with fresh checking and emitted bytecode after leaf/entry
edits, signature/effect failures, guards, implicit core changes, graph changes,
cycles, missing sources, relocation and explanation-mode changes. The cases
are registered in the compiler module-bindings suite. All 54 focused cases and
the full local `make check` passed (563 seconds).

The [unchanged-compilation trial](../docs/history/performance/COMPILER_UNCHANGED_REUSE_TRIAL.md) adds
CLI coverage in `tests/unit/harness/compilation_cache.sh`: warm/cold byte identity,
fresh execution, launcher/toolchain identity, source and package invalidation,
confinement, damaged entries, bypass and concurrent/failed publication. It uses
complete programs through the staged public launcher. All nine groups and the
full local `make check` passed (572 seconds).

The [literal reuse trial](../docs/history/performance/VM_LITERAL_REUSE_TRIAL.md) covers cached versus
uncached values, repeated/separate executions, negative zero, Unicode/NUL/empty
strings, cancellation, re-verification and allocation failure. Native suites and
five functional fixtures passed, followed by full local make check after
adoption in the normal checkout VM (593 seconds).

The [shared Unit/Void trial](../docs/history/performance/VM_SHARED_UNIT_VOID_TRIAL.md) checks distinct
tags/equality, shared and heap ownership, container lifetime and allocation-free
construction. Native/fault suites and five functional fixtures passed, followed
by full local `make check` after adoption in the normal checkout VM (615 seconds).

The [shared-Boolean trial](../docs/history/performance/VM_SHARED_BOOLEANS_TRIAL.md) covers allocation-free
construction, repeated/container ownership, ordinary heap Boolean lifetime, and
shared inputs across async completion/cancellation. Native/fault suites and five
functional fixtures passed, followed by full local `make check` after adoption
in the normal checkout VM (619 seconds).

The [builtin-dispatch trial](../docs/history/performance/VM_BUILTIN_DISPATCH_TRIAL.md) adds pure/host
boundary checks for direct and indirect ordinary calls, with and without prepared
metadata. Native, allocation-failure and five functional fixtures passed; full
local `make check` passed after adoption in the normal checkout VM (662 seconds).

The [temporary-call-arguments trial](../docs/history/performance/VM_CALL_ARGUMENTS_TRIAL.md) covers
direct/indirect calls at 0, 1, 8, 9 and 255 arguments, partial-stack cleanup and
allocation failures across the inline/heap boundary. Native suites and five
compiled fixtures passed, followed by full local `make check` after adoption
in the normal checkout VM (691 seconds).

The [collection-index trial](../docs/history/performance/VM_COLLECTION_INDEX_TRIAL.md) covers lazy
indexing, collisions, ordered snapshots, replacement, equal distinct keys,
scalar type distinction, duplicate native bindings, decimal/compound fallback
and optional index-allocation failure. Native suites and five compiled fixtures
passed, followed by full local `make check` after adoption in the normal
checkout VM.

The [string-metadata trial](../docs/history/performance/VM_STRING_METADATA_TRIAL.md) compares cached
addition against scanned metadata across 49 Unicode/ASCII/empty/NUL input pairs,
including repeated and aliased concatenation. Native and allocation-failure
suites and five compiled functional fixtures passed, followed by full local
`make check` after rebuilding the normal checkout VM for adoption.

The [indexed-local trial](../docs/history/performance/VM_LOCAL_SLOTS_TRIAL.md) adds native checks for
parameter-slot ordering, replacement ownership, uninitialised branch locals,
verification invalidation/re-preparation and locals across async suspension.
Allocation sweeps cover preparation and indexed-frame failures. The candidate
passed native suites and five compiled functional fixtures, then full local
`make check` after adoption in the normal checkout VM.

The [VM concatenation trial](../docs/history/performance/VM_CONCAT_TRIAL.md) adds native assertions
for empty and Unicode results, embedded NUL bytes, overflow rejection and shared
array-element ownership, plus constructor allocation-failure sweeps. Candidate
native suites and two compiled functional fixtures passed, followed by the full
local `make check` after rebuilding the normal checkout VM for adoption.

VM direct-call resolution has native regressions for verified builtin/function
links, changed-target re-verification, failed-verification invalidation, and
verified async calls across host suspension/completion. Existing ownership,
forged-bytecode and TCP assertions remain. See the
[lookup experiment and local adoption](../docs/history/performance/VM_CALL_LOOKUP_TRIAL.md).

Shared compiler-test preparation preserves the existing assertions and standalone
entry points; suite bodies now live in `runner/compiler_suites/`. Each selected
suite runs in its own process. The real dispatcher and probe-cache regression in
`unit/harness/compiler_shared.sh` checks one-suite selection, missing/unknown
selection, injected assertion failure, direct/transitive invalidation, corruption,
incomplete publication and missing-suite recovery. No validation cadence changes.

The P03a HTTP prerequisite adds raw streaming transport contracts: a 32 MiB
transfer read in chunks of at most 16 KiB, total-limit failure, stale and foreign
handles, deadline expiry between reads and invocation cleanup. HTTP client
fixtures exercise the streaming wrapper through source and saved bytecode,
including trusted and untrusted TLS. This is transport evidence, not remote
package acceptance or an execution-coverage percentage.

The compiler-free fixture inventory preflight has isolated mutation regressions
for missing, stale, duplicate and reordered examples, output pairing, runner counts,
smoke totals and Makefile rejection before build phases. It supplements the
independent executable fixture assertions without replacing them.

User-facing `owned_methods` and `generic_methods` examples assert custom-method
and Map coexistence, persistent updates, chaining, generic owner/method inference
and pure callbacks, through source and saved-bytecode functional execution.

P15 consumer acceptance adds all twelve maintained owned-dispatch fixtures to
relocated-package smoke tests, including project compilation and execution after
source deletion. The original Fruit output and obsolete-arrow rejection are
asserted through the installed CLI. Matching browser acceptance and final audit
are recorded in [P15](../docs/design/type-owned-dispatch/p15-consumer-acceptance.md).

P05 covers all 14 registered built-in owner families, source-method signatures,
canonical metadata, body selection, privacy, invalid/empty implementation headers,
duplicate array spellings, global fallback rejection and guarded-type separation.
Each family rejects standalone, manifest-package and wrong-toolchain-module
spoofs. Six `owned_builtin_*` CLI fixtures assert rejection and no artifact,
including a package named `toolchain` containing `core.panack`. The isolated
compiler-driver core executes Map/Set/array/Str/Bytes source methods through source
and saved bytecode. Production intrinsic dispatch is unchanged.
See [P05 evidence](../docs/design/type-owned-dispatch/p05-builtin-owners.md).

P04 generic owned-method coverage: `owned_generic_methods` runs imported Box
methods, facade/selective aliases, namespace construction, inferred and explicit
method binders, expected-result inference, empty receiver argument inference and
reordered enum implementation binders through source and saved bytecode.
`compiler_driver.panack` executes an isolated toolchain core containing Option
and Result methods, including a private helper and imported aliases, through both
CLI paths. Production core sources remain unchanged. Binding tests retain
canonical identity and checked status, privacy, uniform owners and disjoint
binders. Eleven `owned_generic_*` rejection fixtures cover specialisation, unused
and duplicate binders, shadowing, explicit/assigned self, owner-versus-method
argument lists, mismatched values and unresolved receiver/method arguments.
The existing foreign-owner fixture now fails during signature checking.
See [P04 evidence](../docs/design/type-owned-dispatch/p04-generic-owners.md).


P03 Server/Map coverage: `owned_server_map` and its namespace, alias and facade
variants share one Server implementation and identical expected stdout. They
cover persistent updates, two instances, global get/put separation, nested Map
operations and one-time receiver evaluation. `owned_server_map_identity` checks
another module's same-named Server with different method contracts. Eight
`owned_server_map_*` failure fixtures cover Server/Map arity, argument types,
missing methods, private re-exports, duplicate impl methods, foreign impls and
purity. Binding tests assert distinct owned and core targets and return types.
Map methods still use existing dot syntax; no HTTP networking is covered here.

P02 unit coverage checks explicit method syntax metadata, a separate canonical
owner/method index, exclusion from ordinary lookup, and retained imported method
identity. Method diagnostics display source owner/name spellings.

Type-owned method proof-of-concept coverage: `owned_methods` asserts the exact
10/11/20/21 example; `owned_method_dispatch` checks two nominal owners, same-name
global/dot coexistence, explicit arguments, nested self calls, indexed receivers
and single receiver evaluation. Failure fixtures cover absent owned methods even
when a global exists, wrong argument types, duplicate methods and purity.
Parser unit tests cover owned dot representation, ownership and rejected arrow
syntax. Source and saved-bytecode workflows run through the native conformance
harness. `owned_imports` adds a manifest-backed application with namespace and
selective aliases, re-exports, same-name types from three modules and caller
globals. Imported private methods, absent methods despite caller candidates and
public methods exposing private owner types are rejected. Body-binding unit
checks assert the original method identity and local/private visibility rules.
Generic and async methods remain outside this experiment.

Guard-fact mutation regression coverage (#182) adds 25 checker fixtures: 20
rejections previously accepted by the old compiler, two review regressions for
writes during while-condition and for-iterable evaluation, plus three positive workflows
covering guarded RHS decrement, while refresh, fresh guards in a for loop and
unrelated immutable bounds. Failures cover direct/nested writes, operand and
argument evaluation, arrays/indexes, match/condition writes, loop-carried bounds,
post-loop use and guarded assignments/calls. Eight public CLI failure fixtures
and `guard_fact_refresh` exercise source checking/running and bytecode workflows.
A deterministic 48-scenario matrix adds 96 assertions: stale proofs must fail,
freshly guarded variants must pass, and all 48 accepted variants execute against
a hand-calculated result table. The focused checker runner now has 162 assertions. These tests establish this
bounded invalidation contract, not completeness of static proofs.

Website preview, release-pin, assembly and deployed-byte coverage belongs to
the [website repository](https://github.com/sproates/panackelty-website); these are separate from language execution coverage.

[Panackelty Browser](https://github.com/sproates/panackelty-browser) owns the
additional runtime and browser tests: unchanged bytecode compatibility, native
compiler equivalence, exact values, Unicode, source errors, explicit unavailable
hosts, UTF-8 input/output bounds, memory growth rejection and worker lifecycle.
Its declared host restrictions are not new native language semantics. Browser
engine checks supplement the native evidence below; physical iPhone validation
remains distinct from automated WebKit tests.
The website repository runs the pinned downstream integration suite against
its assembled artifact. Core does not duplicate website test sources.
Asset identity tests cover every staged file and deterministic ordering. Real
browser tests warm an HTTP cache, switch deployments, reload and verify matching
example/library execution with versioned module, worker and binary requests.
The guides' expected output is checked through WASI and the native public CLI.
Suggested invoice edits must recalculate correctly and an invalid guarded value
must fail. Browser checks ensure each loaded program's guide matches its selection.

This matrix maps the behavior promised by `docs/reference/SPEC.md` to the automated evidence
in the unit and functional suites. It tracks behavioral protection, not merely
line coverage. Update it whenever a language promise or its tests change.
The [testing guide](README.md) describes suite ownership and validation commands.
Planning a test does not change a coverage status.

Measured coverage is published separately for the [native C VM](https://sproates.github.io/panackelty-coverage/)
from `main` and the [production `.panack` source](https://sproates.github.io/panackelty-coverage/source/html/index.html)
from `next`. The first verified source baseline covers all 38 tracked production
compiler, bytecode and standard-library files across 30 fresh executions: lines
86.22%, functions 89.85%, source outcomes 79.57%, no unavailable measurements.
The [baseline contract](../docs/history/SOURCE_COVERAGE_BASELINE.md) defines the exact
initial corpus, exclusions, identities and completeness rules. Lines are unique
eligible expression/statement start lines; branches are original-source outcomes,
not native or VM instruction branches. The corpus does not include every canonical
test or browser/WASI execution. SC5 is accepted; bounded gap closure and regression
policy remain SC6 under [RM#46 / GI#131](../docs/roadmap/records/panackelty-source-coverage-programme.md#rm-46).
Execution coverage does not establish assertion quality. Do not interpret this
behavior matrix, test counts or C percentages as a `.panack` coverage percentage.

The matrix is undergoing evidence reconciliation: older rows contain historical
test names and runtime descriptions. Check the current probes and migrated
fixtures before treating a “Gap” or “Partial” label as verified missing tests.

The VM guide's `vm_arithmetic`, `vm_branch_call`, and `vm_loop` examples are
discovered by the functional suite and checked from source and compiled bytecode
against their expected stdout fixtures. They add readable success-path evidence
for stack arithmetic, local storage, calls, conditional jumps, and iteration.
The guide's recorded instruction-state tables are documentation, not automated
trace assertions; they do not close the failure-coverage gaps below.

Status meanings:

- **Covered** — representative success and important failure behavior are tested.
- **Partial** — useful evidence exists, but important cases remain untested.
- **Gap** — the specified behavior has no direct automated evidence.
- **Deferred** — the specification deliberately postpones the behavior.

## Values and numeric semantics

| Behavior | Evidence | Status and remaining work |
| --- | --- | --- |
| Arbitrary-precision `Nat` | `runner/vm_unit.panack`; `fixtures/vm_contracts`; Project Euler 1–5 functional examples | **Covered** for large arithmetic in focused and algorithm-level programs. |
| Signed `Int` and literal inference | `fixtures/compiler_contracts/checker`; string functional example | **Partial** — add mixed `Nat`/`Int` operator and comparison cases. |
| Exact `Dec` arithmetic and scale | `runner/vm_unit.panack`; stage-0 compile-time safeguard; decimal functional example | **Covered** for addition, multiplication, finite division, large coefficients, and non-terminating division rejection. Add focused subtraction and remainder cases. |
| Integer division produces `Rat` | `runner/vm_unit.panack`; shared VM corpus and fixed Fraction expectations | **Covered** for rational results, negative operands/remainders and division-by-zero traps. |
| Proven-safe `Nat` subtraction | while-loop and guarded-fact tests in `runner/vm_unit.panack` and `fixtures/compiler_contracts/checker`; shared forged-runtime corpus | **Partial** — safe source behavior and cross-VM runtime underflow traps are covered; add direct compile rejection. |
| `Bool` values | Broad unit and functional usage | **Partial** — add focused type-error and display cases. |
| Local binding inference | `runner/compiler_contracts_unit.panack`; `fixtures/compiler_contracts` local-inference cases; parser and emitter probes; `functional/cases/local_inference`; `functional/failures/inference_*`; release smoke | **Covered** by migrated frontend contracts for numeric defaults, strings/booleans/bytes, imported constructors and functions, nested collection evidence, complete-type requirements, fixed mutable types, guarded types, callable effects, scope/order/no-shadowing, Void rejection, exact CLI diagnostics, and identical inferred/annotated emission. |
| Keyword-free functions, colon return types, local declarations, and block tails | `fixtures/compiler_contracts/syntax`; all functional programs | **Covered** for accepted syntax, rejection of legacy `fn`, `->`, and `let` forms, and trailing-semicolon value discard. |
| Newline statement termination and explicit semicolons | Bootstrap syntax tests; self-hosted lexer/parser tests; `semicolonless` functional case; `same_line_without_separator` failure | **Covered** for bindings, assignments, calls, imports, guarded types, blank lines, comments, block tails, multiline operators/parentheses/brackets, same-line separators, and source/bytecode execution. |
| Receiver-first method calls and callable values | Bootstrap syntax tests; self-hosted parser/resolver/checker/purity/emitter differential tests; callables and collections functional cases; public failures | **Covered** for explicit `@name` references, `PureFn`/`Fn` effects, indirect invocation, array `map`/`reduce`, lowering, chaining, typed Map/Set methods, record-field distinction, collision-free lookup, receiver/callback diagnostics, and source/bytecode execution. |
| Staged namespace body call contracts | `runner/compiler_module_bindings_unit.panack` (`namespace_body_tests`, `namespace_aggregate_tests`) | **Slice 3 covered on merge** — identity-bound indirect calls, `len`, core array methods and operations, Map/Set receivers, and text lexer intrinsics (`is_digit`, `is_letter`, `is_whitespace`, `starts_with_at`, `slice`) have positive and wrong-arity/type evidence, alongside callback input/result/effect, reserved-identity, and namespace-versus-value resolution coverage. Async indirect calls remain explicitly deferred. These later P2 slices are complete on `next`; see the accepted identity-emission, root-confinement and source/bytecode evidence below. |
| Compiler source API namespace migration | `namespace_seed.sh`; `make check`; `identity_root_audit.sh`; browser runtime suites | **Accepted by merged PR#358** — compiler/tooling modules use explicit selected imports and documented exports, the namespace-capable seed passes fixed-point checks, and project commands require identity checking and emission with no flat compatibility route. The functional phase audits all 59 functional, compiler-contract and top-level example roots through the public `panack check` command. Canonical `make check`, browser npm tests (21/21), and the Chromium/Firefox/WebKit matrix (24/24) pass. alpha.12 promotion and package verification remain under RM#143. |
| Standard-library API export migration | `namespace_seed.sh`; `make check` | **Accepted by merged PR#358** — documented bytes, option/result, environment, testing, testing-command, testing-file, time, host, filesystem, process, TCP and path exports selectively import through the checked-in seed. The fixture verifies byte/text and generic helpers, environment reads, exact assertion reports, duration checks, command comparisons and public host-data shapes through source and saved-v9 execution. Standard-library export groups and compiler/test consumers use the documented APIs; the identity-only compiler path rejects incomplete closures. |
| Non-first-class `Void` and implicit fallthrough | `fixtures/compiler_contracts/syntax`; all functional entry points | **Covered** for empty returns, required non-`Void` results, and invalid value positions. |

## Guarded types, effects, and bindings

| Behavior | Evidence | Status and remaining work |
| --- | --- | --- |
| Literal guard proof and rejection | `fixtures/compiler_contracts/checker`; `functional/failures/guard_not_proven` | **Covered** for a simple comparison guard through internal and public CLI paths. |
| Facts introduced by `if` | `fixtures/compiler_contracts/checker` | **Partial** — cover compound `&&`/`||` guards, arithmetic guards, and false branches. |
| Guards remain pure and decidable | `runner/compiler_purity_unit.panack`; `fixtures/compiler_purity` guard cases; checker contracts | **Partial** — guard I/O rejection is already tested. Audit supported/unsupported predicates and call cases before specifying the remaining rejection tests. |
| Pure functions cannot call effects | `test_pure_function_cannot_print`, `test_pure_loop_cannot_hide_io`, and `functional/failures/pure_io` | **Partial** — `print` rejection reaches the public CLI; cover calls to user-defined impure functions and every effectful built-in. |
| Local mutation is allowed in pure code | for/while accumulator tests in `runner/vm_unit.panack` | **Covered** for `mut`, assignment, `while`, and `for`. |
| Immutable locals, parameters, and bindings | `test_assignment_requires_mut`, loop-shadowing test, and `functional/failures/immutable_assignment` | **Partial** — immutable-local rejection reaches the public CLI; add parameter assignment, ordinary shadowing, and match-binding mutation cases. |
| Terminal, process, environment, path, and text file boundary | Functional outputs; `runner/host_runtime_unit.panack`; public CLI host-boundary tests | **Partial** — text round trips, missing and denied paths, missing parents, invalid UTF-8, embedded-NUL rejection, arguments, environment, stderr, process exit, path operations, file existence, and verified nested execution are covered. `read_line` remains. |

## Strings, arrays, ranges, and control flow

| Behavior | Evidence | Status and remaining work |
| --- | --- | --- |
| Concatenation and scalar interpolation | `runner/vm_unit.panack`; strings functional example | **Covered for guarded Nat/Int/Dec/Str and ordinary Bool** by `guarded_interpolation.sh`, including source/saved output, repeated and expression interpolation, and retained non-scalar/unresolved rejection. Malformed interpolation is checked by the existing compiler checker suite. |
| Unicode code-point indexing, length, and reversal | `test_str_unicode_indexing_and_length`, `test_string_methods_reverse_unicode_code_points`, bounds-trap test, strings and two-pointer palindrome functional examples | **Covered** for multibyte code points, receiver-first reversal, algorithmic indexing, and out-of-bounds access. |
| Conditional expressions, else-if chains and optional `else` | Bootstrap and self-hosted parser/checker/emitter tests; `optional_else` success case; `if_without_else_value` public failure | **Covered** for exhaustive/chained value branches, repeated partial chains, ordered/skipped conditions and bodies, mixed discarded arm values, source spans, async arms, namespace checking, balanced bytecode paths and rejection as a non-`Void` result. |
| Half-open natural ranges and `for` | accumulator unit test; iterative Euler, FizzBuzz, and numeric-palindrome functional examples; `functional/failures/for_iterable_type` | **Partial** — invalid iterable rejection reaches the public CLI; add empty ranges and invalid bound-type rejection. |
| `while` checking and facts | factorial-style unit test and `functional/failures/while_condition_type` | **Partial** — non-`Bool` rejection reaches the public CLI; add additional fact shapes. |
| Homogeneous arrays, inference, iteration, length, and indexing | `test_arrays_iteration_indexing_and_len`; array bounds test; collections functional case | **Partial** — invalid index type coverage remains; local-inference tests cover heterogeneous literals and empty inferred arrays. |
| Contextually typed empty arrays | `runner/vm_unit.panack` | **Covered** for annotated construction and subsequent persistent operations. |

## Records, enums, and generics

| Behavior | Evidence | Status and remaining work |
| --- | --- | --- |
| Record construction and field access | `fixtures/compiler_contracts/types`; records functional case | **Partial** — add unknown fields, duplicate fields, bad field types, and field access on non-records. |
| Enum construction and payload binding | Same unit and functional cases; constructor arity rejection | **Partial** — add payload type and unknown-variant failures. |
| Exhaustive match | exhaustive execution and missing-arm unit tests; `functional/failures/non_exhaustive_match` | **Partial** — missing-arm rejection reaches the public CLI; add duplicate arms, incompatible result types, wrong bindings, and non-enum subjects. |
| Generic records, `Option`, and `Result` inference | `test_generic_records_option_and_result_inference`; records and option/result functional cases | **Partial** — local-inference tests cover unresolved nested arguments; expand conflicting and wrong-arity failures. |
| Erased generic bytecode representation | ADT bytecode round-trip test | **Partial** — inspect or compare emitted representation directly. |

## Persistent collections, bytes, and lexer primitives

| Behavior | Evidence | Status and remaining work |
| --- | --- | --- |
| Persistent array operations | collection VM/compiler tests; callables and collections functional cases; callables and collections-and-bytes examples | **Partial** — `append`, `concat`, pure `map`, and accumulator-typed `reduce` cover source/bytecode and both VMs; the tour example proves an append leaves the original array unchanged. Direct native contracts additionally cover shared-prefix release order, prompt hidden-child reclamation, branching, geometric growth, nested collection/iterator aliases, bounded inspection and size overflow; allocation sweeps exercise each append failure site. The collections program checks retained snapshots, append during iteration and nested arrays/records through the public CLI. Expand callback edge cases. |
| Persistent maps and sets | `test_persistent_maps_and_sets_are_pure`; short-alias VM/compiler tests; collections, collections-and-bytes, and memoized-Fibonacci functional examples; shared forged-runtime corpus | **Partial** — legacy and concise typed methods execute in both VMs and missing lookups trap; add scalar-key restrictions, replacement behavior, and explicit Map/Set immutability checks. |
| Byte buffers and UTF-8 conversion | `test_byte_buffers_and_utf8`; collections functional case; collections-and-bytes example; shared forged-runtime corpus | **Partial** — construction, append, length, UTF-8 conversion, and invalid byte/UTF-8 traps execute in both VMs; add index bounds, concat, empty buffers, and immutability cases. |
| Binary file I/O | `runner/host_runtime_unit.panack`; `functional/cases/cli_environment_files` | **Covered** for exact byte round trips plus missing, denied, missing-parent, and embedded-NUL path failures through native and public CLI tests. |
| Lexer-oriented string built-ins | lexer foundation example and compiler-skeleton functional case | **Partial** — individually test slicing bounds, prefixes, character classes, and `nat_from_str` failures. |
| Panackelty-hosted lexer | `runner/compiler_lexer_unit.panack`; compiler-lexer and positioned-failure functional cases | **Covered** for comments, whitespace, identifiers, integers, decimals, strings, every symbol, longest-match boundaries, half-open offsets, invalid characters, file-aware positioned diagnostics, and unterminated strings. |
| Local-package manifest and CLI | `runner/package_manifest_unit.panack` (25 assertions); `runner/compiler_loader_confinement_unit.panack`; `unit/vm/native_modules.c`; `functional/cases/cli_commands` and its package graph, source limit, root race and relocation scripts | **Covered** — strict schema-1 parsing validates identity, exact toolchain, SemVer, exports, dependencies, relative paths, duplicate/unknown fields, Unicode escapes, malformed UTF-8/JSON, and size/depth bounds. CLI acceptance covers explicit manifest check/source run/compile, dependency fail-closed behavior, confined module loading after relocating an application root, plus PR#386’s two-app shared-library fixture checks, runs and compiles from an unrelated working directory, moves the entire sibling app/library tree, then repeats checks and source runs and executes the saved bytecode compiled before the move. Dependency-free library checks validate every distinct exported module, including an export importing another export, without requiring `main`; compile/run reject library manifests, empty libraries fail, and an invalid later export is detected. Direct local dependencies cover two applications sharing one library, export-only imports, saved bytecode, same-root aliases and conflicting physical package roots. Nested-graph acceptance checks a shared package reached directly and through a library, owner-scoped aliases, source and bytecode execution, cycle rejection, and nested source-root overlap rejection. `package_graph_limits.sh` verifies nested version conflicts and duplicate physical roots, accepts exactly 64 package manifests, 256 dependency edges and 32 package levels, and rejects one beyond each limit. `compiler_package_source_limits_unit.panack` accepts exactly 256 loaded source files, a 1 MiB source module and an 8 MiB source closure, and rejects one beyond each bound. These loader-level checks avoid reparsing large boundary fixtures. `package_source_limits.sh` separately verifies through the public CLI that a source above 1 MiB fails closed before parsing. The loaded-file and source-byte totals include the automatically loaded toolchain core. This completes P3 local-package acceptance; P8 still owns clean-installed release and browser integration acceptance. Package source loading rejects mismatched physical root identities and an exported symlink escaping the package root. Native rooted-read tests race symlink replacement against reads and prove that successful reads return only in-root contents. The functional CLI acceptance atomically replaces an application-root symlink during repeated source-closure loads; the race fixture imports 64 sibling modules per candidate root to widen the source-loading window. Read-only package resolution feeds the explicitly selected compiler, keeping automatic preparation outside this source-loader race. Five harness controls reject mixed output, unexpected compiler/preparation failures and runs without an identity rejection, while accepting coherent reads with identity rejections. Successful runs must use one coherent package tree, while a detected root identity change or source-read error fails closed. Native directory-overlap contracts cover ancestry in both directions, aliases, disjoint roots, and missing paths. Functional manifests reject application/dependency and distinct dependency source roots that physically overlap.
| Panackelty-hosted parser | `runner/compiler_parser_unit.panack`; compiler-skeleton and positioned-failure functional cases | **Covered** for the complete accepted grammar and focused malformed input, including one-based file, line, and column reporting through the project loader. The parser probe currently checks 237 assertions, including 25 anonymous-header/expression cases. These cover complete bodies, nesting, precedence, multiline blocks and malformed syntax; source-span, inventory, resolver and cache probes also cover the new AST. The CS1 development branch additionally checks and executes noncapturing anonymous functions; see the focused callable evidence below. |
| Panackelty-hosted name resolver | `runner/compiler_resolver_unit.panack`; compiler-skeleton and positioned-failure functional cases | **Partial** — top-level declarations, constructors, built-ins, lexical scopes, calls, assignments, loops, guards, match bindings, and already-loaded module graphs are covered, including source-accurate imported-module name failures. The resolver probe checks 26 assertions in 12 groups. Interpolation references remain. |
| Panackelty-hosted type/refinement checker | `runner/compiler_checker_unit.panack`; `fixtures/compiler_checker`; `fixtures/compiler_checker`; compiler-skeleton and positioned-failure functional cases | **Covered** for declared and generic type references, records, enums, constructor inference, operators, arrays, indexing, persistent collections, built-ins, bindings, assignment, loops, branches, returns, entry points, exhaustive matches, guarded literals and branch facts, safe `Nat` subtraction, cross-module types, and source-accurate primary type failures. 37 native assertions cover the former direct checker contracts and sorting callback contracts, with explicit `ok` on success and the existing diagnostic substrings on failure. All 31 former differential source cases retain these same fixed native expectations. |
| Panackelty-hosted purity checker | `runner/compiler_purity_unit.panack`; `fixtures/compiler_purity`; `fixtures/compiler_purity`; compiler-skeleton functional case from source and bytecode | **Covered** for pure recursion, constructors and built-ins, direct and nested impure calls, user-function effects, guarded-type predicates, and calls across an already-loaded module graph. 11 native assertions preserve all former direct purity contracts, requiring `ok` for success and the original diagnostic substrings on failure. All ten former differential sources now use fixed native acceptance and diagnostic expectations. |
| Panackelty-hosted bytecode emitter | `runner/compiler_contracts_unit.panack` | **Covered** against fixed instruction listings for constants, calls, branches, short-circuiting, loops, arrays, indexing, records, variants, matches, interpolation, exact decimals, escaped strings, and deterministic temporary/jump allocation. |
| Panackelty-hosted bytecode tooling | `runner/bytecode_unit.panack`, `runner/bytecode_native_unit.panack`, `unit/vm/native_modules.c`, `runner/bytecode_unit.panack`; portable vectors in `tests/fixtures/bytecode` | **Covered** against fixed artifact vectors for byte-identical version-8 serialization, canonical function ordering, direct and indirect calls, the complete instruction mix, scalar constants, exact numerics, records, variants, matches, and control flow. The bounded decoder, verifier, disassembler, and reserializer reject portable malformed vectors plus invalid UTF-8, flags, ordering, constants, calls, arities, and purity edges. |
| Panackelty-hosted project loader and CLI | `runner/compiler_integration_unit.panack`; `runner/compiler_driver.panack`; `native_conformance.sh` | **Covered** for source and bytecode `check`, `compile`, `run`, and `disasm`, bare-path execution, file-relative, project-root, and toolchain-standard-library imports, canonical load-once identity, installed resource discovery, invalid logical paths, canonical output, missing modules, cycles, byte-identical differential artifacts, and execution through the public native command. |
| Internal resumable VM | `unit/vm/resumable.c`; `unit/vm/native_faults.c`; `functional/cases/callables` | **Covered** for zero/single/multiple instruction budgets, sticky completion/trap/exit, argument/result ownership, direct/indirect calls, independent interleaved VMs, array/byte/range iterators, frame-array growth and deep CLI recursion, suspended destruction, fake-host re-entry/failure, and rejection of unsupported/nested host services. Allocation sweeps cover creation, return, trap and suspended cleanup. The immediate adapter has no pending I/O. |
| Internal task lifecycle | `unit/vm/tasks.c`; `unit/vm/native_faults.c`; `runner/vm_unit.panack` | **Covered** for scoped and nested joins, child failure/sibling cancellation, cancellation before/during/after waits and queued delivery, inherited virtual deadlines, round-robin progress, bounded admissions/queue retry, stale/wrong-session/duplicate completions, destruction with pending work and allocation failures. Three verified bytecode replays preserve independent output oracles. Fake print acknowledgements only; no OS backend, source async semantics or production scheduler scalability claim. |
| Sorting and literal suffix helpers | `runner/stdlib_unit.panack`; `runner/compiler_checker_unit.panack`; `functional/cases/collections`; `examples/collections_and_bytes.panack` | **Covered** for stable record sorting, equivalent keys, empty/singleton/odd-sized/already sorted inputs, descending order, exact large naturals, input preservation, invalid comparator effects/result type, Unicode code-point suffix boundaries, empty/long suffixes, literal punctuation, case sensitivity and no normalization. Source and saved bytecode execute through the CLI; `.panack` execution coverage remains unmeasured. |
| Standard library and host ABI | `native_oracle_contracts.sh`; `runner/host_runtime_unit.panack`; `functional/cases/stdlib`; `functional/cases/cli_environment_files`; `make bootstrap-check` | **Covered** for the complete prelude module graph, canonical option/result use, collection/text/byte/path APIs, checked environment access, inherited and explicit VM argument snapshots, bootstrap-stage byte-identical compilation, and source/compiled execution. |
| Testing library assertions and reporting | `runner/host_runtime_unit.panack`; `functional/cases/testing_library` | **Partial** — empty, mixed, and failed assertions cover structured results, caller order, summary, and returned failure count in direct native probes and public source/bytecode CLI tests. Expand malformed-report presentation cases as needed. |
| Testing fixture discovery and isolation | `runner/host_runtime_unit.panack`; `functional/cases/testing_fixtures` | **Partial** — missing-root errors, sorted directory filtering, explicitly owned temporary creation, nonempty cleanup failure, and successful explicit cleanup run through native direct checks and public source/bytecode CLI. Add metadata-race and non-UTF-8 fixture conformance cases. |
| Testing command assertions | `runner/host_runtime_unit.panack`; `functional/cases/testing_commands` | **Covered** for exit/signal and byte-stream comparison failures, host-error conversion, successful nonzero exit, expected launch and output-limit failures, and unexpected completion through direct native and public source/bytecode CLI tests. Expand timeout and invalid-UTF-8 cases with the wider host conformance backlog. |
| Panackelty-hosted fixture orchestration | `runner/main.panack`; `functional/cases/runner_smoke`; `functional/cases/stdlib_module_api`; `functional/failures/stdlib_legacy_api_removed`; `functional/cases/cli_check_disasm`; `functional/cases/cli_commands`; `functional/cases/cli_environment_files`; `functional/cases/cli_diagnostic_display`; `functional/cases/cli_rational_failures`; `runner/compiler_driver.panack`; `unit/harness/runner.sh` | **Covered** — thirty selected success fixtures and twenty-five example programs run source, compile, and bytecode with byte-exact streams/status; sixty failure fixtures check exact normalized diagnostics for check/compile and absent artifacts; fourteen also check run/disasm. The new module API fixture covers `prelude.path.from_text`, the `prelude.byte_buffer` alias alongside the `bytes()` constructor, and distinct `numeric.divide` and `prelude.time.divide` calls; its failure companion requires legacy `path_string_*` and Str-based trapping filesystem imports to be rejected. Source and bytecode checks, matching disassembly, malformed bytecode and legacy extension rejection, bare-path execution, default compile output, arguments, stderr/exit status, help and version, environment override, text and binary file round trips, missing paths, invalid UTF-8, and permission denial on unprivileged POSIX hosts, paired example discovery, explicit artifact and workspace cleanup, deterministic reports, injected output/diagnostic mismatches, missing fixture expectations, nonempty-workspace recovery, isolated inherited environment for `stdlib`, and checkout-bound compiler `source.path` are covered. The canonical check captures one complete runner report during the native oracle smoke execution and checks its exact bytes in both functional smoke modes; standalone targets still run the full runner. |
| Native C11 seed VM | `runner/vm_unit.panack`; `native_oracle_contracts.sh`; portable vectors | **Covered** for strict C11 compilation, bounded decoding and verification, exhaustive truncations, shared and forged malformed artifacts, differential program output, large integers, exact decimals, collections, UTF-8, host arguments/environment/status, nested execution, forged dynamic traps, byte-identical self-hosted compilation, and running the complete compiler. |
| Verified self-hosted seed refresh | `seed_refresh.sh`; `make bootstrap-check` | **Covered** for recorded input digest verification before execution, fresh verified compiler stages 2–4, compiler/library byte identity, exact conformance output, failure preservation, locks/signals/concurrent edits, publication and idempotence. A real refresh uses a restricted `PATH`; failure injection uses a shell fake VM. |
| Reproducible native distribution | `unit/harness/bootstrap.sh`; `make bootstrap-check`; `unit/harness/distribution.sh`; `unit/harness/layout.sh`; `native_conformance.sh`; `release_archive_smoke.sh`; `quick_start.sh`; `make package` | **Covered** for seed verification, corrupt-seed rejection in an isolated checkout with shared VM inode/byte preservation, stage-2/stage-3 compiler and standard-library identity, installed layout with bundled logical standard-library imports, canonical release and bytecode version reporting, native conformance, and a friendly single-root archive containing the launcher, native VM, compiler seed, standard-library sources, license, user-facing release documents, and the complete tested example set. Distribution regressions also exercise functional compiler handoff, packaging, checksums, and the documented quick start from a checkout path containing spaces and parentheses, plus an installation destination with those characters. The archive structure test rejects unsafe or unexpected paths, files, ownership metadata, and platform sidecars; checksum coverage recomputes and compares the published SHA-256 digest, and a relocated packaged tour example executes with its exact expected output. The exact-artifact release gate relocates the final archive, removes development tools from `PATH`, creates its inputs outside the checkout, and verifies help, version, source checking and execution, compilation, bytecode execution, argument forwarding, standard-library discovery, and malformed-bytecode rejection. Alpha.12 extended that relocated archive gate to exercise inventory, inventory-check, coverage-run, coverage-session, coverage-aggregate and coverage-report using the namespace trip-planner example. The current SP1 first-gate acceptance adds the two-application shared-library and package-tree relocation fixture against the packaged, relocated compiler, VM and standard library, including source and saved-bytecode execution from an unrelated working directory. The final package gate extracts its source and expected transcript from the packaged installation guide, then verifies checksum, install, version, check, source execution, compilation, bytecode execution, upgrade, and removal from a clean home and runtime-only `PATH`. Workflow contract coverage verifies PR and main-only push triggers, cancellation of superseded PR runs, and shared canonical suites across the validation matrix plus isolated full coverage on each packaging platform. Native build-flag coverage checks the optimisation default, user overrides, and retained strict C11 warnings. Workflow contract coverage fixes the independent packaging matrix at Ubuntu 22.04 x86-64 and macOS 15 arm64, retains checksums and build provenance beside both archives, and rejects premature publication. The tag workflow additionally requires an exact canonical version tag, complete validation, both successful package jobs, downloaded checksum and provenance verification, and write permission isolated to final prerelease publication. |
| CI-only validation routing | `scripts/ci_scope.sh`; `scripts/validate_change.sh`; `tests/ci_scope.sh`; `tests/workflow_yaml.sh`; `tests/unit/harness/layout.sh`; `tests/source_coverage/route.test.cjs` | **Covered** for the explicit configuration-only allowlist, workflow-only versus mixed-product routing, matching local/hosted focused checks, YAML syntax and top-level job structure, source-coverage skip gates, stable required-check results, and existing workflow/layout contracts. Product paths and unlisted CI inputs retain full validation. |
| Public bug reporting | `.github/ISSUE_TEMPLATE/bug_report.yml`; `unit/harness/layout.sh`; `CONTRIBUTING.md` | **Covered** by a required GitHub issue form for version, platform, minimal source, command, expected behavior, actual output, and saved-bytecode behavior; blank issues are disabled and security reports are redirected to the private channel. |
| Public project website | [website repository](https://github.com/sproates/panackelty-website) | Independently validated and published; no core website test dependency. |
| Short-circuit `&&` and `||` | `runner/vm_unit.panack` | **Covered** for avoiding an unsafe right-hand expression. |

## Modules, compilation, bytecode, and CLI

| Behavior | Evidence | Status and remaining work |
| --- | --- | --- |
| `panack` command identity and `.panack` source extension | `functional/cases/cli_commands`; `functional/cases/cli_check_disasm`; all discovered functional programs | **Covered** for help output, canonical source discovery, and rejection of the former `.nu` extension. |
| Release identity | `functional/cases/cli_commands`; `unit/harness/layout.sh`; installed-distribution test; `native_conformance.sh` | **Covered** for one canonical semantic prerelease version, source-checkout and installed `panack --version` output, bytecode-format identity, and absence of a duplicated release literal in the launcher. |
| Relative import resolution | `fixtures/compiler_contracts/imports`; modules functional case | **Covered** for a successful quoted relative path through an explicit namespace alias, plus source and bytecode execution. |
| Logical import resolution | `fixtures/compiler_contracts/imports`; self-hosted driver tests; option/result and standard-library functional programs; installed-distribution test | **Covered** for canonical extensionless `stdlib/` and `project/` imports, quoted and suffixed compatibility, entry-root behavior from nested modules, load-once canonicalization, reserved standard-library ownership, invalid paths and suffixes, source/bytecode execution, and installed resource discovery. |
| Namespace resolution (P2 intermediate) | `runner/compiler_module_bindings_unit.panack`; namespace fixtures through `runner/compiler_integration_unit.panack`; `functional/cases/cli_diagnostic_display` | **Covered** for raw dot calls, qualified types/references/patterns and nested type leaves; namespace/selective imports and re-exports retaining original function/nominal/variant IDs; private access and transitive invisibility; import/local/type-parameter collisions; shared diamond traversal, missing/duplicate/cyclic graphs; source spans and fail-closed parser/checker/purity/emitter/codec/public CLI paths, including unmarked qualified uses and absent bytecode output. Existing declaration-origin tests remain. **Covered** staged declaration/signature identities: original-ID public reachability, nested generic/array/callable privacy, binder-position substitution, core aliases, callable effects and guard helper access including receiver methods and enum re-exports. Public CLI privacy failures remain positioned and write no bytecode. **Covered** identity-bound body structure, lexical binder ownership/assignment reuse, annotations and known Void rejection, direct/qualified/helper argument and return compatibility, same-spelled nominal distinction, explicit generic binder substitution, callable effect identity, reserved method/direct-call distinction, retained constructor/core-alias identities and explicit pending proof checks. Public CLI nominal-body failures retain source ownership and write no bytecode. **Covered** ordinary scalar operators, Bool conditions and branches, typed iterable/index paths, lexical interpolation (ordered/repeated references, escapes and invalid scopes), known Void failures and invalid/deferred/checked-subset status. Guarded conversions and local-identity bounds prove positive cases, reject known failures and invalidate only reassigned locals; unavailable proofs and unguarded Nat subtraction remain deferred through nested conditions and loops. Mixed Rat/integer joins retain explicit obligations; nested child obligations are not erased by known result types. `functional/cases/expression_contracts` checks exact results, loops, interpolation and short-circuit traps through source and bytecode; public CLI fixtures check positioned failures and the unchanged execution gate. **Covered** identity-based record/variant construction, nested arrays and branch evidence, nominal field lookup, payload types/immutability, exhaustive/duplicate variant identities, argument-only generic inference, rigid caller parameters and explicit type arguments. Shared expression holes retain contextual constraints across calls and statements; conflicting/recursive evidence rejects, inferred locals cannot borrow later evidence, and unresolved retained children remain deferred. **Covered** core and indirect-call contract matrix for arity, arguments, results, callback inputs/results/effects, reserved identities, and namespace/value resolution; async indirect calls remain explicitly deferred. `functional/cases/aggregate_inference` checks legacy source/saved-bytecode behavior, while namespace CLI fixtures preserve positioned errors and absent artifacts. **Covered** staged 6d proof/effect checks for guarded conversions and arithmetic, reassignment invalidation, pure helper identities and async qualified calls/await; source and saved-bytecode entry runs assert distinct values from same-spelled imports. The compiler leaf namespace fixture also checks imported byte-codec body identity, all ten `Path` core-call output contracts (including nominal `PathError` results) and exact Path type/arity diagnostics, plus exact invalid arity/type diagnostics for byte construction, both argument positions for append/concat/index access, length access, UTF-8 conversion and quotient contracts. It selectively imports the documented byte, option/result, environment, testing and time APIs, verifying byte/text round trip, generic results, a controlled host environment read, exact assertion reports, duration arithmetic and checked division errors through source and saved-v9 execution. **Covered for staged CLI source loading (6e)**: multi-file execution invokes only the entry module main; `..` imports and symlink traversal are rejected, and failed compilation leaves no bytecode. **Covered for staged saved-bytecode loading (6f)**: a two-module artifact with same-named callable declarations is compiled, all source files are removed, then the artifact validates and runs with exact output and only the selected entry main. The existing bytecode v9 format is sufficient; the checked-in bootstrap seed still preserves the migration gate. **Covered for staged core/bootstrap loading (6g)**: a root-level staged entry and compiler submodule share the automatically loaded core `Option`; source and saved-v9 execution select only the entry. Parent-root and symlink imports reject without writing an artifact, and the temporary source root cleans up empty. **Accepted in merged PR#358**: source-map/explain/locate replay, coordinated cutover, seed fixed points, native/browser/installed acceptance, and the maintained 59-root identity audit. Whole-body constraint errors use the enclosing function span; some type/pattern use locations may fall back to declaration/match spans. |
| Namespace example set (RM#149) | `examples/namespaces/trip_planner/main.panack`; `examples/namespaces/twin_sensors/main.panack`; `examples/namespaces/public_api/main.panack`; `runner/main.panack`; `unit/harness/distribution.sh` | Three self-contained example directories pass exact-output source, compile, and saved-bytecode checks. They demonstrate a multi-file trip planner with aliases, selected imports, records and entry-only `main`; two modules with distinct same-named qualified record types; and a consumer of a public re-export facade with a private implementation helper. The relocated release archive also contains every support module and executes the trip planner with exact output. |
| Staged namespace identity emission and root confinement | `runner/compiler_module_bindings_unit.panack`; `runner/compiler_loader_confinement_unit.panack`; `runner/compiler_driver.panack` | **Covered for the checked subset**: same-spelled imported functions, nested generic records, enums and nested payloads lower to distinct v9 identities; same-spelled guarded-type predicates resolve to their originating helpers; imported callable values with the same name are passed as `PureFn` and invoked indirectly, returning distinct expected results in source and saved-bytecode runs. The aggregate/pattern fixture constructs same-named `Item`, `Envelope` and `Outcome` declarations, reads nested fields, and matches same-named variants; exact values are asserted for source and saved-bytecode execution. Their bodies also exercise local bindings, mutable assignments, arithmetic, array iteration, branches and returned values. **6d proof/effect emission is covered for this staged subset**: inline guard proofs enable conversions/arithmetic, imported predicate identities remain distinct, reassignment invalidates proof facts, and async imported functions preserve qualified targets and async/await behavior through source and saved-v9 execution. The internal Unit expression now binds as a checked value so async `main` can be emitted. **6f standalone saved-bytecode loading is covered**: the staged compiler emits a two-module artifact, the test deletes entry and imported sources, and the artifact still validates and executes with distinct imported identities and only the entry module main. The existing v9 format suffices. Deferred and invalid checked bodies are rejected by emission. Stage-2 source CLI tests reject `..` escapes and symlink traversal and ensure a rejected compile writes no artifact. Stage-2 compiler source builds use an explicit isolated bootstrap root; `tests/namespace_seed.sh` now checks the refreshed stage-1 seed against explicit `project/` imports, exact source output, and saved-v9 execution after source removal. **Covered for 6g core/bootstrap staging and integrated slice-6 acceptance**: the root-level entry uses the explicit bootstrap root to load compiler submodules and shares the implicit core `Option` identity across modules. `compiler_driver.panack` now exercises callable and ordinary-body emission, same-spelled generic aggregates and patterns, guard proofs, async calls/await, source checking and execution, compilation, source deletion, then saved-bytecode checking and execution in that same staged program. Assertions check exact values and fail if an imported module `main` runs. Existing staged `..` and symlink rejection cases still assert no artifact publication; temporary inputs and outputs are removed. **Accepted in merged PR#358**: source-map/explain/locate replay, coordinated cutover, seed fixed points, native/browser/installed acceptance and the maintained 59-root identity audit. |
| Cycle detection | `fixtures/compiler_contracts/imports`; `functional/failures/import_cycle` | **Covered** for a two-module cycle through internal and public CLI paths. |
| Import validation, load-once behavior, and duplicate declarations | compiler import tests; self-hosted driver tests; `functional/failures/missing_import`, `invalid_import_suffix`, `invalid_logical_import`, and `invalid_logical_segment` | **Partial** — missing files, invalid suffixes, logical traversal and segment validation, canonical logical load-once behavior, and cycles reach focused or public CLI paths; add duplicate imported names and absolute-path functional cases. |
| Source executes only through bytecode and VM | Functional harness runs every program from source and compiled bytecode | **Covered** at the public CLI boundary. |
| Entry point and isolated call frames | Recursive Euler and memoized-Fibonacci functional examples; helper programs; `functional/failures/missing_main` and `main_parameters` | **Partial** — missing and parameterized `main` reach the public CLI; add recursion-depth and frame-isolation failures. |
| Bytecode header, version, and serialization | `runner/bytecode_unit.panack`, `runner/bytecode_native_unit.panack`, shared portable vectors and codec goldens, and compiled functional programs | **Covered** for the compact version-8 binary layout, header, version, truncation, trailing data, function records, opcodes, tagged scalar values, minimal numeric encodings, canonical function ordering, repeated-compilation identity, byte-identical load/reserialize round trips, and implementation-neutral golden artifacts. |
| Verification of emitted and untrusted bytecode | direct C `unit/vm/native_modules.c` verifier tests, native/Panackelty malformed-vector probes, and retained bootstrap-only source-build hook and limit safeguards | **Covered** for compiler output entering the VM, documented structural rejection rules, portable malformed artifacts, pre-decode artifact size, and versioned count, text, numeric, and collection limits. Static stack-shape validation remains a hardening gap. |
| Frozen bytecode execution contract | `runner/vm_unit.panack`; `fixtures/vm_contracts`; `unit/vm/native_modules.c`; native C and runtime suites | **Covered** for operand order, isolated frames, direct/indirect calls, dynamic callable validation, return delivery, conditional stack effects, typed collection methods, Unicode reversal, and fixed native traps for forged failures. Every version-9 instruction and value rule is specified in `src/bytecode/FORMAT.md`. |
| `run` source, `compile`, and `run` bytecode | Functional harness | **Covered** with exact stdout assertions over all discovered programs. |
| Bare-path run shorthand | `functional/cases/cli_commands` | **Covered** for source and bytecode input. |
| Compiler diagnostic excerpts | `fixtures/compiler_contracts/diagnostics`; positioned failure fixtures; CLI display edge cases; release archive smoke | **Covered** for source snapshots, imported errors, line/caret output, tabs, Unicode/control escapes, CRLF, EOF, empty lines, missing-source/invalid-position fallback, and all four source commands. |
| `check` and `disasm` commands | invalid source cases; `test_check_accepts_source_and_bytecode`; source/bytecode parity and malformed-artifact disassembly tests | **Covered** for successful source and bytecode input, exact source diagnostics, equivalent disassembly, and malformed bytecode rejection. |
| Default and explicit compile output | discovered-program compilation; `functional/cases/cli_commands` | **Covered** for `-o`, the beside-source `.bc` default, and suppression of artifacts after invalid input. |

## Generic source functions

`runner/compiler_contracts_unit.panack` checks fixed expectations for inference,
explicit type arguments, lexical type scope, nested and guarded types, empty
collection evidence, argument-order independence, recursion, callable parameters,
invalid declarations, conflicting evidence, unresolved types, unused invalid
bodies, and purity. Parser round trips preserve type lists and indexing. Emitter
checks compare fixed independent disassembly and require one erased function body.

The `generic_functions` example exercises imported Option/Result/array helpers
through source and bytecode execution, and the native VM suite compares it with
fixed independently reviewed output. Functional failure fixtures cover ambiguous inference,
conflicting types, explicit type arity, abstract arithmetic, purity, and generic
main rejection. Bootstrap validation includes the generic standard-library
helpers in its stage-2/stage-3 compiler and library identity checks.

## Deliberately postponed behavior

Mutable collection elements, generic constraints, explicit checked construction,
traits, package management and bytecode compatibility guarantees remain deferred.
Named function references, async/await and finite concurrent TCP servers are
implemented; general source spawning, resource scopes and parallel execution
remain outside that delivered scope. Extend tests when a postponed feature
becomes accepted language behaviour.

## Coverage backlog: groomed candidates

### Measurement and evidence reconciliation — candidate

1. Design and implement `.panack` source mapping, instrumentation and report
   aggregation, including compiler execution, nested VMs and subprocesses.
2. Establish line/function and branch baselines with explicit scope, eligible
   unexecuted files, exclusions, source identity and collection-failure handling.
3. Publish `.panack` results separately from native C coverage; define regression
   policy only after validating the denominator and measurement correctness.
4. Reconcile matrix rows against current probes and fixtures, including migrated
   names, already-tested negative cases and retired-runtime references. Preserve
   historical provenance in fixture inventories; do not relabel it as active code.

Known correctness or safety defects preempt measurement work. High percentages
are not an acceptance substitute for assertions, negative tests or invariants.
The [systematic invariant-testing candidate](../docs/roadmap/records/groomed-development-and-engineering-work.md#systematic-invariant-testing)
extends existing deterministic, source/bytecode and bootstrap checks with one
bounded generated-input or semantics-preserving transformation family. It does
not depend on source-coverage publication. Planning adds no new test evidence;
individual matrix rows retain their evidence status until verified.

### Delivered safety and public-contract foundation

- [x] Add adversarial bytecode verifier tests for every documented structural
      rejection.
- [x] Add runtime traps for forged `Nat` underflow, invalid bytes/UTF-8, missing map
      keys, division by zero, and malformed stack behavior.
- [x] Add functional coverage for `panack check` and `panack disasm` on both success
      and failure paths.
- [x] Add text and binary file I/O round trips plus missing, denied, and invalid
      path failures.

### Compiler correctness — candidate

1. Expand guarded-type, purity, name-resolution, and binding diagnostics.
2. Cover record, enum, match, and generic failure cases.
3. Cover module load-once behavior, duplicate declarations, and invalid imports.
4. Expand parser edge cases against the implemented grammar; blocks and
   declarations already have direct probes.
5. Check assertion quality for selected high-risk cases; evaluate bounded
   mutation or perturbed fixtures, with cost measured before broader adoption.

### Further completeness and hardening — candidate

1. Fill remaining numeric, string, collection, and control-flow edge cases.
2. Extend existing deterministic-compilation and canonical bytecode round-trip
   comparisons only where new edge cases are identified.
3. Expand the direct lexer/parser/resolver/checker/purity/emitter/driver probes
   against measured and behavior-specific gaps; the compiler corpus is already
   substantially broader than its historical skeleton program.
4. Expand native branch coverage and keep this behavioral matrix as the
   primary completeness measure.

## Validation performance regressions

- `functional/cases/string_boundaries` checks length, indexing, slicing, and
  prefix offsets on ASCII, mixed-width Unicode, combining characters, empty and
  NUL-containing strings, plus concatenated, interpolated, reversed, and decoded
  values. The ordinary functional and native-conformance discovery paths run it.
- `NativeExecutionTests.test_string_index_and_slice_boundaries_still_trap`
  retains empty, past-end, huge-index, reversed-slice, and past-end-slice traps
  across the ASCII fast path and non-ASCII traversal.

## Rational and Unit evidence

`compiler/test_rational_unit.py` checks both frontends for inference, generic
payloads, callbacks, conversions, and invalid type combinations.
`runner/vm_unit.panack` and fixed numeric expectations cover normalization,
large integers, signed arithmetic, exact conversion failures, zero divisors,
and Unit behavior; seeded rational arithmetic is checked against `Fraction`.
`functional/cases/rational_unit` runs through source and compiled public CLI
paths, including collections and `Result[Unit,Str]`. Functional conversion
failure cases exercise both paths. Forged runtime fixtures check operand types
and rational remainder rejection. Codec tests check canonical, deterministic
serialization and round trips; version-8 vectors preserve legacy rejection.
Rounded decimal conversion and Rat/Unit guarded-type bases remain unsupported.

## Path, Duration, and Instant evidence

`runner/compiler_contracts_unit.panack` checks fixed expectations for opaque value
use, generic storage, forbidden constructors/fields, wrong arguments, reserved
names, and pure-clock rejection. `runner/host_runtime_unit.panack` exercises native path spellings and verifier purity.
Fixed host conformance output also runs in `native_oracle_contracts.sh`.
`unit/vm/native_faults.c` injects the native clock failure and asserts the
structured `ClockUnavailable` result.
The shared forged-runtime corpus rejects wrong operand tags and records forged
under opaque type names in both VMs.

`functional/cases/host_types` covers empty/NUL paths, non-UTF-8 bytes, checked
text conversion, lexical append and parent operations, exact equality, signed
and very large durations, fractional nanosecond rejection, zero division,
monotonic reads, and deadline arithmetic through source and compiled public-CLI
execution and native/oracle conformance. The prelude and fixed-point bootstrap
gates include the new module. Native clock failure injection is covered by the fault harness. System
suspension and non-POSIX hosts remain uncovered; a nanosecond representation is not a clock-accuracy claim.

## Typed host capabilities

`tests/runner/host_runtime_unit.panack` covers structured filesystem failures,
symlinks, temporary permissions and uniqueness, raw filenames where supported,
process environment/cwd isolation, byte-exact 128 KiB simultaneous streams, early stdin closure,
exit/signal outcomes, timing bounds, and checked decoding. Compiler host-type
tests cover operand types and purity; forged-runtime fixtures cover invalid
operands across both VMs. The `host_capabilities` and `host_process` functional
cases run source and bytecode through the public CLI and native conformance.
They include combined output exhaustion, absent executables, invalid environment
entries, negative/oversized/zero timeouts, and descendants retaining output pipes.
The native fault harness adds allocation failures and selected process, clock,
sleep and filesystem syscall failures. All errno mappings and real system
suspension remain outside this focused coverage.

## Native VM module and memory contracts

`unit/vm/value_depth.c` runs verified-bytecode array/record/variant construction
at depth 30,000 on 512 KiB native thread stacks, with per-child deadlines. It
checks complete rendered bytes, normal/trap/cancel cleanup and verified closure
retention of deep graphs. The fault harness checks rendering stack growth failures
and allocation-free destruction. Existing alias/backing-store and host-owner
contracts remain in the full native suite. These cases do not establish safety
of every recursive VM operation.

`tests/native_headers.sh` compiles every native header independently
and twice to check self-containment and guards. Fixed independent signatures compare every builtin's
arity and purity with the native registry while requiring a non-null handler.
Its direct C harness, `native_modules.c`, exercises copied byte/name ownership,
retained collection children, exact arithmetic without operand mutation, Unicode
offsets and invalid encodings, frame cleanup on return and trap, partial operand
underflow, nested calls, and builtin routing/error propagation.

The harness checks all truncations and 7,168 single-byte mutations of a minimal
version-8 artifact, decoding/verifying and releasing partial programs without
executing mutated code. This complements the existing structural/semantic forged
artifact corpus and native end-to-end tests. Regression assertions cover released
operands on range/index stack underflow and rejected nested bytecode cleanup. `make native-sanitize` runs the C harness
and native loader/execution suites with address and undefined-behaviour checks.

`runner/vm_unit.panack` drives the separate C fault harness to fail every allocation position
in representative decoder, constructor, frame-growth, numeric, nested-execution,
process and file-I/O operations. They assert that tracked allocations, descriptors
and child processes return to baseline. Rich compiled programs exercise callable
values, interpolation, loops, persistent collections, variants and traps with
live caller values. Selected clock/pipe/fork/poll/read/write/open/fstat/ftruncate
failures and retryable interruptions exercise host cleanup and result contracts.
Wrappers track VM allocations and selected descriptors, not libc internals.

A valid artifact containing all 22 opcodes and all six constant forms supplies
every truncation, eight bit flips and six boundary substitutions per byte;
mutated code is decoded/verified/released, never executed. Seeded arithmetic
vectors compare signed limb boundaries and 100-digit operands with independent
integer expectations, and decimal scales through +/-4096 with frozen exact
fraction results. Persistent
array versions share children across nonsequential release. Exact-output checks
and `functional/cases/vm_numeric_boundaries` cover quotient formatting and large
numeric boundaries through the native VM and the public CLI.

Regressions found by these tests include partial-program/record cleanup, failed
frame-growth ownership, ignored expression-allocation failures, incomplete nested
argument construction, bigint temporaries and full-width unsigned conversion,
allocation-dependent decimal comparison, and decimal division trailing zeros.

CI runs `make native-sanitize` and `make native-coverage`, publishing native
line/branch summaries and HTML. The [public report](https://sproates.github.io/panackelty-coverage/)
is published by the independent `panackelty-coverage` repository from successful
trusted `main` validation, with source identity and archive date. That repository
owns report-selection/navigation and full deployed-report verification tests.
Website assembly, compatibility landing pages and live asset verification
now belong to the website repository. The independent production publisher
passed initial live verification in run `36933404078`. PR #203 website cutover
passed live byte/MIME/provenance verification in Pages `36935939432`; both old
entry points match the merged landing, which was visually inspected. Manual
coverage refresh `36938661919` advanced the independent report to core `5381bc5`
and verified every file without another website publication. Scheduled-event
delivery and core-only production no-op evidence remain open under #187.
This publication does not add language or native branch coverage.
The initial local baseline is approximately 85%
lines and 79% branches; this measures the native corpus, not every full-suite
execution. Host error paths, rendering and nested execution retain gaps.
An opt-in [coverage-guided decoder/verifier harness](fuzz/README.md) now supplies
bounded sanitizer campaigns. Exhaustive syscall/errno combinations and unbounded
ownership sequences remain follow-up work. Passing sanitizers is evidence for
exercised paths, not proof of all memory safety.

Direct compiler coverage migration is complete. The contract and integration
probes provide 201 and 51 assertions respectively; the fixture README maps every
remaining original compiler method and maps retired differential evidence to fixed expectations.
Void-valued call arguments (including nested print) are rejected in the current
self-hosted checker and refreshed seed; command regression checks preserve all
four rejection paths and ensure failed compilation creates no artifact.


Direct VM execution and loader contracts run in `tests/runner/vm_unit.panack`
against the portable corpus in `tests/fixtures/vm_contracts`. Its 177 assertions
include native module, bigint and allocation-failure wrappers; header isolation
runs in `tests/native_headers.sh`. `make native-vm-contracts` runs this group,
and `make unit`, `make check-vm`, sanitizer and coverage gates include it.
The VM corpus checks 61 fixed execution contracts, including 21
per-artifact C return-kind assertions. Fixed independent arithmetic expectations
and builtin signatures run in `make native-oracle-contracts`.

Direct host, runtime and standard-library assertions run in
`tests/runner/host_runtime_unit.panack` with reviewed source and malformed
bytecode fixtures in `tests/fixtures/host_runtime`. The probe asserts native
process, file, path, environment and timing contracts and exact testing-library
reports. Direct C host checks and forced failures run under instrumentation.
The [migration inventory](fixtures/host_runtime/README.md) maps all 37
former methods: 31 migrated to direct native evidence and the final six replaced
by fixed oracle fixtures and native/bootstrap cross-checks. Functional source and bytecode cases still verify
public behaviour on both supported platforms.

## Differential oracle retirement

Live compiler/VM comparisons are replaced by fixed native expectations, 1,800
integer and 422 decimal observations, 96 exact rational results, 82 builtin
signatures, five artifact goldens and compiler/library bootstrap identity.
All 21 successful shared VM artifacts also assert Void return kind in C.
The full case mapping and retained bootstrap-only exceptions are in
[ORACLE_REPLACEMENT.md](ORACLE_REPLACEMENT.md).

## Native development harness evidence

`make unit` includes all 31 migrated development methods through `tests/harness.sh`.
`make harness` also runs on both supported CI platforms. Shell groups
preserve repository/release/website contracts, configurable build flags, exact
archive and installation manifests, ownership and path safety, checksums, relocation,
spaced checkout/compiler paths, timer records/status, corrupt-seed rejection and
all runner report/output/fixture/cleanup/containment failures. The native supervisor
retains command timeouts and binary streams; extra tests reject signal/timeout/status
mismatches and unsafe archives. See `HARNESS_MIGRATION.md` for the complete inventory.
The final 21 implementation-only methods retired with their implementation.
`make policy` rejects source, shebang and command dependencies, with adversarial
controls. The five clean `make check-no-interpreter CI_SUITE=…` partitions run
on both platforms in the `next` nightly and every full `main` Check. A full PR
to `next` runs a bounded Linux compiler/runtime smoke plus the P5 late-DNS
timeout/cancellation case in source and saved-bytecode mode; the larger Linux
validation, platform matrix and package jobs run nightly. The merge push skips
the product smoke. `tests/ci_partition.sh` checks dispatch, the PR/nightly
split, package-smoke selection, invalid suites, failure propagation and shared
canonical targets. Stable gates retain their names on both branches; sanitizer
and coverage jobs retain their independent instrumented corpus.
Sanitizer CI partitions VM contracts, ordinary oracle cases, and the nested
functional runner. `tests/ci_sanitize.sh` compares standalone and partitioned
operation multiplicity and injects compile, verify, execution, stderr and output
failures; invalid selections fail before executing the VM. The standalone
sanitizer and coverage targets execute all three shared implementations.
`tests/ci_scope.sh` checks Make's expanded prerequisite graph so standalone
package-aware suites prepare the separate package tool even in a clean build,
while the native VM build remains independent. `tests/ci_sanitize.sh` also
checks that ordinary CLI/package-tool preparation precedes each instrumented
suite, whose artifacts live in a separate build directory.
Distribution regressions also retain the shared VM inode and bytes while
building and installing from an isolated checkout, detecting accidental relinks
that can disrupt concurrent compiler commands.
The spaced-checkout fixture gives clean toolchain preparation and archive/release
checks separate bounded commands, retaining the same content and relocation
assertions without sharing one timeout across compilation and acceptance.
Installation from prepared artifacts rejects unexpected HTTP-server compilation;
its build prerequisite is the package-tool artifact rather than a phony target.

`tests/ci_partition.sh` executes the actual canonical unit recipe with stubbed
suites at one, two and three workers. It checks exact suite multiplicity, worker
allocation, concurrent harness/compiler starts, runtime ordering after both
succeed, and failure propagation from each suite. Bounded marker waits reject
a serial regression without hanging the test.

Runtime scheduling controls inject failures into each concurrent branch and
use a FIFO rendezvous to check overlap without relying on elapsed timing.
`tests/ci_conformance.sh` proves that the source and bytecode partitions, with serial and parallel workers, together
perform the standalone conformance observations. Controls reject failed commands,
unexpected output/stderr, accepted negative cases and invalid mode selections.

Manual release initiation is covered by `unit/harness/release.sh` and workflow
contracts in `unit/harness/layout.sh`. Controls reject unconfirmed source/version,
non-main dispatch, noncanonical tags, invalid events and ambiguous changelog
notes. All three release checkouts pin the event SHA; tag identity and artifact
provenance are checked before publication. Live GitHub publication is verified
by the release workflow; local tests do not claim to exercise GitHub permissions.
The publication block also runs against disposable local Git remotes with a
stubbed GitHub CLI: real tags must be annotated, retries preserve their object,
and lightweight/wrong-commit tags prevent release creation.

Detailed profiling contracts in `unit/harness/validation.sh` cover disabled and
enabled execution, byte-exact streams (including NUL), arguments with spaces,
nonzero exits, appended rows, nested parent/run context, report-write failures
and a complete program through the public CLI. Profiling does not replace any
existing validation or change its timing budgets.


CI routing and documentation regressions in `tests/ci_scope.sh` cover the entire
PR delta, merge-base divergence, additions/deletions/renames, unknown/packaged/
audited process and unlisted policy paths, mixed changes, executable/symlink documents, unusual filenames,
missing revisions, valid and broken local links, incoming deleted-file links,
conflict markers, NUL bytes, incomplete links, and failed/cancelled/skipped
classifier outcomes. Workflow contracts retain both named package checks and
the test check, ensure their bounded result guards run unconditionally, reject failed/cancelled
execution results, and require cancellable full-route execution jobs. These tests need only shell, Git
and the existing native command allowlist; no compiler bootstrap is needed.
Independent component cases assert retention of compiler, bytecode, runtime/TCP,
bootstrap, package and browser consumers. Local/committed-plan parity, staged
reversals, untracked inputs, missing refs and committed whitespace are covered.
The real local entry point and Makefile run in a fixture without compiler sources
and with compiler/network commands forbidden, asserting no native artifacts,
read-only planning and propagation of document failures. Workflow contracts
require the shared selector in all three validation consumers.

## Validation reuse contracts

`unit/harness/probes.sh` covers content-based probe invalidation (imports,
additions/deletions, restored timestamps, seed and VM changes), corrupt bytecode,
missing digests, failed builds, edits during compilation, paths with spaces,
execution of cached probes, compile-only copies, missing inputs, failure
propagation and cleanup. Batch tests prove concurrent execution, deterministic
stdout/stderr ordering, preservation of a failed status while all probes run,
serial execution and rejection of invalid concurrency limits.
It also proves check sessions reject ambient report paths, allocate fresh state,
clean up on success/failure and preserve command status.
`runner/report_capture_unit.panack` checks exact successful capture, absent
optional destinations, stdout/status/signal/stderr mismatches, host errors,
write failures and cleanup. Existing smoke-report and fixture-runner fault
injection remains in place. Reuse does not change any language coverage status.


## Async/await slice (issue #102)

Compiler effect contracts cover direct/indirect activation, bare calls, ordinary
and pure contexts, blocking helpers/callbacks, AsyncFn conversions, nested awaited
arguments, generic helpers and entry-point results. The public CLI case covers
source and saved bytecode success/error branches and 128 nested async frames;
negative CLI fixtures reject bare calls and blocking effects.

Native async contracts enumerate all caller/callee/activation combinations,
including forged indirect edges, and exercise typed completion schemas, bounded
queues, independent progress, wrong-session/generation/duplicate deliveries and
cancellation before registration, during waits, after enqueue and after delivery.
Allocation sweeps cover typed completion construction, delivery and destruction.
This is fake-host evidence, not real network producer quiescence or source scopes.

## Website content and examples

Displayed examples are checked against the selected released toolchain in the
[website repository](https://github.com/sproates/panackelty-website). Core retains its independent source/bytecode
functional suite and packaged quick-start acceptance.

## Implicit core and method migration

The `core_methods` functional case exercises import-free Option/Result construction and matching across modules, method chaining, explicit empty-array element types and unrelated global names. Parser/checker unit contracts cover private dispatch, wrong receivers and comparator purity/type errors. Existing stdlib assertions retain stable-sort and Unicode suffix edge cases. The migrated playground examples are compared through native CLI and browser execution. Existing fixed bytecode oracles remain independent: unused core algorithms must not alter their artifacts.

## Native async TCP request/response

The bounded `tcp_exchange` contract is covered by `tests/unit/vm/tcp.c`, the
TCP allocation sweep in `native_faults.c` and public-CLI `tests/tcp.sh`.
Evidence covers binary/fragmented and empty transfers, response bounds, refusal,
timeouts, independent progress, destruction cleanup, embedded opt-in and source
and forged-bytecode effect checking. The WASI runtime test requires explicit
unavailability. These checks do not establish DNS/TLS, server APIs, source
spawning, arbitrary network stress or exhaustive kernel-error coverage.


## Bounded TCP server

`unit/vm/tcp_server.c` covers fast progress beside a stalled reader or outbound
await, slot reuse, request/response limits, empty data, client/admission expiry,
stop/drain and destruction (including final admission racing writable clients
with zero grace), handler traps/malformed results, finite computation
budgets, bind conflict, foreign handlers and separate embedded capabilities.
`native_faults.c` sweeps successful server allocations and cancellation lifetimes;
both EOF and streaming owners are covered. Injected socket/bind/listen/accept/
poll/read/write/clock failures track all server and accepted descriptors.
`tcp_serve.sh` runs source and saved-bytecode programs
against independent binary/fragmented/empty peers, checks ordered success/error
reports, and exercises busy-handler fairness and source typing/effect rejection.
Both bytecode verifiers reject the independent server arity/effect fixtures.
The pre-server seed's `legacy-server-name.hex` preserves old user-function behavior.
Browser runtime tests check explicit listening rejection.

The streaming prerequisite additionally tests a complete source and saved-bytecode
server whose client keeps its write side open while awaiting a reply. Unit tests
exercise context delivery, bounded incremental reads, cumulative request-limit
failure and rejection outside an owner-enabled server child.

Evidence covers finite EOF-framed TCP and its bounded streaming prerequisite;
it does not establish server-side HTTP interoperability, TLS/IPv6, general source
spawning, unbounded service operation or large-scale reactor performance claim.

## Native HTTP client (P5 proof of concept)

`tests/http_client_package.sh` drives a deterministic local HTTP and HTTPS
fixture through both source execution and saved bytecode. It covers successful
and non-2xx responses, repeated headers, informational responses, chunked and
close framing, truncated and conflicting response framing, body limits, URL
validation, deadlines, trusted TLS, host-name verification and untrusted
certificate rejection. GI#586 additionally checks non-verification handshake
failure with a certificate-free test peer, the package stream verification
category, crawler non-retry classification, and safe TLS rendering. Both client
facades retain source/saved checks; `tests/package_https.sh` checks the specific
verification diagnostic and unchanged credential-redaction expectations against
its documentation snapshot. Its local CA is selected with `CURL_CA_BUNDLE`; peer and
host verification stay enabled. It also installs into an isolated temporary
prefix and checks the installed package in source and saved-bytecode mode. The
script is part of the functional suite. `tests/unit/vm/http.c` rejects malformed
native-service arguments before opening a connection and repeatedly destroys
HTTP requests and HTTPS handshakes in progress, checking that the peer observes
connection closure. The native fault sweep exercises project-owned transport
allocations and result construction through connection failures.
These cases do not establish redirects, proxy behavior, connection reuse,
IPv6 or arbitrary malformed-wire fuzzing.
The native unit suite deterministically exercises the deadline/readiness boundary:
readiness before the deadline is accepted, while readiness at or after the
deadline times out. The `tls-late` fixture also delays a real TLS server flight
past a 100 ms deadline and verifies `Timeout` for source and saved bytecode
before attempting to deliver that flight. The `dns-late` fixture interposes a
local resolver for a reserved test hostname, delays completion past the 100 ms
deadline, verifies `Timeout`, then keeps the VM alive with a separate loopback
request until the cancelled resolver returns. It covers source and saved
bytecode without external DNS. The paired `dns-failure` case returns a
deterministic unknown-host result and checks the public `DnsFailure` mapping
for source and saved bytecode. `connect-failure` reserves and closes a loopback
port, then checks the public `ConnectFailure` mapping for source and saved
bytecode. Platform and sanitizer validation results
belong in the implementation PR.

## Asynchronous confined filesystem operations

`tests/unit/vm/root_read.c` covers copied-input lifetime, root identity, file bytes,
oversize reads, missing paths, traversal and absolute-symlink rejection, process-wide
worker exhaustion, completion/cancellation ordering, and explicit embedded
filesystem permission independent of network permission. Fake completion cannot
complete a filesystem wait. Existing rooted-resolver tests remain the shared
symlink/race conformance evidence.

`tests/unit/vm/root_read_faults.c` walks allocation failures and injects file-open,
metadata, read and worker-creation errors. A paused host read proves that destroying
the operation returns before the read completes, retains its admission slot, and
releases its tracked resources after resumption. Fault controls are changed only
when workers have quiesced; bookkeeping supports concurrent allocation.

`tests/async_filesystem.sh` checks the public API through source and saved bytecode,
including root identity for an empty directory and actual HTTP handlers awaiting
file reads. Both clients in the concurrent exchange must receive the file bytes.
These fixtures are outside the bounded source-coverage corpus. Its manifest lists
`async_filesystem.panack` as unmeasured; this slice changes no measured denominator
or protected coverage threshold and does not collect a new baseline.

## Native HTTP server (P6)

`tests/http_package.sh` exercises the finite `http/server` package with an
independent C peer across source and saved-bytecode server runs. It covers GET,
HEAD, POST, handler failures, unsupported methods, malformed/partial and oversized
requests, concurrent clients, disconnect recovery, orderly shutdown and bind
conflicts. The HTTP 431 assertion retains the full oversized-header input, with
a ten-second connection allowance and a twelve-second peer receive timeout to
avoid racing the former three-second fixture deadline on hosted macOS workers.
Native TCP deadline assertions remain separate and unchanged.
HEAD checks cover empty, Content-Length and chunked request framing,
representation lengths, handler failures, invalid handler responses and parser
errors, asserting that no response body is sent. The package parser suite also
checks HEAD serialization, 404/204 responses and framing validation.
It also runs the Panackelty HTTP client against the server in both
server modes, with the client itself run from source and saved bytecode. The
release-archive smoke separately checks the packaged runnable example against
the independent C peer. These tests establish the agreed bounded HTTP/1.1
interoperability cases; they do not claim TLS, keepalive, pipelining, HTTP/2 or
large-scale server performance.

Website publication conditions are regression-tested directly from the workflow:
skipped browser ancestors must not suppress deployment after successful packaging,
and failed/skipped/cancelled packaging or deployment must never permit the next
stage. Pull requests and workflow cancellation cannot deploy. Hosted production
acceptance remains required because these tests do not emulate GitHub's scheduler.


## Semantic-impact feasibility experiment

`make semantic-impact-experiment` tests pre-change predictions from internal
checker records against actually changed checking and public CLI acceptance.
It covers direct guard/effect consequences, positively justified local proof and
ordinary-call preservation, conditional two-edit effect propagation, recovered
caller boundaries after a type-invalid leaf, nested guard replacement and
mutation invalidation. Pull-request compiler CI runs this separate Node-based
experiment. This is not a general semantic-diff feature
or proof of transitive return guarantees; see the
[report and limitations](experiments/semantic_impact/README.md).

## Native source-map acceptance experiment

`make source-mapping-experiment` now tests the production CLI against independently
specified actual VM function/PC/file/range expectations. Local/imported/generic,
Unicode, inner and earlier indexes, callbacks, function reordering, relocation,
valid non-trapping execution and ordinary bytecode identity remain covered.
Malformed/oversized maps, duplicate records and coherent instruction/source/range
forgeries must fail closed. Core changes, missing/stale/invalid source inputs and
mismatched pairs do too. The old checksum forgery finding is now a rejection
regression against local reproduction, not an accepted metadata weakness.

This additional Node-based suite runs in pull-request Linux/macOS compiler CI.
Post-merge checks retain the regular product suite and skip the same-tree
experiment. It observes the real dispatcher and does not add an interpreter
dependency to `make check`.
The [contract](../docs/guides/SOURCE_MAPS.md) and [experiment](experiments/source_mapping/README.md)
state limits; automatic source-aware runtime errors and programme-wide realistic
usefulness are not claimed.


## U2 frontend source-span foundation

`runner/compiler_source_spans_unit.panack` runs in both the ordinary unit/compiler
suite and `check-compiler`. Its 33 fixed expectations cover every expression
category, nested precedence and associativity, postfix chains, explicit generic
arguments, lowered methods, parenthesised receivers, match-arm blocks, optional
else, await, original-file coordinates, CRLF, Unicode, trailing comments,
bindings/assignments/loops and implicit semicolons. It also checks that synthetic
unlocated ASTs have no invented origin. Expected ranges are literal lexical
positions rather than values derived from the parser under test.

Six compiler integration assertions run complete failing programs through public
`panack check`, `run` and `compile`, asserting exact local binary and imported
generic indexing error locations/excerpts. Existing accept/reject, purity,
control-flow and emitted-bytecode tests remain intact. The native trap assertions consume actual retained spans rather than recovering
ranges by re-parsing. Public source mapping is covered below; automatic runtime
diagnostics remain separate.

The identity-bound body checker additionally asserts exact type-token locations
for invalid explicit type arguments, parenthesized direct calls, receiver calls,
reserved core calls and both excess and missing type-argument counts. Direct and
receiver under-arity cases point to the last supplied type. The source-map CLI
matrix exercises exact imported-expression ranges, lowered ranges, qualified
selection, ambiguous and wrong-module rejection, forged/malformed maps, and
stale entry/import/transitive source closures. `cli_explanations` repeats the
qualified, ambiguous and wrong-identity selector cases through `explain`.

The seed refresh also updates 15 existing functional failure transcripts. Their
rejection status and diagnostic messages are unchanged; expectations now include
newly available excerpts or point to the offending compound expression rather
than its enclosing call. These remain byte-exact assertions, including all
stale-guard failure cases; no diagnostic matching was relaxed.


### U2 instruction-source emission

`compiler_instruction_sources_unit.panack`, registered in both compiler and unit
suites, fixes instruction indices/opcodes and direct/lowered/unavailable ranges
for nested arithmetic/indexing, nonzero offsets, short-circuit operators, both
conditional forms, matches, while/for bodies, map/reduce, direct and indirect
await, arrays, fields, ranges, interpolation and synthetic ASTs. Whole loaded
program checks assert ordered unique indices, function/source alignment after
core pruning and map/plain byte identity, including async, standard-library,
imported/generic and nested match/conditional collection code. The imported
Unicode fixture checks original module, line/column and source slice.

The compiler integration suite executes the complete nested lowering fixture
through the public CLI and asserts its six output lines. The runtime source-map
experiment retains its invalid/stale/missing metadata cases and now proves exact
attribution for inner indexes, binding initializers, earlier indexes and a trap
inside a collection callback. It uses actual emitter entries, not AST-tail
reconstruction. Production sidecar coverage follows below; public source-aware runtime messages
remain future work.

### U2 validated sidecar and public CLI

`runner/compiler_source_maps_unit.panack` checks argument boundaries, portable
identity, deterministic bytes, balanced chunk order, Unicode coordinates, missing
functions/PCs, exact loaded closure and source count/byte caps.
`runner/compiler_source_maps_cli.panack` runs complete programs through public
`panack` commands and verifies direct/lowered/unavailable output, repeated map
and plain/mapped byte identity, execution, corrupt maps, missing pairs, comment
changes in local/imported/transitive-unused sources and invalid UTF-8. It checks
fresh-output requirements, direct/directory/hard-link/symlink aliases, preservation
of source and artifact bytes, partial writes and strict argument rejection.
It also checks staged identity emission with same-named module functions,
qualified source locations, ambiguous bare-name rejection and wrong-module
rejection using the freshly built stage-2 compiler.
Both suites run under `make unit` and `make check-compiler`, preserving all earlier
span/emitter/control-flow tests. Native-PC and coherent binary-forgery checks use
the separate observer suite above. Hostile concurrent output-directory mutation,
source-free verification and authenticated original producers are outside the
[explicit contract](../docs/guides/SOURCE_MAPS.md).

## Static string and collection guards

The `domain_constraints` functional case runs through source and saved bytecode.
It covers branch proofs, different guarded types, supplementary and decomposed
text, map replacement, duplicate set members and base methods on guarded values.
The `cli_explanations` fixture checks per-requirement evidence, declaration
locations, contradictory and unsupported guards, missing proofs, definite
failures and mutation. Compiler contract tests enumerate all 25 Unicode 17.0.0
whitespace scalars and their neighbouring boundaries, and check every C0/C1
control boundary.
Runtime validation extends the same source and saved-bytecode fixture with ordered multi-rule errors, success, single evaluation, collection counts and numeric alternatives. Compiler contracts also assert the structured fields and scalar offsets.

Record relationships extend those fixtures across imports, generic calls, storage,
replacement and reassignment. The compiler contracts check both field locations,
relation and safe facts. The CLI checks source-linked proof and runtime
explanations, plus reverse lookup of the saved comparison instruction.

Guard context regressions cover conditional branches, nested guarded elements,
ordinary indexing on a guarded array and single-source control classification.

The [installed domain-type acceptance](../docs/history/alpha15/VALIDATED_DOMAIN_TYPES_ACCEPTANCE.md)
also checks the public dispatch example and reports comparable proof and
runtime costs.

## Explicit guard bindings

Parser and resolver tests cover the required name, arrow and lexical scope.
Numeric checker and CLI cases exercise conversions between guards with different
binding names. The semicolonless functional case executes a multiline numeric
guard with parentheses and alternatives through source and saved bytecode. The
checker also rejects a literal outside both alternatives.

## Compiler understanding delivery acceptance

`tests/diagnostic_colours_check.sh` checks the terminal-colour presentation boundary:
19 policy/format assertions, real installed commands and PTYs, exact plain/styled
text equivalence, independent stream redirection, unchanged user output and saved
artifacts, six diagnostic-display and 123 explanation cases, and the real VS Code
compiler contract. These are focused Linux/macOS checks; they do not replace
compiler semantic or release validation. The full scope and retained runtime-test
limit are in the [delivery record](../docs/roadmap/records/terminal-diagnostic-colours.md).

The [acceptance record](../docs/history/alpha15/COMPILER_UNDERSTANDING_ACCEPTANCE.md) maps the
maintained checker and emission inventories to their regression evidence.
Module-binding tests cover retention on/off, first and repeated generic
constraints, callback components, host requirements and assignment mutability.
Public explanation and source-map CLI tests cover the corresponding outcomes
and invalid artifact/source pairs. `tools/explain/test.exp` exercises real
terminal navigation and restoration against checkout and installed commands.
`tests/explain_review_reuse.sh` is the focused unchanged-review route. It covers
bounded codec decoding, Unicode/source coordinates, truncated and malformed data,
complete fresh/replayed/disabled output equivalence, dependency and stdlib edits,
restored timestamps, selectors, tool bytes/paths, linked files, relocation,
concurrent atomic writers and a toolchain change during preparation. Installed
PTY checks exercise paths containing spaces, a selected-release symlink, real
navigation and private cache-directory permissions. Linux and macOS run this
route through the explicit `profile.yml` selector; it does not run full verification.
`runner/compiler_origin_audit.panack` audits every instruction in real package
and compiler projects; this is explicit delivery acceptance, not an additional
heavy recurring unit suite. New GI#435 decisions require later integration.

## U3 first subtraction explanation query

The checker explanation unit suite covers constant and lower-bound decisions,
true/false branch source origins, nested refinements, mutation invalidation and
fresh guards, while/for facts, unsupported operands and generic definitions.
Each source case checks diagnostic parity with ordinary checking and zero
ordinary evidence retention. Existing adversarial mutation fixtures also check
retention parity. The public `cli_explanations` functional case verifies imported
Unicode/generic source ranges, local proof versus whole-program rejection,
missing/unsupported evidence, no program execution, malformed input/options and
ordinary source/bytecode execution. These tests cover the bounded subtraction
query, not the remaining type/effect, change-impact or runtime explanations.
Panackelty source execution coverage percentages remain unmeasured.

The guarded-conversion explanation slice retains decisions only for the explicit
`explain` query. Compiler module-body unit cases cover a branch fact proving a
conversion, known passing and failing literals, and empty evidence during
ordinary checking. The public `cli_explanations` case checks guarded-to-guarded
conversion, target guard and source facts, honest unproved output, and omission
of guarded-to-base widening. Checker unit cases verify that a compatible
guarded source can convert when its invariant proves the target, and that a
stricter target is rejected without further facts. The same CLI case checks
inferred local names, source expressions, initializer/result types, omission of
annotated locals, generic calls and explicit unavailability for incomplete
inference. Its expression-type query selects the smallest checked expression at
a requested line/column, distinguishes a generic call from its nested literal,
preserves imported generic source attribution, and reports unavailable for
unrelated locations, invalid bodies and zero coordinates. Function return cases
verify accepted and rejected checker decisions, actual/declared types and the
returned expression's source span; module-body tests check that ordinary
checking retains no return explanation metadata and that unresolved results keep
an unavailable decision. Direct function-call argument cases exercise
accepted/rejected/unavailable parameter compatibility and source spans; ordinary
checking retains no argument explanation metadata. Record and enum constructor
argument cases exercise accepted/rejected/unavailable payload compatibility;
ordinary checking retains no constructor argument metadata. The CLI slice also covers
accepted and rejected exact argument counts for direct function and constructor
calls, including missing and extra arguments. Module-body tests verify accepted,
missing, extra and ordinary-no-evidence function-call cases. Core-call cases
cover accepted and rejected fixed arity; indirect callable cases cover accepted,
rejected and unavailable arity and accepted, rejected and unavailable argument
compatibility. Callable targets cover accepted callable types, rejected
non-callable types and unavailable unresolved/generic-parameter types. Ordinary
checking retains no indirect call argument or target evidence.
Native transport argument cases cover accepted, rejected and unavailable HTTP
exchange requirements; TCP server cases verify accepted callback and server
limits types plus rejected and unavailable limits values. Ordinary transport
checking retains no type-requirement evidence.
`len` argument cases cover accepted `Str`, `Bytes` and array inputs, rejected
unsupported inputs, and unavailable input types; ordinary checking retains no
new `len` requirement evidence.
`print` and `eprint` argument cases cover accepted non-`Void` values and rejected
`Void` results; unresolved `print` input remains explicitly unavailable, and
ordinary checking retains no new value-requirement evidence.
Explicit type-argument cases cover exact generic-function counts, missing and
extra counts, and zero-count rejections for non-generic core calls, generic
record constructors, and generic enum variant constructors; ordinary checking
retains no new type-argument evidence. Type-resolution failures and other
type-argument-bearing call families remain to map.
text, byte, rational-conversion, numeric-parser, quotient and collection
mutation/lookup argument contracts, including accepted, rejected and
unavailable values. Path argument cases cover `Path`, `Str` and `Bytes` types,
independent sibling outcomes, imported generic source attribution, and empty
evidence during ordinary checking. Other builtin contracts and indirect callable
invocations remain outside these slices. Environment argument cases check the
string key contract for `environment_get` and `environment_has`, including
accepted, rejected and unavailable evidence plus unchanged diagnostics.
Time argument cases cover `Duration` and `Instant` inputs, including accepted,
rejected and unavailable evidence, unchanged diagnostics, and no evidence during
ordinary checking.
The collection callback slice covers accepted `map` and `reduce` contracts,
including pure callable status, arity, expected input types, map's non-Void
result rule, and reduce's accumulator result type. Unit tests verify retained
evidence and its absence in ordinary checking. Public CLI cases cover accepted,
rejected and unavailable map/reduce callback contracts while asserting original
diagnostics and exit status.
Collection receiver checks report the actual type and required shape for Array,
Map, Set and Map-or-Set operations. Unit and CLI cases verify accepted,
rejected and unavailable receivers, including independent evidence for both
`concat` operands and no evidence during ordinary checking.
Filesystem I/O cases cover `fs_read` and `fs_write` input types, accepted and
rejected sibling outcomes, unavailable values, unchanged diagnostics, and no
evidence during ordinary checking.
Rooted filesystem read cases cover the root and relative `Path` and `Nat` limit
arguments to `fs_read_beneath`, including accepted, rejected, unavailable and
independent sibling evidence with diagnostic parity.
Filesystem query cases cover `fs_metadata` and `fs_list` Path inputs, including
accepted, rejected and unavailable evidence, diagnostic parity, and empty
ordinary-check evidence.
Filesystem path-operation cases cover overlap, create/remove and temporary
path builtins, including accepted and unavailable/rejected sibling outcomes,
diagnostic parity and empty ordinary-check evidence.
Annotated local cases exercise accepted/rejected/unavailable initializer
compatibility and source spans; inferred locals remain reported separately,
with assignment checks covered separately below.
Assignment-value cases exercise accepted/rejected/unavailable compatibility
against an existing mutable local; module-body tests verify ordinary checking
retains no assignment evidence. The reported decision concerns type
compatibility, separately from mutability diagnostics.

## U3 checked type-join explanations

The compiler module-body suite verifies retained accepted and rejected array
element joins, accepted, rejected and unavailable `concat` element joins, a
conditional result join, an unresolved mixed `Nat`/`Rat` join, and empty join
evidence during ordinary checking. The public CLI regression checks accepted
array, concatenation, conditional and match joins, a rejected array join with
the original diagnostic intact, and unavailable conditional and concatenation
joins with their input types and source locations. No coercion or checker
acceptance rule changes. Source and bytecode execution both run the
`cli_explanations` fixture.

## U3 match checker-decision explanations

The public `cli_explanations` fixture checks enum subject type and variant
membership alongside arm uniqueness, payload binding counts, and exhaustive
coverage. It verifies accepted, rejected and unavailable outcomes, includes
missing variant names and expected-versus-found payload counts, and preserves
the ordinary diagnostics. A module-body unit test confirms ordinary match
checking retains none of this evidence.
Generic enum payload cases verify the substituted type assigned to a pattern
binding and an unavailable result when the matched subject type is unresolved;
ordinary checking retains no payload-type evidence.
The `make check-compiler` compiler and CLI paths are the owning validation.

## U3 string interpolation type explanations

The `cli_explanations` fixture verifies accepted scalar interpolation,
rejected non-scalar interpolation, unresolved local types, and the deferred
guarded-local case. Module-body unit assertions check one evidence entry per
interpolation occurrence, the existing full-literal source span, the scalar
type alternatives, and empty evidence in ordinary checking. Existing
diagnostics and interpolation acceptance rules remain unchanged.
The `make check-compiler` compiler and CLI paths are the owning validation.

## U3 non-value storage explanations

The compiler module suite and `cli_explanations` fixture verify the existing
rejection of `Void` as a local value and as an array element. The
explanation reports the known `Void` type, the non-`Void` requirement, and the
source span at the rejected expression; the ordinary diagnostic remains
unchanged. The `make check-compiler` compiler and CLI paths are the owning
validation.

## U3 deferred and unresolved effect explanations

The compiler module suite verifies that an indirect call whose callable effect
is unresolved retains an `unavailable` effect boundary, while ordinary
checking retains no evidence. The public `cli_explanations` fixture verifies
that a deferred function still reports the effect boundaries retained by the
effect pass and labels the function's deferred type-check status. The
`make check-compiler` compiler and CLI paths are the owning validation.

## Indexed compiler declaration lookup

The existing compiler-contract unit suite adds 19 fixed assertions for declaration
order, per-kind namespace separation, duplicate last-match signatures/effects,
variant owner/type/payload retention, variants retained from earlier duplicate
enums, missing/empty/case-sensitive names, interleaved imports, rebuilt module
indexes and unchanged input modules. Resolver duplicate rejection remains tested.
The compiler integration suite runs the imported `indexed_lookup` project through
the public CLI, covering guarded types, generic records/variants, forward calls
and independently expected output. Existing diagnostics, mutation, source-map,
explanation, generic/effect, full functional and bootstrap tests remain required.
No tests are removed or relaxed to obtain the performance improvement.

## U3 effect explanation acceptance

The existing explanation unit probe adds fixed effect expectations for declarations,
callable parameters/bindings/fields, widening, async/await, nested calls, branches,
loops, generic definitions, match payloads, source ranges and unlocated ASTs.
Retention-on/off diagnostics and empty ordinary evidence are compared. Public CLI
coverage adds imported generic rejection, allowed ordinary/async calls, callable
classification, discarded await and explicit unavailability after frontend errors.
No tests are removed; existing subtraction cases remain. The contract is
[documented here](../docs/guides/COMPILER_EXPLANATIONS.md).

Validation: 196 explanation unit assertions, 36 explanation CLI assertions and
343 functional cases pass through canonical `make check` (150s). Existing
compiler-contract fixtures also preserve exact baseline output/status/artifacts
across 227 cases. Performance and fixed-point evidence are in
[the validation profile](VALIDATION_PROFILE.md#u3-local-effect-explanations--2026-10-03).

## U3 per-function effect recovery acceptance

Explanation unit and public-CLI tests cover valid and rejected siblings after body
errors; invalid callable annotations/receivers, await return types and iterables;
return mismatches; late global signatures, guarded types, records/enums and resolver
failures; imported generic source origins; unchanged ordered stderr; and refreshed
evidence after repair. Invalid callee bodies do not invalidate an otherwise valid
local declaration boundary, nor does that boundary establish callee correctness.
Ordinary mode retains no function availability or recovered effect evidence.
The semantic-impact experiment positively checks a caller boundary after leaf
proof rejection rather than treating missing evidence as non-impact. A type-valid
but impure guard plus an unrelated body error preserves local evidence and
original diagnostics without implying guard or project validity.

Validation: 266 explanation unit assertions, 53 CLI assertions, 25 experiment
assertions and all 343 functional cases pass. Clean canonical `make check` passed
in 154s with compiler/library fixed points; 227 baseline compiler-contract fixtures
preserve exact diagnostics/status and 43 accepted artifacts. See the
[validation profile](VALIDATION_PROFILE.md#u3-per-function-effect-recovery--2026-10-03).

## Runtime provenance feasibility evidence

`make runtime-provenance-experiment` executes the actual native VM and checks
fixed arithmetic/function-return derivations, repeated call/loop/recursive
occurrences, chronological branch context, ring eviction/prefix discard,
frame/local/capacity limits, unsupported host/async/collection/indirect evidence,
redaction and oversized scalar refusal. Public CLI source and bytecode runs
both print 42, and production source mapping confirms the observed multiplication
PC. Native unit validation includes retention ID/edge lookup checks. Linux/macOS
compiler CI also runs the full experiment. This tests a bounded observer, not a
public tracing feature or coverage of general value provenance. See the
[report and limitations](experiments/runtime_provenance/README.md).

Optional installer coverage (`tests/unit/harness/installer.sh`) checks argument
validation, hostile/space-containing HOME paths, foreign destinations, supported
target rejection, repeat installs, version changes/rollback, transport/checksum
failures, unsafe archive paths and links, wrong executable versions, locally
modified/non-executable installs, native compiler startup failures, locking,
signal cleanup and owned removal (including a dangling owned command link).
`tests/release_installer.sh` independently downloads the published alpha.11
archive and asserts the complete README Hello World/check/run/compile/bytecode
output, repeat installation and removal. Check runs it on Ubuntu 22.04 x86_64 and
macOS 14 arm64; network acceptance is separate from offline `make check`.

Build-baseline harness regression coverage runs in canonical policy validation.
It verifies source isolation, exact tracked/untracked/deleted candidate snapshots,
real probe-driver compilation versus execution counts, output validation, failed
command propagation, repeat bounds and output-directory protection. The controlled
real-toolchain observations and their limitations are recorded in
[the validation profile](VALIDATION_PROFILE.md). No language/VM coverage is replaced.

The [website repository](https://github.com/sproates/panackelty-website) owns capabilities-page layout, navigation and
published-release source/bytecode example acceptance.

## SC2 source inventory acceptance

`runner/compiler_source_inventory_unit.panack` supplies literal syntax-inventory
oracles for functions, statements, expressions and source decision outcomes.
`runner/compiler_source_inventory_cli.panack` checks the public producer/validator,
explicit unloaded roots, source and compiler identity, corruption/truncation,
output protection and bytecode equivalence. Both are part of `make check` and
`make check-compiler`. This establishes the denominator contract, not runtime hits
or a measured `.panack` coverage percentage. See
[the inventory contract](../docs/reference/SOURCE_INVENTORY.md).

## SC3 runtime collection acceptance

`runner/compiler_coverage_unit.panack` validates literal raw records, stale
identities, truncation, flags, terminal status and counter relationships.
`runner/compiler_coverage_cli.panack` checks production commands against literal
source counts for branches, loop exits, match arms, line anchors, unused/empty
functions, recursion, generics, lowering and trapping calls, plus semantic
equivalence and exclusive output. Both run in compiler and full validation.
Native `coverage.c` contracts exercise suspension, typed reads, sticky terminal
states, zero budgets, overflow, bounds and equal-destination branch outcomes.
Allocation fault sweeps include collector creation and covered execution.
See [the runtime contract](../docs/reference/SOURCE_COVERAGE.md). Complete child collection
and suite percentages remain SC4–SC5.

### SC4 registered execution aggregation

The registered coverage-session CLI checks are split across four probes:
`runner/compiler_coverage_session_cli.panack`,
`runner/compiler_coverage_session_records_cli.panack`,
`runner/compiler_coverage_session_integrity_cli.panack` and
`runner/compiler_coverage_session_process_cli.panack`. Together they check exact
multi-session branch and function totals, nested bytecode and native
subprocesses, fresh execution of reused bytecode, exclusive admission, missing
and wholly deleted children, truncated/surplus/mixed/stale records, duplicate
sessions, killed claimed collectors, traps, unregistered code and the
cached-transcript guard. They use isolated workspaces so the independent
scenarios run through the bounded probe worker pool.
`runner/compiler_coverage_unit.panack` also checks canonical execution IDs,
aggregate overflow and indexed expression entry/completion rules.

Native `coverage_session.c` contracts check task completion/cancellation,
subprocess claim exclusivity and isolated server-handler counters under slot
reuse. The allocation-failure corpus sweeps registry creation, nested collection
and inherited process tickets. `make source-coverage-session-smoke` is the larger
opt-in real-compiler acceptance fixture: it registers and runs the compiler in a
nested VM and asserts exactly one compiler entry plus an unused command at zero.

See [the session contract](../docs/reference/SOURCE_COVERAGE.md). Complete execution data is
not a claim that every source association is available, or that a test suite has
been measured. SC5 still owns baseline scope and publication.


## Else-if delivery evidence — 2026-10-06

The chain feature adds 31 focused assertions: nine parser, one lexer, three
source-span, eleven type/effect/guard, five staged-namespace and two inventory
contracts. Current suite totals are 202 parser, 13 lexer, 36 spans, 250 compiler
contracts, 470 namespace and 24 inventory assertions. Exact CLI fixtures reject
non-Bool conditions, incompatible arm results, missing bodies and partial-chain
value use, with positioned transcripts and no generated artifact. The negative
runner has 59 fixtures and 207 assertions; full functional execution has 364.
Source and saved-bytecode cases verify repeated exhaustive/partial chains,
ordered/skipped conditions and bodies, mixed discarded tail types, nested chains,
async arms and balanced continuation after no match. Namespace execution stays
gated; its direct body-checker assertions do not claim executable namespaces.

Compiler and stdlib fresh fixed points pass. Canonical `make check` passes in
322 seconds, including a 247-second unit phase; the unchanged 120-second full
and 15-second unit targets remain exceeded. These local timings overlapped source
collection and are not a controlled before/after comparison. Seven unchanged
example compilations in seven alternating-order rounds reproduce identical
bytes across all 49 pairs, with median batch times 0.766 seconds before and
0.776 after (+1.3%) and broad overlapping ranges. This bounded shared-host sample
does not establish universal performance acceptance. Seed size changes from
505,229 to 506,859 bytes (+0.32%); bytecode v9 and the stdlib artifact are unchanged.

The complete local source collection validates all 31 manifest contexts, all
38 eligible files, zero unavailable items and the compiler fixed point. Proposed
compiler floors change as follows; all three covered ratios increase:

| Metric | Previous floor | Proposed measured floor |
| --- | --- | --- |
| Executable start lines | 8,332 / 10,038 (83.00%) | 8,367 / 10,068 (83.10%) |
| Functions | 403 / 435 (92.64%) | 405 / 437 (92.68%) |
| Source outcomes | 5,511 / 6,915 (79.70%) | 5,533 / 6,931 (79.83%) |

Both new parser helpers execute. Parser outcome coverage increases 970/1,108 to
986/1,122; lexer outcomes increase 210/213 to 212/215. Existing checker, namespace
body checker and purity outcome coverage gains two, one and one respectively;
all other function/outcome counts remain unchanged. The manifest, bytecode/stdlib
floors and all 68 protected source items are preserved. The 185 existing
exclusions remain, and the new compile-time `ParsedConditional` record adds one
record-declaration exclusion. Parser declaration IDs and coordinates also shift.
The proposed exclusion digest and exact floors explicitly account for these
changes; no runtime exclusion or corpus reduction is introduced. The normal
policy validator passes against the complete evidence. PRs targeting `next` run
policy tests; hosted full collection follows the existing marked-next-refresh or
main-promotion route. These measurements retain the report's bounded-corpus and
assertion-quality limits.

## Alpha.12 namespace source inventory refresh — 2026-10-11

The namespace migration added three compiler modules and the tracked `numeric`
and `text` standard-library modules after the original 38-file source baseline.
The refreshed manifest now includes all 43 tracked production `.panack` files.
The completed local candidate collection covers all 31 manifest contexts and
has zero unavailable items; the source compiler remains byte-identical to the
checked-in compiler seed. The added compiler modules account for 737 executable
start lines, 32 functions and 479 source outcomes; all are measured, with 491
lines, 29 functions and 279 outcomes covered. The two added standard-library
files are fully covered.

The refreshed policy records the new exact denominators and measured component
floors. Overall percentages change because the eligible source inventory and
namespace-era source bodies have expanded; bytecode floors remain unchanged.
No context or eligible source was removed, and the bounded-corpus and
assertion-quality limitations above still apply.

| Component | Executable start lines | Functions | Source outcomes |
| --- | ---: | ---: | ---: |
| Compiler | 9,959 / 12,365 (80.54%) | 495 / 537 (92.18%) | 6,763 / 8,797 (76.88%) |
| Bytecode | 587 / 601 (97.67%) | 60 / 60 (100%) | 517 / 588 (87.93%) |
| Standard library | 108 / 221 (48.87%) | 57 / 85 (67.06%) | 35 / 86 (40.70%) |
| Total | 10,654 / 13,187 (80.79%) | 612 / 682 (89.74%) | 7,315 / 9,471 (77.24%) |

## Continuous service and asynchronous console

`unit/vm/tcp_server.c` exercises 300 sequential clients beyond the finite-session
ceiling, summary accounting, zero-grace cancellation and cancellation of an
unfinished readiness callback. `unit/vm/console_write.c` asserts explicit console
capabilities, binary output, rejected fake completions, the message limit and
closed-pipe errors. `unit/vm/coverage.c` preserves the finite server's observation-gap
contract for a continuous service with a single collector. `unit/vm/console_write_faults.c` covers allocation/syscall
failures, retained-worker capacity and paused-write cancellation ownership.

`tests/continuous_service.sh` runs complete configured HTTP programs through the
public source and saved-bytecode commands. It checks concurrent responses,
readiness output, request-handler diagnostics, SIGTERM/SIGINT shutdown summaries,
invalid limits, readiness failure and exit status. Process waits have a five-second
failure bound. Existing finite HTTP interoperability remains in `http_package.sh`.
The source inventory lists the new stdlib modules as unmeasured; these behavioural
assertions do not claim source-execution coverage or a throughput benchmark.

## Static directory service

`tests/static_http.sh` runs path and configuration assertions, then complete source,
saved-bytecode and relocated installed commands. The bounded C peer checks binary
bodies, UTF-8/space/percent filenames, query-preserving redirects, HEAD lengths,
MIME types, cache/noindex headers, GET/HEAD method policy, missing files, confinement,
symlinks, FIFO rejection, oversized/framing-limit files and progress beside an idle
client. The harness checks edit visibility, root replacement, empty roots, readiness,
SIGINT/SIGTERM, invalid arguments/roots and occupied ports. Installation moves to a
path containing spaces and executes from outside the checkout.

`packages/http/src/parser_test.panack` covers configurable accepted methods while
preserving the default policy. Existing HTTP interoperability exercises legacy
callers. Static library configuration assertions reject reserved/injected headers,
insufficient response budgets and invalid root types before binding.

The [GI#162 plan](../docs/design/GI162_STATIC_HTTP_PLAN.md) records manual byte-for-byte
checks of all 52 existing assembled website files and local latency observations.
These do not replace acceptance of the website assembly under review. No new
source-coverage baseline collection is part of this package delivery.

## Alpha.13 coverage-container capacity

Native raw-size contracts accept exactly 32 MiB, reject one byte beyond it and
retain 16 MiB identity bounds. Reader regressions accept a combined identity
container above 16 MiB and reject oversized registries/raw records. Self-hosted
raw decoding covers the same boundary. The complete `host_file_bounds` program
writes and reads exactly 32 MiB, rejects a lower read budget and above-bound
read/write requests, and verifies rejected writes preserve existing contents.
Native host contracts cover accepted/rejected read limits and reject an oversized
write before touching its data. Rooted/async file and process limits are unchanged.
The previously failing module-bindings coverage reproduction executes all 846
assertions and validates its 20,810,250-byte wrapped record with unchanged identities.

### P06 owned intrinsics

The module-binding suite checks every registered intrinsic's signature, owner,
operation ID and retained checked target, including generic collection receivers.
The P03 Server/Map fixtures now use owned Map calls inside and outside Server.
`owned_intrinsics` covers complete source/bytecode execution and receiver-once
behaviour; seven `owned_intrinsic_*` failure fixtures cover typed arguments and
no global fallback. `cli_rational_failures` adds owned conversion/division traps
without removing earlier cases. Callable methods and Path error identity are
later packet acceptance. See the [P06 report](../docs/design/type-owned-dispatch/p06-owned-intrinsics.md).

P06 source-coverage accounting: `owned_intrinsics.panack` is explicitly unmeasured
in the bounded source-execution baseline. Its behavioral coverage above does not
claim a source-execution percentage. The existing 45 measured files and execution
roots are preserved.


Nightly conformance isolation: `tests/ci_conformance.sh` checks that the nested
`runner_smoke` corpus follows completion of ordinary observations, preserves the
source/bytecode partition union at one and two workers, and propagates nested
source, compile and bytecode failures. The compiler-source deadline stays 90 seconds.

### P07 callable and effect contracts

Binding tests cover owned call arity, parameter/result checking, pure array
callbacks, callable-family effects, async methods and invalid HTTP handler effects.
`owned_callbacks` checks zero/multiple arguments, callable fields, receiver/argument
evaluation order and array map/reduce through source and saved bytecode.
`owned_async_handlers` executes ordinary/contextual HTTP-shaped handler signatures,
including suspension and resumed result checks, without networking. Actual HTTP
server integration remains GI#518. Source coverage baseline scope is unchanged.

### P08 source core methods and error identity

The binding suite checks canonical error types through core and wrapper re-exports,
and verifies that core compatibility helpers emit calls to checked owned targets.
`owned_core_methods` covers Unicode suffixes, empty/nonempty first, Option/Result
fallbacks, stable generic sorting, native-byte paths, checked path errors and
Duration arithmetic including fractional/zero-divisor rejection. Two CLI failure
fixtures reject same-spelled foreign error types and ordinary sort callbacks.
Existing core_methods and host_types fixtures retain legacy compatibility coverage.
Legacy failure fixtures and cli_explanations verify that implicit core impls do
not replace user resolution diagnostics or misreport effect-check availability.
The driver-logical and stdlib bytecode goldens include the reviewed forwarding calls.
The legacy checker adapter prepares real core through module binding/emission.
The runner count/transcript and harness totals include the added cases; source-coverage scope is
unchanged. See the [P08 report](../docs/design/type-owned-dispatch/p08-core-methods.md).

## GI#525 P10 standard-library callers

The stdlib bootstrap conformance program and `stdlib_module_api` use owned
receiver calls while retaining explicit constructors and host services.
`stdlib_unit` exercises all 42 existing assertions through owned calls, including
typed Option/Result receivers, sorting, text, paths and duration errors.
`testing_fixtures` exercises imported `TestWorkspace.remove_empty` on both a
nonempty workspace and a successfully emptied workspace, preserving exact output.
Existing compiler/legacy callers continue to exercise the temporary forwarders.

## GI#525 P11 remaining callers

Compiler implementations, harnesses, maintained functional programs and generated
package/coverage/host fixtures use owned receiver calls. Existing output assertions
remain intact. Instruction/source-map coverage checks the migrated nested calls
and imported generic origins. The compiler seed is refreshed at a verified fixed
point; native oracle goldens remain unchanged. Legacy frontend and exact-diagnostic
inputs remain explicitly listed in the
[P11 test boundary](../docs/design/type-owned-dispatch/p11-legacy-test-boundary.md)
for P12 replacement, preserving coverage while compatibility is still supported.

## GI#525 P12 legacy removal

`tests/owned_dispatch_removal.sh` checks removed global primitives and all P10
compatibility exports, rejection of receiver-to-global fallback, namespace
lookup failures, toolchain grant spoofing and legitimate user functions with former
primitive names. Owned Map/Str programs run as source and saved bytecode.
The parser preserves raw namespace dots; internal checker/emitter fixtures use
explicit operations through `compiler_backend_fixtures`, without source sugar.
The binding suite additionally checks mutation-sensitive Nat proofs in argument
order, conditions and loops, including fresh proofs after mutation. Public CLI
explanations cover Bool/pure guards, duplicate fields, retained child diagnostics
and arithmetic/effect evidence from checked bodies. Earlier packet sections
record their historical acceptance boundaries; P12 supersedes compatibility
coverage with the owned boundary and explicit old-syntax rejection.


## GI#525 P14 dot-only dispatch

`tests/owned_dot_dispatch.sh` runs the maintained dot fixtures for dispatch,
imports, generics, intrinsics, callbacks, async methods, core methods and
Server/Map coexistence as source and saved bytecode. Existing exact outputs
remain unchanged, including receiver multiplicity and evaluation order. The
P13 temporary conversion machinery is removed. Dedicated programs preserve
namespace shadowing, re-exported namespace aliases, callable-field distinctions,
privacy, guard scope, collision and no-fallback checks. Old arrow syntax is
rejected for direct calls and either position in a mixed chain.

Maintained compiler, library, package, example, test and generated-source callers
use dots. Diagnostic goldens keep the same errors with dot spellings and source
columns adjusted for the one-character-shorter separator. Historical plan and
acceptance reports retain explicitly historical syntax.

## Routed HTTP foundation checks

GI#518's internal request/routing policy is exercised by
`packages/http/src/parser_test.panack`, run from source and saved bytecode by
`tests/http_package.sh`: raw targets, repeated case-insensitive headers, malformed
route references, canonical Allow ordering and fallback precedence. Native
resumable tests distinguish checked arithmetic/index faults from invalid operand
faults, check retained-value cleanup, and verify category reset between executions.
These are foundation checks, not acceptance of the routed server, request recovery,
readiness, bounded admission or shutdown; those remain under the GI#518 register.

GI#518 internal routed-server coverage: `tests/unit/vm/http_state.c` checks shell
ownership, aliasing, duplicate registration, expired writers, typed invocation and
independent bytecode local-effect validation. `tests/http_package.sh` exercises the
internal package source/bytecode fixtures and raw C peer modes for framing, Expect,
handler errors/traps, first-send preservation, four-request/sixteen-connection caps,
real ten-second deadlines, and lifecycle/port reuse. Public-package fixtures now
cover corrected contract examples, checked arithmetic recovery and active-request
shutdown. Static and archive smoke tests exercise both examples from relocated
installations; the static installed-example test also checks the ordinary POST
echo body and the contextual query value in `X-Query`.
Canonical validation passed in 509 seconds; the
final GI#518 acceptance adds distinct-context dispatch, all supported/unsupported
method cases, callback arity/effect rejection, response byte boundaries and live
oversize rejection, active close/destroy/escalation and process-exit response
preservation. Native allocation sweeps cover the new state/writer ownership.
Final canonical and exact-head CI provenance is recorded in the
[acceptance register](../docs/design/routed-http-server/acceptance-register.md).

HTTP playbook coverage: the existing installed-example runs check POST/PUT/DELETE
byte echo, query/header access, fallback 404 and known-path 405. The contextual
query-header assertion is restricted to the installed example; the original
contract fixture uses its unchanged common checks. `tests/http_package.sh` also
runs the public lifecycle program from source and bytecode and compares shutdown
output. The playbook embeds the matching example source and manifests.

## GI#200 P02 local dependency evidence

`tests/package_dependencies.sh` runs complete programs through the public CLI
with live directories, local archives and an archive-owned transitive archive.
It asserts lock no-op bytes, stale manifests, selective update refusal outside
the selected subgraph, source and saved-bytecode output, corrupt-cache repair,
changed archive rejection, symlinked cache/state refusal, staging cleanup,
relocation and offline restore without lock changes. The existing package graph
boundary and relocation fixtures now create explicit locks.

The package probes cover canonical lock serialization and digest requirements,
lock depth boundaries, strict resolved descriptors including cycles, independent
SHA-256/tree vectors, Unicode case folding, malformed PAX sizes and duplicate
keys. Archive streaming fixtures reject corrupt/truncated gzip, links, duplicate
paths and full Unicode case collisions. Native adapter tests assert consumed
handles, bounded chunks/output, atomic replacement, parent substitution refusal,
concatenated gzip members and cleanup; they also pass ASan/UBSan.

The new package and generic adapter sources are explicitly unmeasured in the
source-execution coverage manifest. These assertions do not claim a coverage
percentage or change the existing eligible-source denominator or thresholds.

## GI#200 P03a HTTPS archive evidence

`tests/package_https.sh` runs complete projects through the public CLI against
an instrumented local TLS peer. It verifies independent compressed SHA-256,
redirect identity, source and bytecode output, warm/cold/corrupt cache behaviour,
changed-byte rejection, selective updates, relocation, transitive archives,
remote-manifest containment, TLS trust, URL policy and failure cleanup. Request
counts prove ordinary commands and offline operations do not access the peer.
Existing local dependency tests remain part of `make check`.

The HTTP package fixtures exercise streamed fixed-length, chunked and
close-delimited bodies, truncation, ambiguous framing and size limits through
source and bytecode execution. The TLS workflow runs HTTPS package acceptance
on Linux and macOS. These behavioural checks do not establish a source execution
coverage percentage for the new acquisition module.

The P03b generic prerequisite exercises exact and empty child environments against
inherited Git configuration and coverage-ticket variables, alongside unchanged
inherited-process behaviour. Native staging tests verify raw link-target bytes,
dangling and absolute targets, exclusive creation, consumed handles, no-follow
ancestors and traversal rejection. The existing `host_process` and
`host_capabilities` functional cases assert these public wrappers through source
and saved bytecode, including process limits, timeouts and cleanup. Isolated
processes do not automatically propagate child coverage tickets; an active
session is explicitly incomplete. The coverage-session regression proves both
the exact environment and rejection of a complete aggregate.

## GI#200 P03b controlled Git acquisition

`package_git_unit.panack` covers inventory modes, object identities, UTF-8,
paths, duplicate/case collisions, size limits and physical symlink containment.
`package_git.sh` runs complete programs through the public CLI in source and
saved-bytecode form against a private HTTPS Git CGI peer. It independently
checks source/tree hashes, raw file bytes, symlinks and a 17 MiB binary blob;
exercises SHA-1/SHA-256 repositories; rejects unavailable commits, untrusted TLS,
credential-bearing URLs, missing Git, unsafe links, submodules, LFS, redirects,
authentication and interrupted transport; and checks cleanup and preservation
of a previously published snapshot. Hostile inherited helper/template/filter
configuration cannot execute its marker script. Linux and macOS run the fixture
in the HTTP TLS workflow. These are behaviour assertions, not source-execution
coverage percentages. P03c integration coverage is described below.

## GI#200 P03c Git package integration

`tests/package_git.sh` also runs `tests/package_git_integration.sh`. Complete
programs through public project check/compile/run and saved bytecode assert
annotated tags, default HEAD, full refs and commits, SHA-1/SHA-256 repositories,
root packages, linked subdirectories, sibling diamonds and repeated aliases.
The HTTPS peer counts TCP connections to prove warm and offline commands do not
contact it. Tests assert unchanged locks after moved refs, exact-commit cold
restore, corrupt-cache repair, atomic selective-update rejection and snapshot
versus package-private containment. New manifest/ref/lock boundary assertions
live in the existing package unit runners. These are behavioural assertions;
the three new production modules remain explicitly unmeasured in the source
coverage inventory, with eligible sources and thresholds unchanged.
P03d still owns the broader cross-source acceptance matrix; P04 owns installed
all-source workflows. See the [integration record](../docs/design/PACKAGE_GIT_INTEGRATION_ACCEPTANCE.md).

P03d extends `tests/package_git_integration.sh` with mixed Git/HTTPS graphs,
selective update pin and transport isolation, separate interrupted HTTP/Git
restores, unavailable locked commits and changed archive bytes. Failure checks
compare the complete cache tree plus exact lock/state bytes. See the
[remote-source acceptance matrix](../docs/design/PACKAGE_REMOTE_ACCEPTANCE.md).

P04a and its diagnostic follow-up provide 74 diagnostic unit assertions and public-command transcript/recovery
acceptance in `tests/package_diagnostics.sh`. One hundred exact
transcripts are checked against the examples document. Tests execute suggested
commands with apostrophes/spaces in the project path, verify complete program
output and preserve pins after cache repair or rejected content. Existing remote
fixtures assert safe TLS/status/Git explanations and secret rejection on Linux
and macOS. The diagnostic, input-diagnostic and command-diagnostic modules are explicitly unmeasured by the bounded
source-coverage corpus; this makes no source coverage percentage claim.

The P04a wording review tests distinct causes for unknown dependency names,
unselected changes, changed project versions, DNS/TLS/timeouts and archive path
and numeric bounds. Existing archive and Git rejection tests retain their
assertions and now check cause-specific explanations for unsafe links.

The follow-up also checks JSON line/column reporting, syntax versus package-setting failures, state/access failures versus checksum mismatches, and separate HTTP authentication, rate-limit and server-error explanations. Full-path recovery transcripts remain tied to actual public command output.

The PR#587 UTF-8 regression exercises the public manifest-loading path with an
invalid byte and asserts the complete encoding diagnostic and unchanged lockfile.
Unit checks also cover shared lockfile encoding guidance and absent text location.

The Git diagnostic correction adds 74 Git unit assertions and public-command
checks for version detection, missing/default/ambiguous references, malformed
responses, launch failure, signal termination and nonzero exit. Six additional
exact transcripts cover old Git, a missing reference, submodules, LFS pointers,
an absolute symbolic link and the 40-link bound. Controlled Git executables test
otherwise difficult process failures; real HTTPS repositories test repository
contents, cache recovery and pin preservation. Raw stderr is excluded, failures
leave no lockfile or abandoned stage, and ordinary builds still invoke no Git.

The archive diagnostic correction adds 22 archive/stream unit assertions and
15 exact public CLI transcripts for malformed gzip/tar/PAX data, unsupported
entries and metadata, invalid paths, conflicts, numeric bounds and absent root
manifests. Each public rejection checks source context and staging cleanup.
Typed HTTP callback failures are tested for sized, chunked and close-delimited
bodies; HTTP framing failures are mapped separately. The real TLS archive suite
checks that invalid gzip remains an archive error. Existing streamed compressed,
expanded, entry and header bounds remain exercised. Restore tests distinguish
matching archive bytes from a mismatched extracted-tree checksum and preserve
the previous lock, state and usable package.

The general-validation correction adds 23 exact public transcripts for command
arguments, selected updates without a lock, file kinds and access, manifest/lock
byte bounds, JSON depth, invalid lock records, application dependencies, cycles,
conflicting versions/directories and overlapping source roots. The tests check
no initial lock on rejection, preservation of existing files and execution of
the suggested initial-lock command. Permission cases run on non-root POSIX hosts.

The lock/publication correction adds 18 exact public transcripts and brings the
lock parser unit suite to 27 assertions. It covers lock schema, JSON record and
field types, unsupported fields, checksums, source declarations, missing or
duplicate packages, multiple versions, and changed project/dependency manifests.
Every malformed-lock scenario compares the rejected file byte for byte.
Publication tests preserve a conflicting symlink and its target, distinguish a
state-record destination conflict, execute the suggested restore commands and
run the recovered program. Semantic errors without a source offset no longer
claim line 1, column 1. HTTP redirect/response variants remain outstanding.

P04a completion audits all 24 package modules. HTTPS transcript cases distinguish
redirect destinations, downgrade/scheme policy, content/transfer encoding, response
syntax, truncation, size and status. Failed updates preserve the existing lock and
package files. Unknown manifest fields print their actual names; directory conflicts
name and preserve the conflicting path. The finite acceptance record is
[`PACKAGE_DIAGNOSTIC_ACCEPTANCE.md`](../docs/design/PACKAGE_DIAGNOSTIC_ACCEPTANCE.md).

## GI#200 P04b installed package workflow

Release smoke executes package help and local archive lock/update/restore through
a relocated, symlinked installed command. The launched command has no Git, curl,
tar or build tools on PATH. It verifies the restored lock is unchanged, compiled
program output, missing-package-tool failure and bytecode independence. Native
library inspection rejects missing or non-system runtime dependencies. Existing
distribution tests retain the complete installed-file inventory.

The HTTP TLS workflow repeats tests/package_https.sh through a relocated install
on Ubuntu 22.04 and macOS 14 with the same restricted command environment. Real
TLS, checksum failures, redirects, cache recovery and network-free command
connection counts retain their existing assertions. P04c mixed-source final
acceptance remains separate.

## GI#200 P04c final acceptance

The [final matrix](../docs/design/PACKAGE_FINAL_ACCEPTANCE.md) maps the completed
contract to executable evidence. tests/package_git_integration.sh now combines
all four sources and transitive imports, independently regenerates identical
locks, relocates the tree, observes zero TCP/Git activity and unchanged lock/cache
bytes for ordinary routes, then repeats with the peer stopped. Local source
edits remain live; stale/missing locks and missing/corrupt caches fail without
implicit repair. Explicit local offline restore and bytecode without sources
are verified. The HTTP TLS workflow repeats the integration suite through the
installed toolchain on Linux/macOS, retaining Git diamond and containment tests.
No production-source coverage classification or threshold changes.

## Compiler progress watchdog

The complete compiler-source fixture retains byte-exact output assertions while
using per-module/per-stage hang bounds. Native budget and subprocess contracts
cover cumulative healthy work, non-renewing function activity, silent children,
forced cleanup, missing/partial progress, launch failure, five injected compiler
stalls and recovery. The separate observer VM and native supervisor are test-only;
normal VM frame layout and the compiler seed are unchanged. See
[the watchdog guide](compiler_watchdog/README.md) for evidence locations and limits.

## Alpha.15 source-inventory capacity

Inventories allow 64 MiB; compiler and bytecode identities remain 16 MiB.
Native tests cover a 64 MiB inventory through root and inherited sessions,
one-byte-over rejection, and the unchanged bytecode limit. Reader tests validate
64 MiB identities, reject oversized inventories and 128 MiB containers, and retain
small metadata bounds. Self-hosted inventory tests distinguish limit failures
from missing compiler identity; coverage decoding accepts valid containers above
32 MiB. The host-file functional fixture now exercises the 128 MiB synchronous
I/O ceiling, lower caller read budgets, oversized requests and preservation of
existing bytes on rejected writes. Rooted/async filesystem and process bounds
remain unchanged. See [baseline evidence](../docs/history/performance/COVERAGE_PERFORMANCE_BASELINE.md).

### RM#154 local plan-cache verification

The source-coverage cache tests cover authenticated persistent hits, private run
copies, source changes despite preserved timestamps, added/renamed/removed
resolution candidates, compiler/VM/launcher/manifest invalidation, and presentation
changes that retain reuse. Corruption cases include altered receipts and payload
hashes, missing/unexpected members, symlinks, hard links, truncation and size bounds.
Interrupted generation, concurrent publication, publication failure and changed
source/trust state fail safely or regenerate, without caching execution results.
The native source-parity target also runs a real dependency fixture: a cache hit
executes afresh, a dependency edit changes executable output, and all sessions
have distinct identities. Full workload performance acceptance remains separate.

Hosted preparation tests reject failed/unrelated/fork producers, mismatched
commits, missing digests, expired/oversized artifacts and malformed identities.
Import tests discard altered members, unexpected files, links and stale inputs;
a fresh local key authenticates the imported copies without restoring the old
key. The native parity target additionally imports a real prepared program,
executes it afresh, then changes its dependency and checks the new output.
Workflow contracts preserve digest enforcement, fresh collection and separate
preparation/report artifact paths.

## RM#155 API recipe assertions

The functional example corpus checks exact source and saved-bytecode transcripts
for Unicode scalar/UTF-8 byte lengths and text iteration (`strings`), persistent
collections and missing-key handling (`collections_and_bytes`), a deliberate test
failure and returned count (`testing_report`), and bounded filesystem reads,
process launch failure, child exit/signal/output and cleanup (`host_failures`).
The host recipe uses a unique temporary directory and fixed POSIX shell input.
It makes no timeout-performance, concurrency or browser support claim.

Eight additional worked tasks check truncation at a Unicode scalar boundary,
malformed UTF-8, vote counting, ordered deduplication, table-driven assertions,
failure-only reports, temporary-file round trips and bounded child output. Each
has an independently specified transcript in the functional example corpus.

The archive duplicate-path fixture stores two distinct files under the same
member name. This exercises duplicate regular entries on GNU tar and macOS tar
without relying on implementation-specific options.
The separate symbolic-link rejection remains intact.

The [final compiler-understanding acceptance](../docs/history/alpha15/COMPILER_UNDERSTANDING_ACCEPTANCE.md#final-alpha15-integration) records domain-proof retention, cross-module terminal navigation, source-map round trips and realistic instruction-origin audits.

### Incremental declaration invalidation

The compilation-cache harness now has 24 groups. Its typed-module cases compare
fresh and cached bytecode after actual body edits, require independent sibling
reuse, and invalidate on guard/record/enum changes, deletion, moved coordinates
and import aliases. Failed-body diagnostics match fresh checking; recovery
reuses only unaffected modules. The coverage manifest includes the four compiler
cache/reuse modules; the policy digest reviews declaration exclusions without
claiming new execution coverage.

### Checked-body source-position decoding

The body-cache suite has 119 assertions. Position round trips cover zero, the
largest ordinary word, the large-Nat sentinel and a coordinate beyond 64 bits,
including Unicode file names. Truncated words and invalid file dictionary
indexes are rejected at both ends of a span. Extra cases cover a large coordinate
only in the end position, truncation across both fixed-width positions, the final
valid body-node tag and out-of-range tags. Existing nested-body, malformed-cache and fresh/cached
bytecode comparisons remain in place. These tests do not expand the measured
coverage corpus or exclude executable code.

### Public signature reachability

The module-binding suite adds eight assertions across both selective-export
orders. They accept a local public type and the original selectively exported
nominal identity, while retaining the later private-type diagnostic exactly.
Existing unused private re-export, cycle, missing-edge and source-position tests
continue to verify graph validation independently of the reachability search.

### Binding-validation reuse

Eight module-binding assertions compare prepared and fresh ordered diagnostics,
reject same-size import changes and added duplicate declarations, clear errors
after recovery, and preserve moved diagnostic positions. Direct resolver calls
reject both stale prepared inputs and raw invalid bindings. The existing collision,
privacy and graph checks remain in place; no executable functions are excluded.

### Shared type cache representation

Sixteen additional body-cache assertions independently construct the version-2
wire format. They cover valid shared values, previous/unknown formats, self/forward/
out-of-range references, truncated and excessive tables, expanded depth including
the enclosing body, and both per-type and cumulative expansion budgets. Existing
fixture round trips compare restored diagnostics and bytecode with fresh checking.
The CLI cache harness also checks fresh fallback from an intact previous-version
module header. The manual hosted-trial fixture uses the current module marker.

The compact effect-facts foundation adds 30 differential assertions to the
module-binding suite (1,517 total), comparing complete ordered diagnostics and
function-status maps with checked-body traversal. Cases include direct/imported/
indirect calls, await rules, unknown effects, invalid/deferred bodies and seven
whole-program fixtures. Retained consumer facts must revoke local-resource
permission after a body-only dependency change, including blocking, no-local-call
and cyclic replacements. The production rich checker remains the oracle.

The encoded-function cache adds 315 assertions (1,832 module-suite assertions
total): seven complete fixtures compare cold/warm cache output with fresh bytecode,
round-trip per-module records, reject truncation/framing changes, check canonical
function records and metadata, and preserve rich explanation checking. Fully
reused modules must restore no checked bodies. The CLI cache harness now has
30 groups, covering newly reachable/transitive core helpers, source edits, exact
error diagnostics, graph reordering, corrupt-file fallback and package projects
on the encoded route. Probe tests also retain and filter both cache trace forms.

The standalone input-ledger slice adds six cache CLI groups (36 total): unchanged
check/compile and fresh execution, content changes despite preserved timestamps,
new imports and missing files, unrelated files and symlink replacement, corrupt
ledger/artifact fallback, and package-loader preservation. Existing toolchain,
root, confinement and storage controls also run with the new default. Hosted-cache
fixtures include the ledger; probe fixtures recognise its bounded trace. Coverage
policy adds one import exclusion and shifts existing declaration positions,
without excluding executable functions.

Declaration-summary reuse adds 122 assertions (1,954 in the module suite) and seven
CLI groups (43 total). Seven whole-program fixtures compare summary round trips,
loader diagnostics, source closure, explicit missing-body rejection, exact complete
restoration, partial compiled-code reuse, fresh bytecode and rich-tooling restoration.
CLI cases cover edits, transitive consumers, absent compiled records, corrupt
summaries, exact negative diagnostics, global declarations and the implicit validation
import from an unchanged source. The hosted-cache fixture accepts summary files;
probe tests filter the new trace. The source manifest now includes
`module_summaries.panack` (52 eligible files). Production-parser inventory reviewed
530 import/type/record/enum exclusions against the prior 509; no executable functions
are excluded and this is not a new coverage collection.

### Async stdlib batch (alpha.16 development)

`tests/async_stdlib.sh` checks the new import paths, source and bytecode
execution, missing/empty environment values, monotonic readings, compatibility
imports, await/purity rejection and actionable ordinary-call diagnostics.
`tests/http_uptime.sh` runs the real uptime example in both execution modes
and compares successive responses. The existing async filesystem integration
uses the new path. Native async tests independently check forged call edges;
fault injection checks the typed clock failure. Installation inventory and
relocation tests include the nested modules. These tests do not establish
source-execution coverage percentages for the new async adapters.

### Process-group launch race regression

The [failure-stage checks](experiments/process_launch/check.sh) inject errors at
group setup, directory setup, each stream redirection and execution. They verify
the diagnostic stage and errno while preserving `launch_failed`, captured stderr
and failure status. Missing executables and unusable, symlinked or FIFO trace
destinations are covered. Successful launches do not create a trace. The
[nightly investigation](../docs/roadmap/records/nightly-launch-resilience.md)
retains the historical evidence and its limits. The manual stress probe is
supplementary, not proof that an intermittent kernel fault is absent.

The native fault suite deterministically exercises a parent process-group assignment
that reports EPERM after establishing the requested group. Launch continues only
when that postcondition is true; EPERM with the wrong group and EIO with the correct
group still return launch_failed with their original native error. Tests check
payload delivery, resource cleanup and error preservation. The parent is now the
only group writer. The child waits for an explicit acknowledgement, verifies its
membership and then executes. Group setup failure, cancellation and expiration
before acknowledgement cannot execute the command.

Reference: [independent Darwin setpgid reproducer](https://www.mail-archive.com/bug-bash@gnu.org/msg36424.html).
The 27 December trace establishes child-side setpgid EPERM, but does not retain
the later group/session fields. A forced child denial before parent completion
fails with the old dual assignment and passes with the ordered setup. This
demonstrates the ordering weakness without claiming the original kernel cause.
The launch gate also passes with an extra inherited writer descriptor, so it
cannot deadlock waiting for EOF. Negative controls verify absent groups, genuine
errors, cancellation and deadline expiry with zero execution attempts. Four
process-service workers now start before any is awaited. Existing timeout,
output-limit and cancellation tests prove descendant cleanup, and fault sweeps
cover all five pipe acquisitions. The extra acknowledgement has a bounded local
timing comparison in the investigation record; no command retry is introduced.

### Async temporary-resource ownership

Native module checks cover immediate cancellation, cancellation after creation,
and accepted results for both temporary files and directories. Retained results
remain usable after the worker releases its operation. A non-empty temporary
directory proves cleanup failure preserves contents and reports its exact path
and native error. Allocation-failure sweeps assert no retained memory, descriptors
or orphaned temporary entries. General filesystem source and saved-bytecode
functional cases still pass with the candidate compiler. Final batch acceptance
remains pending; these focused checks do not replace `make check`.

Performance: temporary creation retains one of the existing 32 worker slots until
result handoff or abandonment. Cleanup runs on that worker; cancellation adds no
blocking filesystem call to the event loop. No bytecode or compiler change.
Website impact: included in the existing pending async stdlib reference update;
no published article changes.

Async filesystem candidate tests also cover atomic replacement followed by chunk
reads, a nonzero offset, EOF and rejection above the 64 KiB chunk limit, through
source and saved bytecode. These operations reuse the existing no-follow native
implementation in bounded workers; no new bytecode format or execution engine.
Final expanded stdlib batch validation remains pending.

Canonical confined filesystem tests exercise ordinary and async source and saved
bytecode, root/read identity equality, contained symlink reads, escaping-link
rejection and link-target reads. Native dispatch reuses existing safety logic;
async link reads use bounded workers with a 4096-byte reservation. Coverage
inventory/hash reconciliation and final batch acceptance remain pending.

### Staging lifetime baseline (19 November)

The native I/O suite now verifies create-only publication conflict, stage reuse
after rejection, later successful publication, rejection of path/write/publish
after consumption, and VM shutdown removing unpublished content while preserving
published contents. This establishes the existing synchronous baseline, not async
cancellation safety. The API contract records the outstanding native ownership,
cleanup-error and pre-commit allocation work. Production behaviour is unchanged;
there is no runtime performance or current website change in this checkpoint.

Staging cleanup now has focused native regressions for retry after a substituted
directory blocks discard, and successful publication despite permission-denied
old-generation cleanup. The latter checks the path/error diagnostic, consumed
handle, shutdown retry and preservation of published content; it runs for non-root
users. Publication preallocates its success result before rename. These focused
checks do not establish complete allocation-fault or async staging acceptance.
Performance: no extra successful-path filesystem operation; failed cleanup retains
its bounded stage slot until retry/shutdown. Final batch make check is pending.

Native opaque stage values now have tests rejecting Nat forgery, handles from
another invocation, stale handles after VM-table recreation, and aliases after
discard. Retained values outlive table destruction safely through an identity
token; this token does not keep the native stage alive or grant worker ownership.
Native-only foundation: no public typed source API or bytecode-format change.
Performance: one small shared identity allocation per invocation using staging,
and one normal Value allocation per opaque result. Full batch checks remain pending.

Candidate source and saved-bytecode staging checks now exercise the ordinary
opaque API, named publication modes, rejected create-only publication followed by
replacement, alias consumption and discard. Negative source cases reject Nat
handles, direct DirectoryStage construction and staging effects in pure functions.
No bytecode format change; coverage inventory and final batch acceptance pending.

A deterministic native-thread staging test acquires a lease, rejects a second
lease and ordinary discard as busy, destroys the VM table and releases all source
values, then starts a worker that creates a child directory. Lease release removes
the unpublished stage. This proves native lifetime independence without relying on
timing. It does not yet exercise public await dispatch or cancellation. Atomic
reference counts and per-stage admission add bounded bookkeeping; native slots
remain bounded at 64 per invocation. Full batch validation remains pending.

Async staging source/bytecode tests now cover create/path/directory/write/symlink/
publish/discard, named modes and alias consumption. Native creation tests cover
immediate cancellation, cancellation after completion and accepted ownership
without a transient busy result. Allocation sweeps check abandoned creation
without retained memory or leftover stage directories. A cancelled publication
finishes and preserves its committed destination after VM teardown. These checks
do not establish event-loop-safe shutdown with no lease pending; that and final
batch/coverage-inventory acceptance remain outstanding. Worker admission remains
32 operations with existing byte reservations and 64 stage slots per invocation.

Embedded staging teardown now has a deterministic paused-fstat fault test: VM
execution destruction returns while cleanup remains blocked, then draining after
unpausing releases all tracked allocations and descriptors. Native admission tests
fill 32 invocation tables, reject the next, drain one, and verify capacity recovery.
Cleanup uses one worker and an allocation-free intrusive queue bounded by table
admission. The CLI drains queued cleanup after stopping its runtime; active host
operations can still outlive cancellation, and process termination gives no
cleanup guarantee for such operations. Final expanded-batch validation pending.

### Expanded filesystem batch acceptance, 19 November 2026

Final `make check` passed in 606 seconds: unit 389s, bootstrap 83s in parallel,
functional 142s, plus the remaining build/release checks. Historical budget warnings
remain informational; these timings are not a controlled performance comparison.
The general, confined and ordinary/async opaque staging fixtures all passed source
and saved-bytecode execution. A separate relocated installation repeated ordinary
and async staging from an unrelated working directory without checkout overrides.

Installation inventory reconciliation and all 13 coverage manifest/policy tests
pass. Four canonical confined/staging modules are explicitly unmeasured; eligible
sources and the bounded execution corpus are unchanged. Policy hashes were
regenerated with the production parser and declaration inventory. No measured
coverage increase is claimed.

Artifact preflight passes after a reviewed stdlib golden update: all 35 original
function instruction bodies match after module renumbering; 12 wrapper/import
functions are added and old/new output matches. Refreshed compiler stages 2–4
agree, as do stdlib conformance bytes. Integration and hosted validation are
pending; development CI remains off.

### Timer development checks, 20 November 2026

Candidate source and saved-bytecode checks cover async sleep at zero/positive
durations, negative/oversized errors, ordinary and legacy compatibility, argument
types, missing await, pure effects and rejected direct primitive access. Native
contracts cover independent execution while another timer waits, cancellation,
rejected fake completion, task-session resumption and immediate expiry. Fault
contracts cover clock failure at registration and polling and completion allocation
failure. The native module and fault suites pass. Final `make check`, refreshed
seed and inventory reconciliation remain for the settled console/process batch;
the 19 November full-run result applies to the preceding filesystem revision.

### Console development checks, 20 November 2026

`tests/console.sh` covers all four checked console operations through ordinary and
async imports in source and saved-bytecode modes, exact UTF-8 and empty/line output,
legacy output ordering and rejected effect/type/direct-primitive uses. Native tests
cover embedded NUL, descriptor errors and existing broken-pipe handling. Allocation,
syscall, blocked-write cancellation and four-slot admission tests run for both the
legacy and new raw writer paths. New module installation and source inventories
are reconciled; the two console adapters are explicitly unmeasured by the bounded
coverage corpus. Final seed refresh and full checks remain for the settled batch.

## Command-based process adapters, 21 November 2026

PW4's `worker-host` route adds independent owner accounting: two real children,
cancellation/reaping of one while its peer remains alive, completed retained
results and rejected admission. Owned allocation sweeps cover retained and early
caller release with exact allocation/byte baselines. Thread, pipe, fork, poll and
read fault cases verify owner cleanup. The focused route retains ordinary/async
source and saved-bytecode process checks. Local process contracts also pass
AddressSanitizer/UndefinedBehaviorSanitizer (macOS leak detection disabled; the
allocator sweeps provide the allocation evidence). Public-worker host grants
and their lifecycle integration remain future PW4 work.

`tests/process_async.sh` checks ordinary/async source and saved-bytecode paths,
explicit environments, stdin/stdout/stderr, nonzero exits, signals, deadlines,
output limits, launch failure and effect/type rejection. Native process tests
cover copied environment ownership, four retained slots and recovery, cancellation
with direct-child reaping, explicit embedding grants and rejection of unrelated
completion callbacks. Fault tests cover allocation, thread, pipe, fork, poll and
read failures without retained resources. `tests/http_process.sh` checks that a
second HTTP handler can release a subprocess awaited by the first handler.
The three new process modules are explicitly unmeasured in the bounded source
coverage corpus. Focused tests do not establish an execution coverage percentage.

Combined timer/console/process local `make check` passed on 21 November in 612s
(unit 379s, bootstrap 82s), including functional and release-smoke checks. The
browser runtime bundle and unsupported-host process compilation path pass.
The 606s filesystem checkpoint is a preceding run, not a controlled performance
comparison; no throughput improvement or regression is inferred from this run.

Ordinary and async Command APIs also pass source and saved-bytecode tests from a
relocated installation with spaces in its path, without checkout library overrides.


## Runtime/testing support migration

stdlib_support.sh exercises ordinary and async workspace creation, sorted fixture
discovery, failed nonempty cleanup, successful cleanup, command comparisons, error
assertions, capture success/failure and unchanged destinations after mismatch.
It runs source and saved bytecode, checks ordered reporting/failure counts and
closed-output errors, and verifies nested bytecode arguments and async rejection.
The compiler binding suite checks native record owner names versus conflicting
stdlib declarations. Bytecode unit tests check every closed async service's await
acceptance, wrong-arity rejection and ordinary-call rejection. Seven new support
modules are explicitly unmeasured by the bounded source coverage corpus.

Final runtime/testing-support acceptance passed on 21 November: make check 583s
(unit 371s, bootstrap 81s, functional 146s), 275 focused bytecode-reader checks,
13 coverage-inventory checks, and relocated source/bytecode/disassembly tests.
Both ordinary and async checked reporting reject closed output with HostError.
These elapsed times are not a controlled performance comparison.

## Typed streaming HTTP

http_stream_async.sh checks identical ordinary/async APIs through source and
saved bytecode, EOF, response limits, invalid durations, closed handles, opaque
handle checking and effect rejection. Its live HTTP handler reads from another
route on the same server, proving the scheduler can advance that route while
the first handler waits. Native tests cover foreign handles, numeric forgery,
overlapping reads/close, cancellation before and after receipt, teardown during
a read, exact sub-millisecond deadlines, repeated EOF and embedding grants.
Allocation sweeps cover open/result/read/close failure cleanup. The two new
Panack wrappers are explicitly unmeasured by the bounded coverage corpus.

Final streaming acceptance passed on 21 November: make check 647s (unit 406s,
bootstrap 86s, functional 158s), native sanitizer checks, 2,200 native allocation
failures, all 284 bytecode-reader checks, 13 coverage-inventory checks, and
relocated-install API/handler tests with exact seed and module comparisons.
These are acceptance timings, not a controlled performance comparison.

### Typed digest/gzip adapters (21 November 2026)

`tests/cpu_resources.sh` checks ordinary/async source execution, compiled artifacts,
disassembly, known SHA-256 output, pure mutation rejection and opaque-handle type
checking. Native digest tests cover alias lifetime, foreign/forged handles,
teardown, gzip member/trailer/truncation/output budgets, bounded multi-step output,
forced scheduler yields and cancellation before/after a step. Allocation sweeps
include resource creation, mutation, close, teardown and pure hash output.
Sanitizer checks pass. Four new modules are explicitly unmeasured by the bounded
source-coverage corpus; focused assertions do not imply execution coverage.
Final local `make check` passed in 625s: unit 386s, bootstrap 84s and functional
161s, plus archive/quick-start checks. All 305 bytecode-reader checks pass.
Relocated-install ordinary/async tests and unrelated-directory imports pass in
source, bytecode and disassembly modes. This run is comparable with the preceding
647s checkpoint, not evidence of a product performance improvement. Historical
validation-budget warnings remain subject to GI#106 reassessment.

### Checked UTF-8 and byte/path aliases (21 November 2026)

`tests/encoding_values.sh` covers empty/multibyte/NUL input, scalar boundaries, all
256 single-byte inputs, six failure categories, first-error byte offsets, rendering,
byte slice bounds and lexical parent compatibility in source and saved bytecode.
Legacy invalid UTF-8 and slice bounds still trap. Compiler unit tests reject
spoofed module identities and wrong-function access to the two primitive grants.
Existing compiled oracle fixtures are unchanged. The new encoding module is
explicitly unmeasured in source coverage. Final local `make check` passed in 626s (unit 391s, bootstrap 83s, functional
158s), including archive and quick-start checks. Relocated source/bytecode and
unrelated-directory import/disassembly checks pass. The preceding batch took
625s; historical validation-budget warnings remain subject to GI#106 review.
A separate malformed-input probe reports an invalid byte after 1 MiB of ASCII at
offset 1,048,576 in 0.41s on the development Mac, including VM execution/startup.
Valid input avoids the Panack diagnostic scan. This is a workload observation,
not a latency guarantee; invalid-input diagnosis remains linear in prefix length.

### Canonical TCP and Duration aliases (21 November 2026)

`tests/tcp_canonical.sh` uses independent native peers to test exchange, bounded,
streaming and continuous servers in source/bytecode modes, including signal-driven
shutdown. Duration tests cover negative, zero, fractional milliseconds, 1 ms,
60 seconds and over-limit values; invalid durations are rejected before native
network admission. Zero drain is accepted. Compiler unit tests reserve legacy
native record schemas while keeping canonical limit identities distinct.
The new module is explicitly unmeasured by source coverage. There is no per-byte
or per-client conversion overhead: conversion happens once at exchange/server
admission. Final local `make check` passed in 626s (unit 391s, bootstrap 83s, functional
160s), including packaging/archive smoke and quick-start checks. Relocated
installation tests pass with exact seed/module comparisons, live TCP traffic
and unrelated-directory source/bytecode/disassembly. The preceding batch also
took 626s; historical validation-budget warnings remain subject to GI#106 review.

## Bounded console input

Native console_read contracts cover overlap rejection, cancellation before input,
cancellation racing a completed read, unacknowledged-result recovery, EOF, mixed
legacy/new reads, and separate embedded input permission. Fault injection sweeps
allocation failures and checks byte recovery, descriptor cleanup and allocation
balance. Native module contracts pass under address/undefined-behavior sanitizers.

console_input.sh runs ordinary and async programs as source and saved bytecode,
including raw NUL/non-UTF-8 input, invalid limits, repeated EOF, closed stdin,
/dev/null, the 64 KiB boundary and legacy read-ahead compatibility. Pure callers
are rejected. The unsupported-host branch compiles in native header checks; a
WASI-guarded adapter probe preserves legacy line input while rejecting the new
bounded API. This is branch coverage on the host, not a full browser acceptance run.
The fixture is part of make functional. Existing console modules remain explicitly
unmeasured in source coverage; these checks do not claim collected source coverage.
Final local make check passed in 654s (21 November), including unit/functional,
bootstrap, packaging and installed smoke. The exact packaged seed and console
modules pass the complete fixtures after relocation, plus source, saved bytecode
and disassembly from an unrelated directory without checkout overrides.

## Console, sleep and process domain errors

domain_errors.sh asserts typed categories, requested context, exact representative
rendering, unknown-code/native-number preservation, zero versus elapsed timeout,
negative/oversized timeouts, launch failures, output limits, invalid environments
and successful nonzero exits. It runs ordinary and async source and saved bytecode,
including shared-type annotations. Existing console, process, timer, HTTP-progress
and testing-helper fixtures cover compatibility and effects. New error modules
are explicitly unmeasured in source coverage. Final local make check passed in
621s (21 November), with corrected installation inventory, packaging and installed
smoke. The relocated toolchain passes the complete error fixture and unrelated-
directory source/bytecode/disassembly checks. Ordinary and sanitizer oracle checks
also pass; compiler seed bytes are unchanged.

## Filesystem errors and stdlib nominal identity

filesystem_errors.sh covers ordinary/async metadata, missing paths, read limits,
file kinds, directory failures, confined reads, staging conflicts and invalid
handles, native preservation, unknown codes and exact representative rendering
in source and saved bytecode. async_filesystem_general.sh retains successful
ordinary/async/staging and effect acceptance. stdlib_nominal_identity.sh loads two
stdlib modules with identically named enums, constructors and records but different
payloads, then checks their values and native FileKind compatibility in source and
saved bytecode. New adapters/errors are explicitly unmeasured in source coverage.
Final local make check passed in 628s (unit 393s, bootstrap 85s, functional 167s, 21 November), including packaging and installed smoke. Relocated ordinary/async source, saved-bytecode and unrelated-directory acceptance passes. Integration remains pending; development CI stays off.

## Digest/gzip domain errors

resource_errors.sh exercises ordinary/async source and saved bytecode for oversized
chunks, successful retry, completed/closed handles, invalid creation limits,
exhausted output budgets, corrupt CRC, truncated input, zero-budget empty output,
unknown native preservation, exact rendering and cumulative decoder quotas.
Host-runtime unit checks distinguish the same native code by operation and verify
unknown/native and successful-value preservation. Existing cpu_resources.sh keeps
resource/effect and successful concatenated-member coverage. New error modules
are explicitly unmeasured in the bounded source-coverage corpus. Focused ordinary/async source and saved-bytecode checks pass. Final local make check passed in 645s (21 November), including unit, functional, bootstrap and packaging checks. Relocated installation with a spaced path passed the ordinary/async resource and compatibility fixtures. Integration remains pending and development CI stays off.

## HTTP stream domain errors (21 November 2026)

HTTP stream error fixtures cover trusted TLS, hostname mismatch, untrusted certificates, ordinary/async source and bytecode, native-cause preservation, invalid timeout, stale stream and unknown errors. Existing stream progress/lifecycle and legacy TLS tests remain registered. The new error module is explicitly unmeasured in the bounded source-coverage corpus.

HTTP stream domain errors pass focused real-TLS, ordinary/async and compatibility checks, final local make check (685s, 21 November), and relocated-install real TLS source/bytecode acceptance. Compiler seed and unchanged-program bytecode artifacts remain unchanged. Integration remains pending and development CI stays off.

## TCP and diagnostic HTTP client (21 November 2026)

TCP fixtures cover all server modes, typed refusal/timeout/response-limit failures, Duration rejection, unknown detail and callback/native ambiguity. The diagnostic HTTP client reuses success/framing/limit/invalid-URL/DNS/connect/timeout/TLS fixtures in source and bytecode modes, including actual native TLS detail. No execution-coverage percentage is inferred; the TCP errors module is explicitly unmeasured in the bounded corpus.

TCP domain errors and the diagnostic HTTP client pass focused source/bytecode checks, final local make check (676s, 21 November), and relocated source/saved-bytecode execution. The subsequent 22 November repair reconciles all 25 HTTP builtin arities and local-resource call permissions in the self-hosted decoder with the native verifier. Focused legacy/diagnostic-client and routed-server disassembly checks pass. The compiler seed is refreshed; unchanged-program native oracle contracts pass. Final local make check passed in 674s (22 November), including all 427 bytecode tests, public HTTP disassembly, packaging and installed smoke. Relocated TCP and diagnostic-client source/bytecode/disassembly acceptance also passed. Integration remains pending and development CI stays off.

HTTP disassembly regressions now cover both package clients and a routed server
through the public CLI (`tests/http_disassembly.sh`). The bytecode unit suite uses
independent expected signatures for all 25 HTTP builtins, wrong arities, pure
mutation rejection, transitive local wrappers and unsafe wrapper boundaries.
Final local make check passed in 674s (22 November), including all 427 bytecode
tests. Relocated source/bytecode/disassembly acceptance passed.

The first restricted-environment full run stopped when the packaged HTTP smoke
fixture could not allocate a loopback port. The focused packaged smoke passed
with socket access before the successful full rerun; no assertion was relaxed.

## Async stdlib examples (23 November 2026)

Three new named examples (async_timing, async_temporary_note, async_pipe_input)
pass source, compilation and saved-bytecode transcript checks. Inventory grows
from 38/589 to 41 examples/598 assertions. Inventory mutation tests and updated
runner_smoke compilation pass. Only example registration data changes in the
runners; no execution logic changes. The focused-example route applies on top
of fully validated revision 3d4daae. Existing domain-error regression fixtures
retain failure, cancellation and lifecycle coverage; the new examples demonstrate
normal application use rather than replacing those tests.

Async resource example follow-up (23 November): async_digest and async_gzip pass
named source/compile/bytecode transcripts. Inventory now contains 43 examples
and 604 assertions; mutation checks and runner_smoke compilation pass. Uptime
HTTP source/bytecode checks cover the canonical as_nanoseconds spelling. Existing
resource_errors/cpu_resources regressions remain the failure/lifecycle evidence.
Focused example validation applies over dbbc3f7; execution logic, compiler, VM
and stdlib implementation are unchanged.

AS5 core gaps covered (23 November): added console EOF/bounds and staged/confined
publication examples, a diagnostic HTTP client package example, and their
walkthroughs. Canonical UTF-8 decoding and checked reporting examples retain
their transcripts; compatibility filesystem/process recipes are explicitly
labelled rather than silently removed. Focused named source/compile/bytecode
checks, console Unicode/bounds/failure cases, HTTP 200/404/invalid URL cases,
45-example/610-assertion inventory mutation checks and documentation links pass.
Only example/guide/test-registration work changed; compiler, VM, stdlib and
shared runner logic are unchanged. No full-suite rerun or development CI.
Website adaptation and owner review remain, as does integration acceptance.

Integration follow-up, 23 November: run 45163842662 passed both platform package jobs but stopped before full validation because the manifest regression expected an older unmeasured-source list. The manifest already accounts for the ten added error/compatibility modules with reasons. This correction updates only the explicit expected inventory; coverage eligibility, measurement and thresholds are unchanged. The exact seven-file policy suite passes locally. Hosted full acceptance remains pending a new integration run.

### CS1 anonymous-function development evidence (27 November 2026)

The module-binding suite passes 2,151 assertions after adding separate anonymous
body/effect checks and anonymous runtime fixtures to body, code and module-summary
cache tests. Positive cases include contextual parameters, generic callbacks and
independent nested effects. Negative cases cover missing parameter types, captured
reads/writes, result mismatches, pure/async violations and invalid callable arity.
Fresh and cached effect diagnostics agree. The runtime fixtures under
`fixtures/compiler_contracts/anonymous_functions/` also run through the candidate
compiler and saved bytecode with matching output.

This is development evidence, not acceptance of CS1: compound contextual typing,
explanation/diagnostic review, final functional registration, compatibility and
full validation remain. No bytecode-version change or CI run accompanies this
checkpoint.


27 November, compound contextual typing checkpoint: expected callable inputs now
flow through if/match results, block tails, reassignment and compound callback
arguments. Nested anonymous bodies also receive an explicit result annotation.
Argument checking replays compound callbacks in source order after gathering
input types, preserving mutation-based invalidation of guarded facts. A paired
regression accepts guarded subtraction without a preceding mutation and rejects
it when an earlier argument writes the guarded variable. Runtime selection
effects occur once.

The module-binding/cache suite passes 2,180 assertions, explanations 266 and
purity 39. Candidate source execution and verified saved bytecode match the
expanded fixed transcript. Remaining work is the contextual-type acceptance
audit (including aggregate/constructor positions), explanation/diagnostic review,
final functional registration and compatibility/full validation. CS1 remains in
progress, with zero accepted implementation points; CS2–CS4 remain planned. No
CI or bootstrap refresh. The extra checking pass is limited to calls containing
compound callback expressions; ordinary calls retain their current path. No VM
or bytecode changes. Website claims remain unchanged until feature acceptance.


27 November, collection and evidence checkpoint: known array element types now
reach anonymous parameters, including nested arrays, returned arrays and callback
arrays supplied as arguments. Existing record constructor signatures also supply
callback inputs. Regressions reject incompatible parameter types, impure bodies
in pure callback arrays and unannotated inputs without context. Explanation
evidence retains the exact anonymous body expression and its checked result; the
missing-parameter diagnostic is asserted verbatim. The module-binding/cache suite
passes 2,205 assertions. Expanded source and saved-bytecode transcripts match.
The candidate passes native-oracle-artifacts for unchanged-program bytecode.

CS1 remains in progress: finish the constructor/generic contextual boundary audit,
end-to-end explanation review, functional registration and final bootstrap/full
validation. No CI or bootstrap refresh. CS2–CS4 remain planned and accepted
implementation contribution stays zero. The array pass reuses source-order child
checking; no VM, bytecode-format or runtime representation change. No website
publication; the proposal and test evidence describe development support.


27 November, CS1 acceptance checkpoint: constructor context now supplies callback
inputs through generic records and enum payloads, including nested arrays and
qualified constructors. Ordinary function calls retain input-only inference; a
regression rejects deriving an anonymous parameter from the receiving result.
Explanation traversal enters anonymous bodies for type-at-position, inferred
locals and guard evidence. The public CLI checks the original source locations.

The module/cache suite passes 2,219 assertions. Ordinary and async functional cases
pass source, compile and saved-bytecode checks; the CLI explanation fixture also
passes all three modes, with 121 internal assertions. The fixture inventory and
its mutation tests pass (616 outer transcript assertions). Candidate unchanged-
program bytecode compatibility passed. Bootstrap refresh produced identical
stage 2/3/4 compilers (88fa8a2ec9c850afb7e64bc714bca7eec194e9e8524e5821b8338e0be53c25ad)
and matching standard-library artifacts/output. Final make check is running.
CS1 remains unaccepted pending that result and integration; CS2–CS4 remain planned.
No development CI or website publication. Specification and architecture now
describe noncapturing support; closures and State are not claimed. The runtime
and bytecode version are unchanged. Constructor-context inference is restricted
to constructor calls with an expected type; ordinary calls keep their rules.


CS1 final local acceptance, 27 November: make check passed in 708 seconds with
host access (unit 421s, bootstrap 94s and functional 220s; bootstrap overlaps
unit). Relocated-package smoke and quick-start passed. The suite caught a stale
watchdog observation hook after the contextual block checker was introduced; the
test-only observer now recognises both block entry points, with explicit stall,
recovery and unchanged-budget assertions. No production VM or timeout policy
change was needed. Earlier sandbox failure and the watchdog failure were fixed
before this successful final run.

CS1 implementation and local acceptance are complete, pending next integration
and hosted acceptance. CS2–CS4 remain planned. Accepted implementation points
stay at zero until integration acceptance; RM#162 remains open. The measured
full-run duration is evidence, not a new performance target. No development CI
or website publication occurred.


CS2 runtime foundation (27 November): native closure tests cover retained lifetime,
lexical identity/value-based equality, nested closure resource rejection, all
current forbidden native categories, hidden array-storage ownership and append
cycle prevention. A shared 129-node graph exercises iterative deduplicated
eligibility traversal and shared-capture equality. Allocation-failure sweeps cover
worklist/hash growth and partial closure construction. Ordinary collection and
concatenation regression checks also run. These are focused development checks;
source closures, invocation, iterator snapshots and final full acceptance remain.

The CS2 foundation checks pass in normal and ASan/UBSan native builds. Allocation-
failure sweeps pass, as do collection/concatenation regressions and the existing
public CLI callable fixture in source/compile/saved-bytecode modes (4 assertions).
No compiler rebuild or bootstrap refresh was needed. Full validation is reserved
for the completed CS2 implementation; this checkpoint is not slice acceptance.

CS2 checked invocation adds native tests for capture-prefix/explicit-argument
order (including inline/heap boundaries), repeated calls, pure/ordinary/async
callee and caller combinations, verifier rejection of await outside async,
missing/builtin targets and arity mismatch. Resumable execution retains captures
after the caller releases the callable, and releases them on completion,
cancellation and trap. Fault injection covers both inline and heap combined
argument vectors and partially constructed frames. Source construction and
host-retained callback coverage remain pending.

Checked-invocation focused checks pass in normal and ASan/UBSan builds, including
the suspension/cancellation/trap cases. Allocation-failure sweeps and existing
call-argument/call-link regressions pass. The public CLI callable fixture passes
all four assertions after rebuilding the VM. Documentation/link checks pass.
No full suite, compiler bootstrap rebuild or CI was run for this intermediate
checkpoint; those checks remain part of completed-slice acceptance.

CS2 candidate source captures (27 November): module-binding/effect checks now
include immutable parameters, repeated references, nested closures, generic
captures, unused resources, callbacks accepting resources and immutable snapshots
of mutable locals. Negative cases reject mutable captures, self-reference and
resources through arrays, records and enums. Phantom generic arguments alone do
not imply a retained resource. Existing disk-body cache tests round-trip the
expanded anonymous fixture and compare diagnostics and emitted bytecode.
Candidate ordinary/async fixtures execute source and saved bytecode with matching
transcripts. Public-launcher fixture acceptance waits for bootstrap refresh.
Native constructor tests cover malformed targets, arity mismatch and resources;
allocation-failure sweeps and ASan/UBSan checks pass. Final full validation remains
pending the completed CS2 slice, including host-retained callbacks and iterators.

Final focused source-lowering results: 2,259 binding/effect/cache assertions pass,
including acceptance at 255 total hidden/explicit parameters and rejection at
256. The candidate artifact compatibility oracle passes. Ordinary and async
source/saved-bytecode transcripts match. This does not replace final bootstrap,
public-launcher or full-slice validation.

### CS2 retained host callbacks (27 November 2026)

`host-closures` covers retained HTTP ordinary/contextual routes and fallback, TCP
finite/streaming/service callbacks and readiness, target/arity rejection and
lifetime cleanup. Native and ASan/UBSan runs pass. The closure fault sweep covers
host child frame allocation failures. `tests/http_closures.sh` is registered in
functional validation; candidate source and saved bytecode pass all four HTTP
combinations. The anonymous-function fixture checks repeated captured array/range
iteration and per-iteration capture values. Binding/cache tests: 2,265 passed.
The existing zero-grace TCP assertion failed once before passing on retry and
under sanitizers; final broad validation remains pending with CS2 acceptance.

CS2 capture explanations: focused tests cover accepted, mutable and resource
captures, generic values, shadowed parameters, declaration origins, evidence-free
ordinary compilation and cache round trips. CLI cases assert lifetime wording,
rejection guidance and declaration context. The terminal regression opens a
capture decision and follows its source. Final broad acceptance remains pending.

CS2 local acceptance: full make check passed in 725s on 27 November, including
the public HTTP closure fixture, functional explanations, packaging and relocation.
The binding/cache suite passed 2,313 assertions; 123 CLI explanation cases and the
terminal capture/origin regression passed. The zero-grace TCP case passed in the
full run. Bootstrap fixed point and stdlib conformance passed. Integration remains
pending; no further full run is needed solely for subsequent status Markdown.

CS2 integration correction, 27 November: PR #704 merged at `149f629`. Integration
run 46067182572 passed both platform package checks but failed coverage policy:
the new capture_explanations.panack file was missing from the manifest. The follow-up
adds it to eligible compiler sources and refreshes declaration exclusions with the
production parser/inventory (53 eligible files, 556 excluded declarations). No
executable code or coverage threshold is excluded or relaxed. All 77 hosted-policy
tests pass locally. Product code is unchanged from the 725s full validation.
CS2 acceptance awaits the repaired integration gate; programme progress stays 20/100.

CS2 complete, 27 November: retained captures and explanations merged through
[PR #704](https://github.com/sproates/panackelty/pull/704); coverage inventory was
reconciled in [PR #705](https://github.com/sproates/panackelty/pull/705).
[Integration run 46067730132](https://github.com/sproates/panackelty/actions/runs/46067730132)
passed for `31422e0`, including both platform package checks, coverage policy and
the integration gate. Full local make check passed in 725s; focused terminal,
CLI, cache, lifetime, allocation-failure and sanitizer evidence is recorded above.
CS2 earns 30/30 points. CS1 remains 20/20; CS3 State (30) and CS4 combined examples,
installed acceptance and website guidance (20) remain planned. Accepted programme
progress is 50/100. RM#162 remains open; there is no separate CS2 issue to close.
No State implementation, release or website publication is claimed.

## CS3 State development evidence (27 November 2026)

`tests/state_cells.sh` covers ordinary/async create/read/update, retained cells,
source/saved-bytecode agreement, payload and effect rejection, recursive generic
helpers and requirements retained through warm code-cache caller edits.
`tests/unit/vm/state.c` covers identity, snapshots, reservation ownership, exact
commit boundaries, contention, cancellation, deadlines, forged effects/handles,
rejected replacement capabilities, sealed array storage and collection keys.
Fault injection covers 59 State/reference allocation sites. Controlled scheduler
steps establish ordering without wall-clock sleeps. Native and focused source tests
have passed; final bootstrap/full-suite acceptance is still pending.

CS3 final local acceptance, 28 November: make check passed in 725s, including
State source/bytecode and cache cases, 2,313 binding/cache assertions, native
contracts, bootstrap, archive relocation and quick-start. Reviewed disassembly
and source-span expectations include the callable-tagging instruction; the package
inventory includes both State modules. Integration acceptance is pending.

CS4 focused example acceptance (28 November): `node tests/http_state_examples.cjs`
checks the standalone counter and both HTTP forms in source/bytecode modes. It
checks exact counts across four overlapping requests per batch, monotonic uptime,
404 requests excluded from the count, HTTP 503 after a committed increment, and
startup clock failure. Fault cases replace exactly one clock read in temporary
copies; shipped programs have no test switches. The same tests pass with a relocated
installed command and no source-tree overrides. VM cancellation/commit ordering
remains covered by CS3 controlled scheduler tests. No new compiler/runtime changes.

### Stdlib coverage final test batch (29 November 2026)

The development error-contract suite now passes 358 assertions, including exact
renderings across filesystem, digest, gzip, HTTP, TCP, timer and structured
validation diagnostics. Numeric staging publication/alias consumption and ordinary
process.exit status/no-continuation pass from source and saved bytecode. All 47
focused collection cases pass. Final full validation, hosted collection and publication pass. Acceptance is tracked in [the inventory](../docs/history/stdlib-coverage/STDLIB_COVERAGE_INVENTORY.md#completion-checklist-reconciled-29-november-2026).

### Integrated stdlib report contract

The source baseline embeds the reviewed `stdlib.json` batch in its manifest and
requires all declared stdlib sessions, including exact TCP/HTTP handler counts.
The collector combines raw observations with the original corpus before computing
metrics, so shared source files have one denominator. A changed batch requires
manifest-policy review; changed exclusions still require separate review. The
publisher accepts nested stdlib paths and enforces the same session counts.

The report lists exact-environment and testing subprocess measurement exclusions.
Their normal tests remain required; the report does not manufacture observations
from those results. The declaration-only runtime/bytecode adapter stays outside
the executable denominator. Publication still requires a successful exact-commit
hosted run on next and the independent publisher's provenance checks.

Run integrated collection after full validation has finished. The plan cache
snapshots source candidates beneath `src/` and `tests/`, including temporary
fixtures. Running functional tests concurrently can legitimately invalidate that
snapshot and reject the report, even when every assertion passes. Reuse verified
preparation with fresh executions once those temporary fixtures have been removed;
do not bypass the input-identity check.

## Intrinsic contract boundary

`runner/intrinsic_contracts_unit.panack` supplies 14 direct assertions for State
creation/read/update, asynchronous call identity, argument arity, child source
locations, invalid cells/callbacks, deferred compatibility, evidence retention
and unresolved owner-specific holes. It runs in `make unit` and `make check`.
The E8 extraction also compares baseline/candidate emitted bytecode, diagnostics
and explanation text for representative State, TCP and HTTP programs. This is
behavioural parity evidence, not a new coverage percentage or a complete native
interface decoupling.

### Shared HTTP native-contract proof

`native_contracts_unit.panack` independently asserts all nine signatures, effects
and wrapper owners and rejects invalid declaration inputs. The registry freshness
check rejects stale output and repeated migrated names in the old tables.
`native_contract_extension.sh` builds an isolated compiler and VM with one extra
contract, wrapper and C implementation, then asserts source execution, both
bytecode verifiers and saved-bytecode output. It also proves that swapping valid
async read/close dispatch identifiers fails the native behaviour tests.

The native HTTP suite checks network permission denied and enabled for all three
async stream operations. Existing stream fixtures retain typed/legacy source and
bytecode, EOF, bounds, cancellation, alias invalidation, errors and TLS coverage.
The shared declarations and emitter are added to the measured compiler scope,
with their assertion session; existing sources and sessions remain accounted for.

### Shared directory-staging declarations

The native-contract unit suite now asserts 30 operations, including all 21
typed ordinary, typed async and legacy staging signatures and owners. It rejects
cross-family async dispatch and use of a typed callback for a legacy handle.
Existing ordinary/async staging conformance fixtures exercise source and saved
bytecode, create-only conflicts, replacement, symlinks and alias invalidation.
Native filesystem and worker tests retain confinement, cancellation and deferred
cleanup checks. No existing coverage scope or assertion session is removed.

### Shared digest/gzip resource declarations

The native-contract suite now has 67 assertions covering 51 operations. The
21 new resource entries preserve existing signature, effect and wrapper-owner
expectations. Negative checks reject filesystem scheduling for a CPU resource,
a digest callback for gzip and pure hashing in the impure-resource schema.
Existing CPU-resource and resource-error fixtures cover ordinary/async source
and saved bytecode, legacy gzip, digest vectors, corruption, truncation, quotas
and handle invalidation. Native digest and worker checks retain lifecycle and
cancellation coverage. No measured source or assertion session is removed.

### Shared bounded filesystem declarations

The native-contract suite has 75 assertions covering 57 shared operations. Six
new ordinary/async chunk-read, atomic-write and confined-link-read expectations
preserve the previous handwritten interfaces; callback and scheduler mutations
are rejected. Existing general, confined and error fixtures produce six identical
artifacts, pass both verifiers and execute their assertions. Five invalid-use
cases retain their diagnostics. All 209 VM registry rows preserve their fields.
Coverage integrity retains 107 measured files, 79 assertion sessions and 122
executions. Only exclusion line numbers move in module_bodies.panack and
native_registry.panack; identities and reasons are unchanged. Full local
validation passed in 834 seconds; the [migration record](../docs/roadmap/records/native-contract-inventory.md) owns the
current delivery evidence.

### Shared confined filesystem declarations

The contract suite passes 84 assertions covering 63 shared operations. Six
ordinary/async root-identity, confined-read and directory-overlap contracts retain
their types, wrapper grants and dispatch. Negative tests reject substitutions
between root-identity, confined-read and general filesystem dispatch handlers,
and the wrong ordinary callback. Six general/confined/error artifacts remain
identical, pass both verifiers and execute their assertions. Six invalid-use
cases retain their diagnostics, including nominal lookalike rejection.
Coverage integrity retains 107 files, 79 assertion sessions and 122 executions.
Only exclusion line numbers move in module_bodies.panack and native_registry.panack;
identities and reasons are unchanged. Full local validation passed in 827 seconds; the
[migration record](../docs/roadmap/records/native-contract-inventory.md) owns
current acceptance evidence.

### General filesystem and host native contracts

The combined GI#577 batch adds 37 operations, with 206 contract assertions over
100 declarations. Tests cover exact owner pairs, multiple wrappers, malformed
owned methods and composite types, and dispatch/callback substitutions.
Existing filesystem, console and process fixtures exercise ordinary and async
source and saved-bytecode behaviour. Full local validation passed in 790 seconds; coverage-integrity acceptance is
recorded below. Hosted integration acceptance passed; see the evidence below.

The first full run stopped at an existing TCP test which assumed a connected
peer was ready after one nonblocking poll. The isolated test passed; the test now
uses its existing bounded drain helper before asserting the same server error.
Runtime code and the rejection assertion are unchanged. The final full validation passed
after this test-only correction.

Coverage integrity passes for all 107 measured files, 79 assertion sessions and
122 executions. The only added exclusions are the non-executable NativeOwner
record and NativeResult enum declarations. Existing semantic exclusion sites and
reasons are retained; imports, line numbers and declaration IDs move with the
refactor. The reviewed hash is `c8853603681f679c458e2737e214cd7eafe727f7857f06f7f12f076a7216aecb`. Source and toolchain hashes match
the completed candidate. This is local evidence, not a coverage publication.

The corrected TCP callback test passed ten focused runs. The final `make check`
passed in **790 seconds**, including unit, functional, bootstrap, packaging,
installation and quick-start checks. Coverage-policy regression tests pass
(79 tests). Hosted integration acceptance passed; see the evidence below.

[PR #761](https://github.com/sproates/panackelty/pull/761) merged as `3f46b830ef7bc943750041508fd79f9b8669d8b0`.
[Hosted acceptance](https://github.com/sproates/panackelty/actions/runs/46329457907) passed all
17 validation jobs and the aggregate check. Check and bounded bytecode fuzzing
also passed for that commit. No acceptance remains for this batch; GI#577 stays
open for the remaining families.

### Pure-value and legacy host contracts

The 27-operation GI#577 batch adds explicit purity and direct Void/optional Path
results. All 342 contract assertions pass, covering 127 declarations, effect and
callback substitution, wrapper ownership and invalid type shapes. The extension
proof exercises a new pure operation as well as the ordinary HTTP fixture.
Final full validation and coverage-integrity acceptance remain pending.

Coverage integrity retains 107 measured files, 79 assertion sessions and 122
executions. Review against the accepted 100-contract report found no new
exclusions: only declaration positions and the native_impure import changed.
The reviewed exclusion hash is
`f6adf464876b68ff668008ebafa808d1e5e64ccb56b8b9b3b79c9a4a4e2db36a`.
Source and toolchain hashes match the collected working tree; the unchanged
policy checker accepts the saved report and all 79 integrity regressions pass.

Full local validation passed in 874 seconds, including all 2,314 module-binding
assertions, ordinary/pure extension proofs, mutation rejection, native artifact
oracles, bootstrap fixed points and source/saved-bytecode functional suites.
Hosted acceptance passed for merged revision
`1ff8bb27a17076c18d810f97c8fa6c46b4121198`: all 17 Linux/macOS jobs and
the aggregate check in [run 46337196251](https://github.com/sproates/panackelty/actions/runs/46337196251),
plus Check and bounded bytecode fuzzing.

## Specialised native metadata, 30 November 2026

All 661 native-contract assertions pass. Baseline query parity covers all 209
registry names, lowered aliases, three virtual compiler calls and unknown names.
The generated registry retains every prior arity, purity, dispatch and callback.
Malformed names, duplicate names, alias errors, invalid visibility, async/pure
combinations and unsupported callbacks/dispatch reject. Fixed-signature duplicate
checks remain; VM rows and specialised recognition/effect queries must now also
come from shared metadata. All 2,314 binding assertions and native artifact
oracles pass. Full local validation passed in 884 seconds, including ordinary/pure
extension proofs, mutation rejection, source/bytecode functional suites and
bootstrap checks. Hosted validation passed for merged revision
`f2279875996b9299c4dd6506515a6fc9816e60db`: all 17 Linux/macOS jobs and
the aggregate check in [run 46472271430](https://github.com/sproates/panackelty/actions/runs/46472271430),
plus Check and bounded bytecode fuzzing.

Coverage retains 107 measured files, 79 assertion sessions and 122 executions.
Review against the accepted 127-contract report adds one non-executable record
declaration exclusion for NativeSpecialisation. Other changes are imports and
declaration positions; no executable code is newly excluded. The reviewed hash
is `1f1450c2eb98b532f2443010814849a9b1ca84d81cda1f8aa634ea754ac56fd6`.
Source and toolchain hashes match the report, which passes the unchanged policy
checker.

All 79 coverage-integrity regressions and documentation checks pass.

## Final native-contract cleanup accepted, 30 November 2026

The GI#577 closure assessment identifies 39 remaining specialised wrapper grants
and eight argument-count tables. These now use shared metadata, with toolchain
identity preserved and no changes to specialised type/callback/resource checks.
The [assessment](../docs/roadmap/records/native-contract-inventory.md) records the retained semantic boundary. Full local validation passed in 930 seconds, with 749 contract assertions and
3,991 module-binding assertions. Coverage retains 107 files, 79 sessions and 122
executions, with no new executable exclusions; all 88 integrity regressions pass.
Final hosted integration acceptance passed; GI#577 is complete.

[PR #767](https://github.com/sproates/panackelty/pull/767) merged as
`a27d9b4d9448a21a4394707b9902684aedc55af2`.
[Final integration acceptance](https://github.com/sproates/panackelty/actions/runs/46482879455)
passed all 17 Linux/macOS execution jobs and the aggregate gate.
[Check](https://github.com/sproates/panackelty/actions/runs/46482874238) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46482886913)
also passed for that revision. The compiler logs confirm the exact merged source,
749 contract assertions, extension execution and stale/dispatch mutation rejection.

The first matrix attempt timed out in the macOS source-mode CLI proof fixture
(120-second aggregate limit); compilation and saved-bytecode cases passed.
The focused local repeat and the unchanged-code hosted rerun passed. The precise
reason for the initial timeout remains unconfirmed; no timeout was relaxed.

GI#577 is complete for the assessed native-contract scope. All 209 VM registry
rows, 127 fixed signatures and specialised wrapper grants consume shared
declarations. Generic inference, callback/capture safety and runtime resource
checks remain deliberate semantic implementations, as documented in the closure
assessment. No acceptance remains. This does not publish alpha.17 or extend the
completed E1–E9 programme, which remains 100/100.

### Engineering-quality follow-up regressions (RM#175)

- `unit/vm/value_depth.c` compares independently constructed equal and unequal
  graphs at 30,000 levels through verified bytecode on a 512 KiB thread stack.
  Arrays, records and variants retain rendering and cleanup coverage.
- `unit/vm/native_faults.c` sweeps equality traversal growth and propagation
  through both comparison operators, map lookup/update and set lookup/update.
  Failed allocation must not become inequality or a successful collection result.
- `functional/cases/collections` compares recursive enum values at 30,000 levels,
  checks a later unequal sibling, and uses separate equal values as map/set keys
  through source execution, compilation and saved bytecode.
- `unit/vm/native_modules.c` checks 4,001-function dependency chains, duplicate
  edges, seeded cycles and blocking leaves. Allocation sweeps cover effect-graph
  preparation and keep verification flags disabled on failure.
- The explanation-test helper preserves native launch error numbers. Its proof
  fixture checks formatting with and without a native code. This closes a
  diagnostic gap; it does not establish the cause of the 30 November macOS
  nightly failure or complete RM#180.

### Body-checker ownership (EQ4)

Guard/domain reasoning, checked core-call validation, type rules and evidence
visitors have separate acyclic owners. Expression and statement binding retain
their existing recursive group. The compiler explanation suite and native oracle
artifacts check diagnostic decisions and emitted bytecode after extraction;
namespace seed staging includes all four modules. Native-registry regressions
search the new owners as well as the orchestrator, so moving code cannot hide
an independently maintained declaration table. Source coverage follows the moved
functions into four additional measured files; its test sessions remain unchanged.

The local EQ4 collection passed all 79 assertion sessions and 122 executions
across 111 measured files. Audited totals remain 22,524 executable lines, 1,519
functions and 17,386 branches. The same six record declarations remain excluded;
only import declarations and positions change. All unrelated source/exclusion
hashes match the prior accepted collection. Two body-cache decoder short-circuit
edges were unobserved in this run; no percentage threshold was changed. The
reviewed exclusion digest is recorded in `source_coverage/policy.json`.

## Decimal formatting development coverage

The `decimal_formatting` functional fixture checks exact source and saved-bytecode
output for numeric inputs, guarded values, all rounding modes, precision limits,
named arguments and concrete pure wrappers. Compiler checker cases reject
non-numeric and unconstrained generic inputs, invalid precision and private native
access. Native contracts cover exponent extremes, large values, verifier arity and
untrusted operands. Fault injection checks allocation cleanup for decimal carry,
padding and rational division. Both new stdlib modules are included in measured
source scope; the assertion batch adds the same complete-program transcript.

Native variant schema contracts (`unit/vm/schema_variants.c`) cover distinct
Option/Result payload positions, recursive Tree payloads, empty enums, copied names,
foreign binder rejection, exact text/arity/quota limits and retained payload handles.
Literal three-section fixtures cover decoding and every truncated section prefix;
allocation-failure sweeps include malformed variant, function and base sections,
with no published owner or surviving budget charge on rejection.

Native record-field schema tests cover permuted declaration/binder positions, a
nonzero field slice, distinct generic fields, recursive collection fields, empty
records, closed budgets, retained member lifetimes and partial quota rollback.
Allocation-failure sweeps also exercise member resolution. These tests validate
expected member contracts, not actual stored values.

Retained call-result checks in `unit/vm/schema.c` cover independent result ownership,
exact-budget reuse, equal-structure/different-expression misses, closed budgets,
generic collection rejection and guard predicates. `unit/vm/native_faults.c`
checks allocation-free warm reuse with injection armed, and allocation failure
and retry on a different expression. Existing construction rollback checks remain.
Full normal native-unit and native-fault suites pass, with 7,142 injected allocation
failures checked; focused ASan/UBSan schema selections also pass. Additional isolated
saturation/output-alias checks and their reproduction sources are recorded in the
[performance report](VALIDATION_PROFILE.md#gi789-retained-call-result-schemas-11-december-2026);
they do not add a public test API. This development checkpoint does not replace
the pending full programme validation.

Closed-root sharing tests cover exact expression identity, owner separation,
generic-dependent isolation, closed roots used as generic children, forward guard
bases, preserved guard rejection, bitmap word boundaries and owner quota charges.
Fault injection checks cold construction rollback, allocation-free live hits,
uncached graph children, last-reference invalidation and retry. Existing
comparison-work fixtures use distinct equivalent roots to retain their original
limit assertions; the repeated-root identity assertion now checks sharing.
Full normal and ASan/UBSan native suites pass, with 7,052 allocation failures in
each default fault sweep. Isolated tests cover saturated replacement release
orders and all three zero-reference paths. The
[sharing record](VALIDATION_PROFILE.md#gi789-closed-compound-root-sharing-11-december-2026)
retains those fixtures and distinguishes diagnostic counts from performance
acceptance. Canonical full-programme validation remains pending.

The isolated scalar trial adds structural-check coverage across the core/value-kind
matrix, all core contracts against Void, closed-budget read-only checks, null
output and additional work-limit/overflow boundaries. The trial was rejected
on performance evidence; these assertions pass on the restored runtime in
normal and ASan/UBSan focused schema suites. See the
[trial and restoration record](VALIDATION_PROFILE.md#gi789-isolated-core-structural-check-11-december-2026).

The bounded representative assessment refreshes five existing normal worker
correctness selections against the retained runtime and a current typed writer.
Scheduling, typed/ordinary endpoint dispatch, source restrictions, snapshots,
queue ownership and cancellation/drain assertions pass. These are existing
coverage checks, not new tests or worker performance measurements; representative
throughput, latency and scaling remain unmeasured. See the
[assessment record](VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026).

Native scalar schema checks exercise all twelve core contracts against every VM
value kind, rejecting nominal and collection handles even when numeric target IDs
coincide. Real Nat/Int values preserve representation-sensitive inequality and
reference counts through acceptance. Retained handles remain readable after budget
closure without changing the schema charge. Composite/value-entry checks remain
outside this predicate's coverage.

Structural collection schema checks cover nested Array/Map/Set contents, independent
map key/value mismatches, nested scalar mismatch, unsupported empty nominal element
schemas, exact work exhaustion and retained schemas after budget closure. Repeated
aliases count as visits. These read-only checks do not certify nominal identity or
snapshot backing-storage accounting.

Nominal member-input checks cover distinct generic instantiations, ordered scalar
and array members, wrong counts/categories/variants, unsupported stored nominal
values, closed budgets and a work limit shared across members. Allocation failure
sweeps check temporary field-contract cleanup. Success does not certify existing
record identity or guarded construction.

`make typed-execution-check` compiles the opt-in Panackelty writer, emits a v10
artifact, deletes its source and executes nested checked records through direct
calls/returns/field extraction. The native probe rejects an untyped lookalike and
a separately loaded universe, verifies retained child identity after Program
teardown, and rejects every truncated artifact prefix. Independent contract-byte
mutations exercise wrong argument/return contracts; an allocation sweep covers
loading, verification, construction, calls and escaped-value cleanup. This is the
source writer's restricted record profile, not full typed transport acceptance.

The same target runs independent v10 generic-call vectors. A factory constructs
a phantom-generic record through a forwarding function, then a two-parameter
generic identity function accepts the nested nominal type. Tests cover exact hidden
arity, caller/declaration binder scope, wrong phantom results and stored members,
missing native-entry environments, ordinary-call exclusion, v9 rejection and
one-instruction resumable execution. Every truncated prefix and every allocation
failure is exercised through the native probes. This establishes native generic
execution independently of compiler emission.

`tests/typed_source_generics.cjs` compiles generic source through checked module
signatures/bodies and verifies identical artifacts for inferred and explicit type
arguments. The same saved-execution, retained-identity, truncation and allocation
probes run after deleting the source. Additional cases cover generic locals,
explicit returns, nested stored types, two independent type parameters, contextual
record construction, Nat/Int representation compatibility, nominal widening and
narrowing rejection, effect errors, generic main rejection and the 64/65-parameter and
32/33-type-level boundaries. These checks do not establish the default-writer or
bootstrap transition, broader conversion support or composite queue acceptance.

Native schema checks also exercise the aggregate construction-work limit across
nominal members. Each comparison fits alone, thirty repeated fields/payloads fit
together, and the thirty-first exhausts the shared allowance. Rejection preserves
charges and references and publishes no record; record and variant input checks
use the same allowance as structural members.

`tests/typed_conversions.cjs` compiles and executes widening at local, argument,
record-field, tail-return and explicit-return boundaries, including generic frame
substitution. Native assertions distinguish original/target phantom and nested
identities while preserving scalar aliases, rendering and equality. Record keys
retain their uncached lookup path; numeric keys retain indexed lookup and Nat/Int
representation distinctions. Allocation-failure sweeps cover each saved fixture.
Independent opcode26 mutations check v9 exclusion, bad indexes, foreign binders,
static narrowing, unreachable incompatible conversions and wrong actual source
identity. Direct native cases check exact quota/closed budgets, aggregate work
exhaustion after partial DAG conversion and 32/33-level stored-value depth, with
unchanged source references and charges after rejection. This does not establish
typed collection transport, mutable conversion or the full snapshot budget.

`tests/typed_collections.cjs` compiles array literals, generic passage, element and
whole-array widening, nested/empty arrays and indexing, then executes saved artifacts
after source deletion. Native assertions check original/converted child identities,
numeric representation, equality and extracted children surviving Program teardown.
Allocation sweeps cover those saved programs. Schema tests cover Array/Map/Set
conversion, nominal key lookup, empty values, untyped lookalike rejection, reverse
conversion, shared-work exhaustion and closed-budget cleanup. Map/set source
operations are covered separately below; variant conversion and snapshot admission
remain outside this profile.

`tests/typed_map_set.cjs` covers source map/set construction and owned methods with
checked record keys and values. Saved execution verifies widening, persistent
replacement, duplicate set insertion, membership, extraction and Program-independent
child lifetime. Allocation injection covers construction and each operation. Wire
mutations reject an unapproved pure native call and wrong arity; permitted calls
with wrong collection kinds or wrong nominal results fail at runtime. Invalid source
key/value types and other native operations reject before emission. These operations
preserve structural values and cannot manufacture a nominal stamp or invoke a callback.
Native-name collision regressions require an explicit writer rejection for local
`map_get` and `map_has` declarations. Missing-key saved lookup retains its native trap.

`tests/typed_variants.cjs` covers declared generic enums, empty and multi-payload
constructors, immutable widening and exact-identity matching. Native assertions
check source/target identity, numeric sharing, payload extraction and retained
lifetime. Nested matches in arrays, arguments, subjects and arms return asserted
values after source deletion; allocation sweeps cover each fixture. Independent
wire mutations reject bad enum/variant indexes, arity, jump targets and v9 opcodes.
Native variant tests cover header quota, closed budgets and recursive Tree payloads
through arrays, including conversion-depth failure with unchanged charges/references.
Declared enum early-return arms now have a positive saved-execution regression;
ordinary v9 semantics and the default compiler are unchanged.

`tests/typed_core_enums.cjs` pins the writer's intrinsic Option/Result declarations
to the actual core library and exercises all four constructors, generic conversion,
nested matching, mixed/all-returning arms, and `<-` propagation with implicit or
explicit error returns. Native assertions check core metadata, unchanged numeric
representation, alias and payload lifetime, and isolation between loaded universes.
Each saved fixture is run with allocation-failure injection. Wrong payload/return
types, reserved core-name declarations and unsupported core methods reject. The
254/255 user-declaration boundary checks that both core declarations count towards
the existing 256-declaration limit.
An Error payload widening from Box[Nat] to Box[Int] checks the nested target identity;
an all-returning match in a call argument retains its explicit subset rejection.

Typed conditional execution now covers both branch outcomes, nested conditionals
and matches, mixed and all-returning branches, no-else and empty statements,
generic results and nominal widening. Saved artifacts run after source removal;
native result checks and allocation-failure sweeps exercise early return with an
already allocated argument on the stack. Wrong condition, branch and return types
remain rejected. The existing checker also rejects a match subject whose type is
only no-completion. These cases run in `tests/typed_core_enums.cjs`.

Typed operator coverage (`tests/typed_operators.cjs`) exercises exact arithmetic,
unary operators, comparisons, equality, inferred Range passage, all Boolean
short-circuit outcomes, skipped and evaluated assignments/returns, compound
assignment and generic local rebinding. Invalid types, immutable assignment and
shadowing remain rejected. The core-enum fixture also checks nominal assignment
widening with native schema assertions. Saved execution and allocation-failure
sweeps cover these cases; retained operator semantics are not redefined. Saved
mutations test invalid operator codes, jumps and runtime operand types. Native
mutations after decoding independently test verifier bounds in untaken branches.

Typed ordinary loop coverage (`tests/typed_loops.cjs`) exercises zero/multiple
iterations, reversed ranges, arrays, Bytes through native entry, generic items,
iterable evaluation once, repeated conditions, nested exits and returning bodies.
Combined outer-call and unfinished inner-operand cases expose missing cleanup for
break/continue; matches, arrays, calls and binary operands exercise offset and
stack propagation. Nominal array extraction preserves child identity. Independent
saved mutations reject invalid iterator targets and wrong iterator locals. Source
checks reject exits outside loops, immutable iteration variables and invalid
conditions/iterables.

Typed pattern-loop coverage (`tests/typed_pattern_loops.cjs`) exercises repeated
subjects, mismatch handlers once, handler bypass on break/return, Option/Result
and multi-variant/multi-payload declared enums. Subject and handler exits preserve
the enclosing loop scope; pending outer and inner operands make stack cleanup
observable. Generic and nominal payload tests retain exact schema and value
identity. Void-result ordinary matches and conditional pattern statements also
run as saved artifacts. Invalid handler exits, error binders and immutable payload
assignment are rejected. Native probes and allocation-failure sweeps accompany
the saved source-independent execution cases.

Typed interpolation coverage (`tests/typed_interpolation.cjs`) checks Nat, Int,
Dec, Rat, Bool and Str rendering, with Unit through native entry. Saved artifacts
exercise Unicode, repeated/adjacent placeholders, calls, matches, ordered mutation,
returns and loop exits with pending operands. Native probes assert results and
allocation-failure sweeps exercise assembly cleanup. Source and wire tests reject
NUL literal parts, while string operands preserve NUL values. Independent wire
mutations cover overlong text, invalid UTF-8, truncation and empty tables; native
mutations after decoding check zero/overflow counts and missing tables.

### Typed core method execution

`typed_core_methods.cjs` executes saved artifacts after source removal for the
callback-free owned core registry: Unicode text, UTF-8 bytes, array updates,
collection lengths and numeric projections. Native entry supplies Instant/Duration
values. Generic append/concat checks retain nominal aliases via the collection
probe; ordered operands and terminal children are covered. Invalid bounds,
encoding, parsing, projections and division retain runtime traps. Independent
wire edits check disallowed native calls, wrong arity and wrong operand kinds.
Compiler/native allowlists are pinned against the canonical registry. Successful
main paths run through allocation-failure sweeps. No worker transport acceptance
is implied by these opt-in saved-execution tests.

### Typed source core methods

`typed_core_source.cjs` compiles the actual core library with generic array and
Option/Result methods, Unicode string predicates, byte length and Duration
projections. It removes both source files before execution. Native probes check
nominal aliases and time arguments; allocation sweeps cover successful programs.
Tests distinguish user/core function names, transitive and recursive core calls,
unused callback pruning and reached-operation rejection. Core imports and invalid
bodies reject. The original enum-only writer remains covered by the existing
typed suite. This is explicit core input, not general module-loader acceptance.

### Typed scalar native helpers

Core-source cases cover byte slice boundaries, invalid ranges, ordered operands
and terminal exits. Native entry probes exercise Path inspection (including
non-UTF-8 display) and Duration arithmetic plus both ratio outcomes. Independent
wire edits check wrong operand kinds and continued exclusion of nominal-returning
helpers. Registry assertions pin all six helpers to pure scalar contracts.
Byte-slice main paths participate in allocation sweeps; Path/Duration native-entry
paths run in the native probe and sanitizer checks. No filesystem I/O is added.

### Typed native nominal results

`typed_native_results.cjs` verifies saved execution of the first four approved adapters,
with native-entry inputs covering both Result outcomes and Option alternatives.
The native probe asserts exact stamped error constructors, escaped result lifetime,
rejection of stamped/unexpected/wrong-payload raw values, and cached-index checks.
Independent, structurally valid metadata mutations cover foreign package identity,
swapped generic payload slots and incorrect concrete success/error types, alongside
name mutations. The writer is checked for discarded native results and reserved
name collisions. `typed-native-artifact` allocation sweeps include input creation,
verification, every success/error adapter branch and cleanup. V9 remains covered by
the existing native/bytecode regression suites.

`tests/typed_modules.cjs` covers loader-resolved typed module inputs: namespace
and selective imports, re-exports, generic records/methods, distinct same-named
nominals, native-spelling imported functions, imported core methods and supported
stdlib calls. Missing/cyclic/private imports and invalid unused bodies reject.
A test-only package-input adapter exercises two versions of the same package
and same module/type name; an independent wire reader checks exact manifest
metadata and cross-version calls reject. Unused unsupported functions are pruned;
reached ones reject. Repeated compilation is deterministic. Sources are removed
before native saved execution, checked Answer inspection and allocation sweeps.

`tests/typed_constructors.cjs` covers Unit literals, generic fields and Result
payloads, early Unit returns and loop exits, persistent empty Bytes, lexical current
paths, text/native Path construction, exact empty/NUL errors and non-UTF-8 native
round trips. Imported Duration factories exercise exact and fractional nanoseconds.
Wrong constructor argument types/arity reject. Every positive artifact runs after
source removal with checked Answer inspection and allocation-failure sweeps.
The native result probe checks both constructor adapters against all PathError
variants and rejects already-stamped results. Numeric assertions preserve the
existing representation-sensitive Nat/Int equality contract.

### Native composite snapshot prerequisite

`make snapshot-check` covers all 12 scalar kinds, logical arrays/maps/sets, checked
records/variants, physical sharing, exact known charges and one-byte-short rejection.
Escaped fields retain the full charge after root release; owned Bool/Unit copies
release normally. Hidden array suffixes are omitted. Snapshot lookup caches stay
absent while ordinary containers still cache. Cycles, unsupported resources, odd
map layouts, node/work limits and inconsistent schemas reject. A three-node graph
with 16000 repeated elements succeeds; 17000 exhausts the shared schema-work limit
during copying and restores payload/schema charges and source reference counts.
Fault injection checks 56 allocation sites across record, variant, map, Rat, Range
and Unit snapshots. `typed_snapshots.cjs` adds saved-program values and retained
members surviving Program teardown and release of external accounting-owner
ownership. The reservation keeps that owner and its workspace alive. Range endpoints and
rendering are preserved; its existing identity-sensitive equality is unchanged.
Native typed queue tests cover capacity and retained-payload bounds independently,
foreign schema owners, unchanged ticket identity after rejection, waiting receivers,
pending cancellation, close/drain, abort dispositions and already-received leases.
Fault injection exercises 25 queue creation/admission allocation sites in addition
to the 56 snapshot sites. Saved-program queue probes retain received members past
lease release, source/Program teardown and queue destruction. Native module,
ASan/UBSan and 2659 native allocation-failure cases pass. Bytecode validation passed
in 82 seconds (the historical 15-second advisory remains). Source adapter admission,
endpoint authority and sink acknowledgement remain outside this checkpoint.

### Native typed worker-service integration

Native service contracts cover mixed byte/typed configuration, task-bound grants,
wrong-mode and duplicate submission rejection, source endpoint refusal, a stopped
producer reconciled before another group receives, committed effects after token
expiry, exact committed/cancelled send outcomes, abort/discard draining and aliases
surviving service destruction. Schema/quota rejections compete with successful
wakes under a one-event ring, with exactly-once outcomes and no rejected payload
charge. Native readiness errors trap the waiting task; source Result semantics are
not enabled by this owner-facing API. The
allocation sweep covers 39 service setup/snapshot admission sites, including partial
construction cleanup and unchanged source references; the native fault total is
2698. These are native owner/lease contracts, not typed source completion coverage.

### Typed received-lease handler admission

Saved artifacts pass records, nested collections and scalar fields through a mixed
native service into verified single-parameter handlers, including generic helper
calls. The service and source value are destroyed before handler execution; a
returned field remains valid after group and Program teardown. Rejections cover
wrong parameter types, wrong arity, generic entries without type arguments, unverified programs,
foreign function pointers/artifact universes,
discarded/released leases and empty arrays with mismatched declared element types.
Deadline cancellation releases frame-held quota. Three saved-artifact allocation
sweeps each cover nine non-generic and five generic admission sites and reject each
admission failure without leaking references or consuming the first worker slot,
then retry and execute successfully. This is native owner dispatch; source async
completion is not enabled. Generic handlers additionally run with explicit closed
type arguments, rejecting missing, extra, wrong and foreign environments. Both
entry modes retain their checked frame environment independently of the caller
and run through allocation-failure/retry sweeps. An independent phantom type
argument loses its caller-owned handle before execution, and a generic deadline
case releases its caller-owned environment before cancellation.

Native modules, snapshot contracts, 2698 existing native allocation-failure cases,
the saved-handler sweeps and ASan/UBSan pass. Bytecode validation passed in 76
seconds with the historical 15-second advisory. Final bootstrap/full integration
and representative workload acceptance remain batch-end work.

### Native typed endpoint descriptors

Literal wire tests cover endpoint tag/target/arity, truncated sections and invalid
argument references. Native contracts cover exact and foreign schema identity,
unstamped endpoint rejection, closed budgets, retained metadata after owner release,
snapshot refusal and byte-source rejection before request registration. Service
contracts reject wrong payload types, byte queues, non-endpoint types and expired
invocations. Allocation sweeps cover metadata resolution and stamped value creation.
Executable typed profiles, compiler emission and async Result completions remain
separate acceptance work.

A full v10 Program verifies before an unused endpoint descriptor is added, then
rejects with verified_typed cleared. Native and sanitizer contracts pass, including
2703 allocation failures; bytecode validation passed in 75 seconds with its
historical 15-second advisory. Final bootstrap/full integration remains pending.

## HTML structure and source coverage (15 December 2026)

`tests/html_tree.sh` adds complete-tree acceptance to the existing HTML corpora.
Its twenty-two focused groups include a full node/provenance snapshot, deliberately
corrupted trees, generated sibling and nested trees, independent byte/node/depth
and numeric-scanner work limits, complete list/attribute and late-head trees,
truncated closing tags across five text modes, reference boundary matrices, NUL
recovery and exact unsupported-input locations. Both source and verified saved
v10 execution run the checks. The pinned upstream tree adapter selects sixteen of
112 original cases and rejects a deliberately changed expected tree. See the
[fixture scope](fixtures/html_tree/README.md) for exclusions and limitations.

`tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY` collects the focused
comment/document/structure/attribute/page/end-tag assertions using Panackelty's native inventory,
session and aggregate commands. It does not collect upstream corpus executions.
The six production HTML modules have an assertion-backed local measurement,
not coverage of the entire HTML suite: 68/69 functions and 1,285/1,352 branch
outcomes, with two unavailable lines. The unavailable function is the un-emitted
compiler-generated `$default$text_part$8` wrapper. Test modules and entity-generation tooling
are outside these production metrics. The published measured scope remains
unchanged because its existing disassembly session reports an observation gap;
see the [current measurement](../docs/roadmap/records/html-ordered-text-coverage.json)
and [earlier measurement record](../docs/roadmap/records/html-coverage-depth.md).
All existing coverage sessions and integrity gates are retained.

### Paragraph and list recovery

RM#191 / GI#789 adds 23 end-tag groups, including ordinary-descendant closure,
new-item special-element boundaries, nested list scope, stray paragraph insertion,
source provenance, diagnostic caps/order, exact work/node bounds and synthetic
depth/output limits with strict precedence. The retained tree corpus now selects
18 cases and explicitly excludes 94; its mutated oracle must still fail.
The [delivery record](../docs/roadmap/records/html-paragraph-list-recovery.md)
links fresh six-module native evidence: 261 assertions, 68/69 functions (one
un-emitted generated wrapper), 1,319/1,388 branch outcomes and 3,320/3,340 lines
(18 zero, two unavailable). This focused collection is separate from published
overall coverage and does not close GI#833. Deep-scope profiles additionally
verify complete parent/text outcomes outside the timer in source and saved v10.

### Body-ending and admitted ordinary-end recovery

RM#191 / GI#789 adds retained body/html stacks, trailing-mode text/reference/comment
checks, repeated diagnostic ordering, ordinary special barriers and the reviewed
AfterHead rejection. All 37 end groups pass in source and saved v10. Three script
corpus cases move from explicit unsupported to asserted recovery: 22 accepted,
18 inapplicable; the wrong oracle still fails exactly once. The new saved-page
fixture extracts two links across a misplaced body ending.
[Focused evidence](../docs/roadmap/records/html-body-end-coverage.json) records
275 native assertions, 71/72 functions (one unavailable generated wrapper),
1,375/1,448 branch outcomes and 3,337/3,359 lines (20 zero, two unavailable).
This does not change published whole-project coverage or close GI#833. Source and
saved-bytecode depth controls agree on all 27 new samples through depth 128.

### Heading and definition-list recovery

RM#191 / GI#789 extends the end-tag matrix to 52 groups, including every heading
pair, dd/dt transitions, different start/end barriers, cross-family implied
endings, strict/capped diagnostics and exact work/node limits. The pinned tree
corpus now selects 20 of 112 cases; its two added heading cases retain the
upstream complete-tree oracle. The glossary example checks links after heading
recovery and omitted definition endings. Source/saved family depth controls agree
on all 27 samples through depth 128.
[Focused evidence](../docs/roadmap/records/html-heading-definition-coverage.json)
records 290 native assertions, 73/74 functions (one unavailable generated wrapper),
1,399/1,472 branch outcomes and 3,345/3,367 lines (20 zero, two unavailable).
This focused collection does not update published whole-project coverage or
close GI#833.

### Ordinary inline elements and dialog search recovery

RM#191 / GI#789 expands the end-tag suite to 60 groups. Five generated groups
cover all twenty ordinary-inline names, attributes/text, nesting, recovery,
strict/capped diagnostics, resource bounds and explicit unsupported contexts.
Three dialog regressions distinguish special search barriers from container
start/end rules. Existing paragraph and structural dialog matrices remain.
The trip-notes fixture checks complete extraction through nested inline nodes.
Family depth controls now include abbr/time/progress alongside headings and
definitions, for 54 samples through depth 128.
[Focused evidence](../docs/roadmap/records/html-inline-coverage.json) records
298 native assertions, 75/76 functions (one unavailable generated wrapper),
1,448/1,520 branch outcomes and 3,364/3,385 lines (19 zero, two unavailable).
This collection does not update published coverage or close GI#833.

### Extraction tree-order correction checkpoint

The structural suite adds non-contiguous late-content trees with complete-tree
and complete-extraction expectations, exact/lower extraction budgets, a wide
fallback case that must reject a small linear work allowance, invalid parent and
depth metadata, and empty extraction. The example corpus adds `tree-order.html`
with a complete transcript. There are 25 structural groups and 301 native HTML
assertions; final acceptance evidence is recorded in the
[checkpoint](../docs/roadmap/records/html-extraction-tree-order.md).

### Ordered topology storage candidate

Six additional groups cover persistent slot snapshots, both sides of 32/1,024
capacity boundaries, exact/one-short work budgets with independent totals,
invalid lookup paths and logical allocation limits. `tests/html_topology.sh`
checks source/verified saved-bytecode parity, complete benchmark-result oracles,
mutated checksums and invalid counts. The HTML native entry now has 307 assertions.
The [seven-module report](../docs/roadmap/records/html-topology-coverage.json) records
84/85 functions (one unavailable), 1,531/1,613 branches and 3,480/3,503 lines
(21 zero, two unavailable). This remains separate from published measured scope.
The ten existing HTML suites reuse the unchanged `2d5fe0b3` evidence; the new
storage candidate is not imported by existing parser production code.

The HTML body-element suite adds ten groups for media/fallback containers,
menu/dir scope, ruby annotations, implied closures, parent contexts and resource
limits. Pinned tree coverage selects 68/112 cases, with 44 exclusions. Complete
extraction includes `body-families.html`; the source/saved runner and focused
native registration include the new groups. See the [delivery record](../docs/roadmap/records/html-body-element-recovery.md).

The generic-element/text-mode batch adds seven groups for arbitrary HTML names,
ordinary recovery, inert raw text, persistent plaintext, special-family gates,
positions and resource bounds. Pinned coverage now selects 70/112 trees and
14 text cases (ten inapplicable initial states). Complete extraction includes
`generic-text.html`; the focused native registration totals 386 assertions.
See the [delivery record](../docs/roadmap/records/html-generic-elements-text-modes.md).

Head/document and special-tag recovery adds ten groups for early-end insertion
modes, metadata and aliases, ignored special tags, diagnostic ordering, retained
head provenance and exact resource limits. Existing negative early-end matrices
now assert recovery under permissive/strict/capped policies. Pinned trees select
89/112 cases, with 23 exclusions; the focused native registration totals 396
assertions. Complete extraction includes `head-recovery.html`. See the
[delivery record](../docs/roadmap/records/html-head-special-tag-recovery.md).

Wrapper/solidus recovery adds ten groups and brings native registration to 406
assertions. Tests cover duplicate wrapper phases, stable identities, first-value
retention, active formatting/topology, table delegation, ignored flags and
post-tree diagnostics. Independent work accounting compares early/late matches
across 128 attributes; node and retained-output boundaries are asserted directly.
Pinned trees select 90/112 cases. The attribute matrix accepts 270 cases, with
20 explicit unsupported and 1,316 exclusions; complete extraction adds
`wrapper-recovery.html`. See the [delivery record](../docs/roadmap/records/html-wrapper-attribute-recovery.md).

HTML doctype recovery adds nine focused groups and a separate adapter for 824
pinned doctype inputs: 772 supported and 52 explicit input-character exclusions.
The focused registration becomes 415 assertions. Tests cover literal optional
identifiers, recovery/EOF states, current document-mode boundaries, strict/capped
diagnostics, table placement, provenance and independent resource boundaries.
Source/saved execution, an extraction fixture and a one-case wrong oracle are
registered through `tests/html_document.sh`. See the [doctype record](../docs/roadmap/records/html-doctype-recovery.md).

HTML noscript adds eleven focused groups (426 total native registrations), all
18 pinned scripting-disabled document trees, a wrong-tree sensitivity control and
a complete fallback-link extraction fixture. Focused assertions cover both
policies, head fallback, body reconstruction/scope, table continuation, raw-text
end diagnostics, original positions and independent resource bounds. Existing
options constructors explicitly select scripting disabled. See the [noscript
record](../docs/roadmap/records/html-noscript-recovery.md).

Processing instructions add eleven focused groups (437 native assertions in the
HTML collection), 122 pinned WPT trees and two explicit template exclusions.
Tests cover inert distinct nodes, malformed target/comment recovery, EOF discard,
document/table placement, raw text, extraction, strict/capped diagnostics,
positions, character boundaries and combined transient/retained output limits.
The complete example adds instruction-containing saved-page extraction. See the
[delivery record](../docs/roadmap/records/html-processing-instructions.md).

## Embedded SVG and MathML

Foreign content adds 15 focused groups, bringing the native HTML collection to
452 assertions. Namespace metadata, adjusted names/attributes, HTML integration,
CDATA, start/end recovery, NUL handling, inert content, extraction and exact
resource limits are covered. Invalid namespace declarations are checked in strict
and permissive modes, with diagnostic caps, tokenizer ordering and exact/work-minus-one
budgets. Three pinned upstream files add 66 complete trees and two checked frameset
exclusions. The saved-page mixed-namespace fixture checks complete extraction output.
See the [delivery record](../docs/roadmap/records/html-foreign-content.md) for final
validation and remaining scope; these checks do not establish general conformance.

### HTML template contents

The template batch registers 13 focused groups and 465 native HTML assertions.
It covers owned content fragments, nested/form/formatting isolation, table modes,
column whitespace, EOF recovery, strict diagnostic precedence, namespaces and
page extraction before and after foster/adoption reordering. Exact work, node,
depth, output and attribute limits have one-under failure controls.

The unchanged pinned template fixture contributes 110 complete tree comparisons;
one frameset gate and one fragment case are not counted as passing trees. The
processing-instruction corpus now includes all 124 trees. The saved-page fixture
checks the complete visible title/link output despite nested hidden contents.
Source and verified saved-v10 execution, wrong-oracle controls and the retained
HTML suites are integration gates. See the
[delivery record](../docs/roadmap/records/html-template-content.md) for evidence.

### HTML validation compilation reuse

The 16 HTML suite launchers retain their complete assertion and invocation sets
while enabling fresh private compilation caches. `tests/html_check.mk` runs each
parent suite once in a parallel focused cycle, including native coverage. The
runner contract checks unique groups, failure propagation, output isolation and
paths containing spaces. Source/import mutations and wrong-oracle executions
remain in the existing suites; only compilation work may be reused. See the
[validation record](../docs/roadmap/records/html-validation-reuse.md).

## Frameset documents

Twelve focused groups in `tests/html_framesets.panack` cover nested framesets,
void frames, inert fallback, implied-body replacement and its disqualifiers,
trailing placement/reconstruction, extraction, strict recovery and diagnostics,
foreign NUL provenance, per-scalar source offsets and cumulative allocation
bounds. The native HTML collection registers 477 assertions.

`tests/html_framesets.sh` verifies all pinned fixture hashes and checks 82 full
trees in source and verified saved v10, including deliberately wrong oracles.
The existing foreign and template corpora expand to 68 and 111 trees respectively.
The complete extraction example adds `framesets.html`. The combined HTML runner
includes this suite through its document parent; it must not be invoked again
as a separate final-cycle dependency. These are bounded component checks, not
whole-project or full HTML conformance acceptance. See the
[delivery record](../docs/roadmap/records/html-frameset-documents.md).

## Context-aware HTML fragments

Fifteen focused groups cover ordinary and text contexts, tables and foster
fallback, templates/form pointers, SVG/MathML integration, scripting policy,
source offsets, strict recovery and cumulative resource boundaries. Exact and
one-short output/attribute checks include non-empty UTF-8 context attributes.
The native collection now contains 492 assertions.

The fragment adapter compares 148 complete pinned trees: all 81 innerHTML cases,
all 66 foreign fragment cases and template case 109. Source and verified saved
v10 execution must agree; a changed expected tree must fail in both modes.
The complete fragment extraction example covers a row snippet, invalid context,
invalid UTF-8, missing input and usage errors. The document launcher owns the
fragment suite, so the combined runner executes each of its 18 suites once.
See the [delivery record](../docs/roadmap/records/html-context-fragments.md).

## HTML input-character recovery

Eleven focused groups add all control/noncharacter scalar ranges, context matrices,
UTF-8/CRLF spans, caps, strict precedence, table lookahead, comment ownership,
discarded tokens and exact/one-short work limits. Complete trees exercise NUL in
head, initial, pre, table, frameset and after-body modes. Existing text/noscript
and instruction tests now assert recovery rather than `Unsupported`.

Pinned attribute acceptance expands from 270 to 290 cases and doctype acceptance
from 772 to 824, with zero input-character exclusions in either selected corpus.
The original outputs, diagnostics, strict modes, cap checks and negative controls
are retained. The new extraction fixture checks literal recovery in source and
saved v10. The combined cycle has 19 HTML suites and 503 native assertions.
See the [record](../docs/roadmap/records/html-input-character-recovery.md).

## Literal HTML selector identifiers

Seventeen groups add 44 ported WPT serialization cases, independent Unicode
boundary and numeric-decoding expectations, 784 generated round trips, delimiter
isolation, malformed escapes, byte offsets, composition/prefix edges and exact
work/storage limits. The focused collection now has 556 assertions. Source and
saved-bytecode acceptance cover the complete dynamic-ID example and error paths;
a deliberately wrong serialization oracle must fail. The pinned source, explicit
deviations and licence are in `tests/fixtures/html_identifiers`.

## Public HTML handles

Seventeen assertion groups cover retained opaque values, equality, navigation,
templates, namespaces, recovered order, diagnostics, independent query limits and
exact/one-short construction budgets. The native HTML collection now has 539
assertions. Source and verified saved-bytecode acceptance also reject external
field access/construction and exercise complete product extraction/error paths.
Native allocation tests prove shared trees, last-handle release, detached strings
and bounded snapshot reservation cleanup. See the
[delivery record](../docs/roadmap/records/html-public-handles.md).

## HTML navigation and selectors

The focused query suite adds 19 groups covering the documented selector subset,
ordered deduplication, descendant backtracking, bounded scopes, template isolation,
Unicode/namespace/case rules, literal tag lookup, text/sibling navigation, exact
resource boundaries and caller-edited tree rejection. Noncontiguous creation-order
fragment and late-head cases verify original result indices and tree order.
The saved-page query example checks output and errors in source and verified
saved v10. Registration brings the focused session to 522 native assertions
across 20 HTML suites. Review and final validation evidence is recorded in the
[navigation record](../docs/roadmap/records/html-navigation-selectors.md).

## Crawl redirect policy

The focused `tests/crawl_batch.sh` gate covers explicit refusal and same-origin
GET redirects, status handling, relative targets and final-URL discovery,
requested/final provenance, case-insensitive and ambiguous Location headers,
cycles, hop/policy bounds, processing-key separation, and independent admission
of original and final URLs. A successful delayed-chain control plus final-endpoint
arrival counts make the chain deadline check sensitive to per-hop timeout renewal.
Oversized intermediate headers/body and deadline cancellation leave their next
destination untouched. Source and verified saved bytecode execute the same
assertions and a moved catalogue with relative product links. Existing native
lifecycle and descriptor-balance probes remain in the gate. This is focused crawl
acceptance, not whole-project or comparative scraping acceptance.

## Robots policy and shared pacing

The crawl gate adds pure rules tests for merged exact agents and wildcard
fallback, empty groups, invalid agent lines, long nonmatching agents, path
specificity, escaped reserved/Unicode octets, wildcards and end anchors. A
near-limit Unicode unknown record runs under a worker deadline, and a 4,096-rule
prepared policy crosses both registry and page snapshots.

Real HTTP tests check User-Agent receipt and injection rejection, five robots
redirects across authorities, missing versus unavailable files, preparation
spacing deadlines, denied initial/redirect targets, concurrent same-origin
spacing and cancellation of a waiting page. Native gate tests cover independent
origins, conflicting intervals, capacity, outside-run rejection and closure before
ordinary/routed finalisation. Bytecode mutations change pacing argument/result
types, arity and opcode. Normal and sanitizer lifecycle/descriptor checks execute
the same owned scheduler. These are focused programme checks, not comparative
scraper acceptance or complete robots/parser conformance.

## Bounded crawl GET retries

The crawl batch adds real HTTP recovery/exhaustion and non-retryable status cases,
retry-policy identity and validation, whole-chain counts across redirects,
Retry-After limits/invalid/duplicate/date cases, robots and pacing composition,
and cancellation during backoff. Source and verified bytecode exercise the same
assertions. The focused gate passed, including real connection failure, exact backoff/cap,
cumulative-deadline, oversized-response and negative compiler cases. See the [delivery record](../docs/roadmap/records/crawl-retry-handling.md).

## Explicit crawl origin scope

The focused crawl gate adds canonical allowlists, origin limits, submission and
fetch exclusion, destination robots/identity/pacing, cross-origin retry and cycle
checks, and multi-origin catalogue extraction. The final gate passed, including
64-origin admission under the native key limit, exact excluded-discovery counts
in source/saved catalogue runs, existing native lifecycle checks and negative
compilation cases. See the [scope record](../docs/roadmap/records/crawl-scope-policy.md).

## Runtime acquisition and release discovery

The toolchain policy runner covers semantic version ordering and bounded release
metadata validation. `tests/toolchains.sh` retains the installed selection,
rollback and integrity cases and adds automatic application runtime preparation,
offline runtime hit/miss, runtime-specific stdlib compilation, pinned invocation,
channel selection, unsupported newest release refusal, pagination, malformed later
pages, rate limits and no-network invalid arguments. These are controlled complete
build fixtures, not evidence of two published compatible release versions.

## Typed HTTP services and bounded POST

`tests/typed_http.sh`, invoked by the HTTP package gate, runs independent gateway
and greeting services in source and saved modes. It checks exact Unicode replies,
malformed and incompatible requests/responses, unknown versions/fields, duplicate
keys, UTF-8 and field-byte bounds, media-type errors, upstream status/connection
failures, explicit process reaping and closed listeners. Pure contract probes run
in source and saved modes. A newly generated HTTP project is packed, relocated,
compiled and exercised through a real request.

The diagnostic client's new POST operations are covered by empty and binary echo,
header-injection rejection, request-body and response-body limits, invalid options
and existing GET dispatch. Targeted diagnostic GET framing, truncated response and
oversized response fixtures retain source/saved evidence. No compiler/runtime
semantic change or whole-release acceptance is claimed. See the
[delivery record](../docs/roadmap/records/typed-http-exchange.md).

## Alpha.17 language guides

`tests/language_guides.sh`, registered in the async standard-library gate, extracts
four complete programs from the ergonomics guide and compares their exact output
in source and verified saved-bytecode modes. It covers Result propagation and
recovery, lazy defaults, conditional/pattern loops, record construction/update/
destructuring, named/default/direct calls, early exits, local updates, multiline
text and expression interpolation. A local crawl consumer compiles and runs the
concurrency guide's configuration fragment in both modes. Existing unchanged
HTTP/crawl lifecycle and temporary-note evidence remains the behavioural basis;
see the [guide delivery record](../docs/roadmap/records/alpha17-language-guides.md).

## macOS release delivery

`tests/release_delivery.sh` exercises the actual eleven-file asset verifier and
workflow prerequisite block, including missing/changed packages, source and input
provenance, notarisation evidence, redirected checksums, symlinks and extra assets.
A disposable signing-adapter fixture checks success and import/identity/notary/
build failures, original keychain restoration and credential cleanup. Apple
commands are stubbed; real signing and clean-Mac acceptance remain separate.
Workflow and publication fixtures retain exact-source and annotated-tag gates.

## Site-audit application (GI#310 A1)

`site_audit.sh` exercises the public application against a local Panackelty HTTP
fixture. Source and saved runs compare exact reports with a Panackelty JSON
oracle; serial/concurrent bytes agree and a server rendezvous proves overlap.
The matrix covers missing/blank metadata, recovered HTML, bad UTF-8, HTTP failure,
redirects, robots denial, duplicates, exclusions, invalid links, capacity and
link caps, command validation, setup failure and installed named dispatch.
Budget acceptance covers exact 1024-byte success/1023-byte rejection, the 1 MiB
body ceiling, UTF-8 HTML above the old 64 KiB default, headers above 8 KiB,
slow fetch success and configured timeout, page/scheduler deadlines retaining
partial results, and the separate robots preparation timeout. Invalid and duplicate
budget flags must fail before page or robots requests. Source, saved bytecode and
relocated installed dispatch exercise the options.
Linux additionally checks failed output using `/dev/full`. This is application
acceptance, not a repetition of parser/crawler conformance or full validation.

## Practical I/O examples

`sh tests/practical_io_examples.sh` checks B3 source/saved input reports,
confinement, environment/argument failures, create-only publication and cleanup,
retained resource examples and migrated public HTML contracts.
`tests/html_example_contracts.sh` is shared by this focused gate and the existing
HTML suites; internal parser/corpus assertions remain in those suites.
The dedicated `practical_io_examples` profile selects Linux/macOS only.

## Configured developer tasks

The developer worker-build follow-up adds exact ledger batch reports with
independent expected JSON, discrepant-account preservation, configured/default
build timeouts, source/saved child cleanup and CLI option boundaries to
`tests/developer_workers.sh`. The lifecycle suite retains cancellation and scope
deadlines with an explicit short timeout. The `application=worker-build` hosted
profile runs those checks and retained serial behaviour without benchmarks or
unrelated application suites. See the [evidence record](../docs/roadmap/records/idiomatic-worker-workload.md).

`sh tests/developer_tasks.sh` checks strict JSON configuration, source/saved named
task execution, a 20-file build sequence, launch inputs, failure stop, timeout
cleanup, packed relocation and installed use. `sh tests/developer_tools.sh`
retains the existing discovery/build/process boundary cases. The opt-in
`developer_tasks` profile runs these focused gates on Linux/macOS and reuses
compilation artifacts/cache; it does not invoke full verification.

The task checks also cover the 60-second default, task inheritance and step
overrides, 1–3600 bounds and malformed timeout values. A child runs beyond the old
five-second ceiling; a short inherited timeout stops and reaps its child in source
and saved execution. The actual ledger project workflow checks, compiles, runs
its balanced sample and packs an archive in a temporary copy. A source error
stops later compilation and packaging. No full verification is part of that task.

## Stateful work queue

`sh tests/work_queue.sh` checks the A4 model and strict JSON contract, source/saved
HTTP service/client operation, concurrent unique IDs and capacity, idempotent
completion, malformed requests and peers, listener shutdown/restart, and installed
named dispatch after distribution relocation. A worst-case escaped-title list
exceeds 64 KiB and exercises bounded client decoding and chunked console output.
The exclusive `work_queue` manual profile runs this focused gate on Linux/macOS.
No compiler, HTTP runtime or general worker implementation changes are involved.

## Exact ledger reconciler

`sh tests/ledger.sh` checks A5's strict schema/domain rules, exact arithmetic and
checkpoint semantics, independent source/saved text and JSON reports, input and
transaction bounds, output failure and packed installed use after relocation.
A 1024-entry fixture exercises both report formats and console chunking. The
exclusive manual `ledger` profile runs on Linux/macOS; Linux additionally checks
`/dev/full`. No full compiler/runtime verification is required for this isolated
application; unchanged JSON, filesystem and installer evidence is reused.

## File inventory and change reporting

`sh tests/inventory.sh` covers strict snapshot/version/policy validation, sorted
merge reports, same-size changes, binary/Unicode paths, exclusion and link policy,
bounded traversal, stale-size failures and digest release, create-only staging,
multi-chunk input/output, source/saved execution and installed relocation. Its
manual `inventory` profile isolates Linux/macOS acceptance. This is focused
application evidence, not whole-project or non-alpha acceptance.

## Catalogue collection

The focused `tests/catalogue_collector.sh` gate checks strict domain/command rules,
independent product/CSV expectations, category-specific processing identity,
pagination/redirect resolution, exact prices, source/saved serial/concurrent parity,
actual request overlap, partial findings, scope/robots policy, bounds, output
failure and installed relocation. Shared A1 preparation retains packing/link
checks. The isolated hosted `application=catalogue` profile runs Linux/macOS.

Public workers: `tests/public_worker_source.cjs` exercises the ordinary candidate
source runner and source-free saved bytecode, supervision, cancellation, captures,
dynamic admission and transfer/diagnostic limits. The focused worker route also
mutates saved scoped-operation contracts and injects allocation failures through
public scope execution. Native lifecycle and existing v10 worker adapter checks
remain included. This is focused development evidence, not full PW1 acceptance
or whole-project verification.

## Public nested worker integration

`tests/public_worker_nested.cjs` adds 21 public source/saved-bytecode cases for
nested continuations, aggregate capacity errors, ancestor endpoint borrowing,
channel-message direction, cancellation isolation, stale aliases, inherited
transfer limits and child retirement. It exercises the complete nested pipeline
with zero, six and 256 inputs. Allocation sweeps cover nested completion and a
borrowed send cancelled while blocked. `tests/worker_pool.sh` retains the 68 prior
public cases, 22 streaming cases and native owner/channel/snapshot checks, and
adds the new fixtures plus bounded nested timing/lifetime observations. The
worker-foundation route includes the new public fixtures too. No full validation
or browser acceptance is claimed by these native results.

## PW4 process/timer worker integration

`tests/public_worker_host.cjs` checks source and source-deleted saved bytecode for
handshaken process overlap, nested cancellation with an unrelated live peer,
failed-command recovery, process/timer deadlines, launch errors and inherited
environments. It also replays the complete `process_workers` example and embedded
callback refusal before body execution. Native process allocation sweeps now
include task admission, lazy producer-ledger creation, cancellation and owner
destruction. The focused worker-host route retains task/scope/nested lifecycle
and public nested source cases. Filesystem/console worker grants and matching
browser capability acceptance are not claimed by these checks.

PW4 filesystem/console acceptance extends `public_worker_host.cjs` to nine
source/saved cases. Native tests retain blocked-read and blocked-write ownership,
independent-owner progress, input cancellation/redelivery, deferred stage cleanup,
failed cleanup and allocation sweeps. The worker-host route runs those adapter
contracts plus retained nested/channel cases. The matching browser candidate
checks scoped captured output and filesystem/input/process/timer refusals through
source, source-free artifacts and Chromium/Firefox/WebKit. No execution-coverage
percentage or worker-performance acceptance is inferred from these checks.

### PW5 developer-tool worker build

`sh tests/developer_workers.sh` checks the complete development application from
source and verified saved bytecode. Child handshakes prove 1/2/4-worker execution
and active bounds. Empty input, partial failure, preservation of failed output,
missing executables, invalid counts, producer cancellation and incremental
limit failure are covered. The focused `developer_tasks` Linux/macOS profile
runs it beside the retained serial and installed configured-task checks. It does
not establish performance or release acceptance.

PW5 completion adds `node tests/developer_worker_lifecycle.cjs`: actual application
source/saved cancellation and inherited deadlines, child-reap acknowledgement,
continued enclosing use, per-file timeout, preserved partial output, 64 KiB inputs,
near-limit Unicode diagnostics and collector failure with a live sibling.
`node tests/developer_worker_benchmark.cjs` records bounded first/repeated saved
serial/1/2/4 observations while checking identical outputs; it asserts no speed
threshold. Both run in the focused developer-tasks profile.

PW6 handler forwarding uses `tests/public_worker_callbacks.cjs` for nine native
source/saved cases: generic named/immutable/nested callbacks, typed failures,
State/capture-limit refusals, unchanged callable-channel refusal, ancestor endpoint
borrowing and forbidden ancestor Scope capture. `snapshot-check` adds callable
capture copying, cycle/identity/depth negatives and allocation-failure rollback.
The focused worker-host route retains nested/host/owner checks alongside these.

PW6 completion acceptance uses `tests/worker_acceptance.sh`: two complete generality
programs, injected stage-failure shutdown, relocated installed scope/process/map/
request-reply/two-stage source and saved replay, and a bounded serial/W1/W4 map
measurement. The focused `worker-acceptance` route runs on Linux and macOS, reusing
#1051 compiler/runtime evidence. Matching browser #28 exercises map and forwarded
captures in WASI source/saved replay and Chromium/Firefox/WebKit Stop/restart.
See the [PW6 ledger](../docs/roadmap/records/public-worker-pw6-acceptance.md) for the
seven-scenario evidence and outstanding owner performance acceptance.
