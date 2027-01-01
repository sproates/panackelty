# B1: example catalogue and coverage assessment

Historical B1 baseline. For reconciled teaching coverage after B2, B3 and A1–A6,
use the [current ledger](idiomatic-coverage-current.md). The missing-work rows below
record what was known at B1, not today's backlog.

31 December 2026. GI#310 delivery batch B1, following the
[programme](idiomatic-panackelty-programme.md) and [starting inventory](idiomatic-panackelty-inventory.md).
The [task catalogue](../../guides/EXAMPLES.md) is the user-facing result.

Later delivery: the [first B3 batch](idiomatic-b3-practical-io.md) resolves GAP-003
for the three historical HTML templates and supplies practical I/O/resource lessons.
The assessment below remains the B1 baseline.

## Baseline and scope

Assessment starts at next `3c281f34`; the accepted programme from main PR #1012
is carried into this branch without unrelated main workflow changes. Example
sources, stdlib, HTTP/HTML/crawl packages and compiler seed match tag
`v0.1.0-alpha.20`. No example, manifest, compiler or runtime source changes in B1.
The local checks use the checkout launcher and VM on macOS arm64, bytecode v10.
This is not a fresh installed-toolchain or Linux acceptance claim.

The catalogue connects tasks, language concepts, public references and canonical
source. It separates small recipes, complete projects, compatibility APIs and
three historical HTML examples with internal imports. Entry guidance now uses
alpha.20 as a checked baseline rather than telling readers to obtain alpha.13–16
development builds. Historical release introductions and migration guides are
retained where they describe history. Internal worker endpoints are not a public
worker creation facility. JSON encoding and async process/sleep are credited.

The original 81-file inventory remains a source snapshot, not 81 completed lessons.
B1 does not mark all 24 strands accepted. The reviewed cross-section below is
usable; gaps and unassessed boundaries remain visible. Performance is unchanged:
only documentation and its CI selection change, not executable examples.

## Public surface and teaching checklist

Each row identifies the source/reference authority, the operations or language
contracts to teach, and the next missing unit. “Checked” means this batch executed
the named source/saved consumer; “inspected” means source/document review only.
An operation appearing in a large application does not establish a complete
small lesson. This is a family and operation checklist, not an exhaustive claim
that every exported symbol or owned method has an accepted example. B2/B3 must
split remaining groups into individual assessed units as they deliver them.

| Strand | Public surface / operation checklist | Canonical teaching evidence and remaining work |
| --- | --- | --- |
| I01 Numbers | [Numeric contracts](../../reference/SPEC.md): Nat/Int/Dec/Rat/Unit, exact division, conversions; [format](../../reference/decimal-formatting.md): `decimal`, precision and rounding | `decimal` inspected: arithmetic only. Add conversion failures, exact fractions and rounding ties; formatting inside State HTTP is checked but not a standalone lesson |
| I02 Text | [Core methods](../../../src/stdlib/core.panack) and [spec](../../reference/SPEC.md): scalar indexing/slicing, `len`, prefix/suffix, interpolation expressions | `strings` checked; `text_preview` inspected. Empty/index bounds, expression interpolation and grapheme limitations need explicit lessons |
| I03 Bytes | [Bytes](../../../src/stdlib/bytes.panack), [UTF-8](../../../src/stdlib/encoding/utf8.panack): `encode_utf8`, `length`/`len`, byte access, checked `decode` | `collections_and_bytes` and `decode_message` checked, including incomplete UTF-8; chunk-split handling and decode error detail remain |
| I04 Collections | [Spec](../../reference/SPEC.md): Array `append`, `map`, `reduce`, `sort_by`, `first`; Map `has`/`get`/`put`; Set `has`/`add` | `collections_and_bytes` checked: persistence, missing key, empty default, sorting; vote/dedup recipes inspected. Add realistic aggregation and stable equal-key ordering |
| I05 Control flow | [Ergonomics](../../guides/LANGUAGE_ERGONOMICS.md): ranges, `return`, `break`, `continue`, scoped pattern binding | Loop/range assets inspected; dedicated early-exit and pattern-fallthrough tasks remain |
| I06 Functions/methods | [Spec](../../reference/SPEC.md): generic calls, type-owned receivers, inference, defaults, named arguments | `generic_functions`, `owned_methods`, `generic_methods` inspected. Add named/default argument composition and inference boundaries |
| I07 Callables | [Callables/State](../../guides/CALLABLES_AND_STATE.md): pure/ordinary/async functions, `.call`, captures, callback lifetime | State closure and contextual applications checked. Small pure versus effectful callback lesson still needed |
| I08 Data/abstraction | [Spec](../../reference/SPEC.md): records, contextual literals, field shorthand/destructuring, enums, opaque boundaries | `validated_dispatch` checked; namespace facade inspected. Opaque type consumer and exhaustive variant evolution need focused lessons |
| I09 Option | [Core methods](../../../src/stdlib/core.panack), [ergonomics](../../guides/LANGUAGE_ERGONOMICS.md): `Some`/`None`, `value_or`, `??`, pattern branch | `option_result` and empty `first().value_or` checked. Defaulting/invalid-input composition exists in guide; extract a discoverable canonical standalone unit |
| I10 Result | [Ergonomics](../../guides/LANGUAGE_ERGONOMICS.md): `Ok`/`Error`, `<-`, bare propagation, `or`, error conversion | Matching and async note checked, including all explicit cleanup paths. Add a small non-I/O recovery/defaulting comparison |
| I11 Validation | [Validation](../../../src/stdlib/validation.panack), [guide](../../guides/VALIDATED_DOMAIN_TYPES.md): `validate`, failures, `render`, multiple rules and field relationships | `validated_dispatch` checked for valid input, empty label and reversed window. Other policies inspected; larger multi-rule recovery lesson remains |
| I12 Modules/projects | [Projects](../../guides/PROJECTS.md): imports, aliases, exports, preparation, dependencies | Namespace sources inspected; developer-tools packing and relocated execution checked. New-project/dependency tutorial still needs task replay |
| I13 CLI/console/env | [Module map](../../reference/STANDARD_LIBRARY.md): `arguments`, `exit`, console `read`/writes, `environment.get` | Developer-tools usage/failure exits checked; console source inspected. Missing/empty env, chunked stdin and failed output need dedicated tasks |
| I14 Files/paths | [Path](../../../src/stdlib/path.panack), [filesystem](../../../src/stdlib/filesystem.panack): constructors, `join`/`to_text`, metadata/list/read/write/temp/remove, `read_chunk`, `write_atomic`, overlap | Developer traversal and note checked. Explicit lexical versus identity lesson, confined reads and non-UTF-8 paths remain |
| I15 Resources | [Resource guide](../../guides/ASYNC_RESOURCES.md), [staging](../../../src/stdlib/filesystem/staging.panack): create/write/publish/discard; acquire/use/release | Temporary-note failure matrix checked; publication inspected. Staging failure and interrupted publication need a small user task |
| I16 Processes | [Process](../../../src/stdlib/process/async.panack): `Command`, environment, `run`, termination, streams, bounds | Developer-tools source/saved failure and relocation suite checked. Dedicated async stdin/output/error tutorial remains |
| I17 Time/async | [Time](../../../src/stdlib/time/async.panack): `now`, `sleep`, duration factories, `difference`, deadline/effect contracts | State HTTP timing checked; standalone timing inspected. Immediate versus suspending operation and deadline exercise remain |
| I18 State/concurrency | [Concurrency](../../guides/CONCURRENCY.md): `state.create`/`read`/`update`, snapshots, ownership and cancellation | Both State HTTP forms and concurrent catalogue checked. Public worker design remains GAP-001, separate GI#1013; no source-created worker claim |
| I19 HTTP/TCP | [Client](../../reference/http-client.md), [URL](../../reference/http-url.md), [module map](../../reference/STANDARD_LIBRARY.md): bounded fetch, URL resolution, status/transport distinction, stream completion | Catalogue source success/failure checked; diagnostic client and TCP inspected. Dedicated TLS/status/stream-boundary teaching remains |
| I20 Services | [Server](../../reference/http-server.md): routes/context, writer, listener lifecycle, typed contracts | State services checked; typed HTTP inspected. A4 work queue still proposed, not delivered by these demos |
| I21 JSON | [JSON](../../reference/json.md): `parse`, `encode`, options, `Value`/`Member`, error kinds, exact numbers, duplicate keys | Catalogue JSON Lines checked; typed HTTP conversion inspected. Small round-trip, malformed/duplicate/budget/NonFiniteDecimal examples still missing |
| I22 HTML/crawl | [HTML](../../reference/html.md), [crawl](../../reference/crawl.md), [policy](../../reference/crawl-policy.md), [report](../../reference/crawl-report.md): parse/select/select_first/identifier, text/traversal, routes/context, policies and reports | Catalogue acceptance checked. Public product/section/ID projects inspected; three internal HTML demos need migration or explicit retirement. Broader selector and fragment lessons remain |
| I23 Digest/gzip | [Module map](../../reference/STANDARD_LIBRARY.md): digest create/update/finish/close/hash; gzip create_decoder/decode_chunk/close | Async sources inspected, not re-executed in B1. Consumed-resource, invalid gzip and expansion-bound tasks remain; no cryptographic analysis scope |
| I24 Tests/diagnosis | [Testing](../../../tests/README.md), [runtime errors](../../guides/RUNTIME_ERRORS.md): assertions, checked reporting, exit policy, source/saved diagnostics | Exact-transcript runner and application assertions checked. Boundary/report examples inspected; newcomer diagnostic repair exercise remains |

## Representative execution and adaptation

Local execution on 31 December 2026 passed:

- `sh tests/run_probe.sh tests/runner/main.panack --example NAME`, for
  `option_result`, `validated_dispatch`, `strings`, `collections_and_bytes`,
  `decode_message` and `async_temporary_note`. Each selection compares source and
  compiled-bytecode output with its existing independent expected transcript.
- `node tests/ergonomic_examples.cjs`: the note's success, create/write/read/decode,
  cleanup, combined write+cleanup, stdout and stderr failures in both modes.
  This checks cleanup order and reporting rather than inferring it from success.
- `node tests/http_state_examples.cjs`: closure and contextual services, normal
  requests, startup/request clock failures, invalid/occupied ports and retained
  committed counts in source and saved modes, using local listeners.
- `sh tests/developer_tools.sh`: patterns, discovery, literal subprocess arguments,
  termination/output limits, builds, publication failures and relocated project
  execution, using controlled local files and subprocesses.
- `sh tests/crawl_acceptance.sh`: the local catalogue, exact products and CSV/JSON
  Lines, pagination, duplicate discovery, redirects, robots exclusions, transient
  failures, overlapping requests and partial-output failure. This runner checks
  real project source success/failure and its complete saved-v10 matrix; it does
  not repeat every matrix cell from source.

The early discovery/adaptation replay used the catalogue's “decode untrusted
bytes” task, followed its source link and changed `hello λ` to `hello café 🙂`
and the invalid-input response to `Rejected message` in a temporary copy. Source
and saved bytecode both matched those two independently specified output lines;
the malformed input remained the original incomplete byte sequence. No compiler
source lookup was needed to adapt it. The temporary copy was removed. This is
implementer/agent evidence, not an independent agent review or a human usability
study. A newcomer replay remains part of B2/B5.

A more substantial user's next path is catalogue → developer-tools guide →
`find`/`build` with their own directory. The existing focused suite checks that
composition, including spaces, Unicode, symbolic links and a child failure. It
is functional evidence, not proof that a newcomer understands every option.

No full verification, live external crawling, new benchmark, website deployment
or release publication is part of B1. Existing platform and release evidence is
retained, not relabelled as newly executed.

## Documentation checks and self-review

The documentation/link checker, whitespace review and CI selector regressions
cover the edited guides and entry pages. The narrow allowlist names only the
reviewed teaching documents; executable modes, symlinks, example source and
manifest changes still select product validation. New regression cases cover
those exclusions and broken catalogue links. Workflow syntax/layout and
source-coverage routing contracts are checked because the selector changed.
Hosted checks use the workflow route, not compiler/runtime/full validation.

Self-review corrected an initial catalogue draft that presented internal HTML
examples alongside public templates. It also separated guide coverage from
missing standalone source lessons, and distinguished the crawler's complete
saved matrix from its smaller source replay. No independent review was requested
for this implementation/documentation batch.

## Gap ledger

Classification follows the [programme decision rules](idiomatic-panackelty-programme.md#classification-and-release-decisions).
All observations below are against `3c281f34`/alpha.20-matching sources on this
Mac, from the named source/docs inspection unless execution is stated above.
The implementer proposes dispositions; the owner has not yet selected the final
non-alpha scenario set or accepted these release classifications.

| ID | Task / expected versus observed / workaround | Proposed disposition and ownership | State / focused closure |
| --- | --- | --- | --- |
| GAP-001 | Run a general source-level worker task. Native-owned concurrency exists but arbitrary source spawning does not; the crawler is not a substitute for this interface | Unclassified; propose required if general public workers are a release promise. GI#1013 / PR #1014 own the separate design | Design only; complete supported source/saved/installed worker workflows required before closure |
| GAP-002 | Choose a runnable current example. Entry pages incorrectly required old development toolchains or claimed JSON encoding/async process execution missing. Workaround was source/release inspection | Unclassified; propose required for selected learning/install scenarios. GI#310/B1 owns these entry corrections | Corrections and baseline checks delivered by B1; broad documentation audit not claimed. Owner classification/acceptance pending |
| GAP-003 | Learn public HTML selection from a small saved-page example. Three historical examples import internal modules; copying them teaches the wrong package boundary. Workaround: use public extract_products/extract_sections/extract_by_id | Unclassified; propose required before presenting those old examples as public templates. GI#310/B3 owns migration or explicit retirement | B1 routes users to public projects and labels old ones; canonical small public query/fragment lesson remains |
| GAP-004 | Learn missing versus invalid input and recovery. The named Option/Result file only teaches matching; the complete modern pattern is in the ergonomics guide. Workaround: follow the guide link | Unclassified; propose later improvement if the guide replay is adequate, otherwise required for the selected learning scenario. GI#310/B2 | Catalogue disambiguates now; standalone canonical task and meaningful failure transcript remain |
| GAP-005 | Parse/encode application JSON without reading a larger service. Public API exists, but no dedicated small JSON source example. Workaround: reference plus typed HTTP contract | Unclassified; propose required for a selected JSON learning scenario, otherwise later improvement. GI#310/B2 | Deliver round-trip, exact-number, malformed/duplicate/bounded failure examples before accepting that teaching coverage |

Release necessity is separate from having fixed an entry page or passed a test.
None of these observations declares the language ready or makes all remaining
teaching coverage a release blocker. No new intentional language limitation is
accepted in this batch.

## Proposed next implementation batch

Recommend a coherent B2 language/data batch: 20–30 assessed units, retaining
existing numeric/text/collection/generic/module examples rather than creating
20–30 new files. Prioritise missing-versus-invalid input, Result propagation and
recovery, JSON parse/encode/domain conversion, exact arithmetic/rounding and
collection aggregation. Each assessed unit links its source, task explanation,
expected output and meaningful failure/boundary check. Start by extracting or
linking existing complete guide programs to avoid two drifting copies. Initial
estimate remains 2–3 PRs. This is the recommended next scope, not implementation
permission or a claim that all units were assessed in B1.

Interleave the first application increment after those data-boundary patterns.
Use these proposed acceptance cases when selecting A1/A3 work:

- **A1 site audit:** a controlled 12-page local site with one redirect, duplicate
  links, missing title, malformed HTML, robots-denied page and failing endpoint.
  Test a 12-request bound and a deliberately smaller bound that produces an
  explicit incomplete report, concurrency 1 and 4, deterministic report ordering,
  and source/saved execution. Inspect actual crawler report fields before
  promising diagnostics; retain existing robots/retry acceptance. No internet
  crawl or general site-size/performance claim.
- **A3 developer tool:** a 20-file local tree including nested directories, spaces,
  Unicode, exclusions and symlinks. Preserve its current 64 KiB file/output and
  five-second process limits; exercise below-limit and over-limit input, a child
  nonzero exit, timeout and failed publication, plus repeat builds and relocated
  use. Confirm output semantics at failure. Keep this first application serial;
  worker integration follows its separate accepted API, not a private substitute.

The owner still needs to select release scenarios and accept these application
criteria. B1 completes navigation, baseline assessment and representative checks;
B2/B3/B4 remain implementation work. Website follow-up: reuse the catalogue and
accepted units in the later GI#310 curriculum handover; no existing published
article or site content changes here.
