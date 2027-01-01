# Idiomatic Panackelty: starting inventory

This preserves the starting inventory. The [current coverage ledger](idiomatic-coverage-current.md)
reconciles delivered learning units and remaining acceptance after B3 and A1–A6.

Companion to the [programme design](idiomatic-panackelty-programme.md), GI#310.
Inventory date: 31 December 2026. Source baseline: main `f328ceac`; examples and
stdlib paths match next `3c281f34`. The scan found **81 Panackelty source files,
43 top-level standalone sources and 16 project manifests** under `examples/`.
These counts include supporting modules and overlapping demonstrations. They are
not counts of accepted learning units or evidence of complete API coverage.

Evidence: tracked paths, [example index](../../../examples/README.md), project
READMEs, [API recipes](../../guides/API_RECIPES.md),
[language specification](../../reference/SPEC.md), public reference documents and
[stdlib source index](../../../src/stdlib/README.md). No examples were executed
for this documentation-only inventory. Existing acceptance is retained where its
records apply; new programme acceptance still requires the teaching review.

## B1 assessment

The [task catalogue](../../guides/EXAMPLES.md) and [B1 assessment](idiomatic-b1-assessment.md)
now distinguish public templates, compatibility recipes and internal HTML demos,
map operation families, record representative checks and propose the next batch.
The inventory below remains the original baseline; its unexecuted status must not
be mistaken for the later, explicitly scoped B1 evidence.

The [B2 delivery](idiomatic-b2-language-data.md) subsequently adds eight source
programs and assesses 24 language/data units. The counts below remain the dated
starting snapshot, not the current executable inventory or a completion measure.
The [A1 application delivery](idiomatic-a1-site-audit.md) adds the site-audit
programme, local fixture and self-contained distribution helper; the portfolio
below remains its original design baseline.

The [first B3 delivery](idiomatic-b3-practical-io.md) subsequently migrates the
three historical HTML examples to public package projects and adds the practical
I/O guide. The original path listing below remains a historical snapshot.

[A3 delivery](idiomatic-a3-developer-tasks.md) subsequently adds configured sequences
to the existing developer tool, with focused installed/workflow acceptance.

## Coverage ledger: 24 curriculum strands

Paths below are relative to `examples/` unless otherwise stated. Existing means
an identified source asset, not that every listed requirement is already taught.
The final column is the initial missing or unassessed teaching coverage. B1 turns
these family-level entries into individually mapped catalogue units and an export/
owned-method checklist; this snapshot does not claim an exhaustive symbol audit.

| ID / strand | Existing assets to retain or review | Required teaching coverage still to assess or add |
| --- | --- | --- |
| I01 Values and exact arithmetic | `decimal.panack`, Euler examples | Nat/Int/Dec/Rat/Unit choices, exact division/conversion, rounding and numeric boundaries |
| I02 Text and interpolation | `strings.panack`, `text_preview.panack`, `palindrome.panack` | Expressions and formatting, scalar indexing vs bytes, literal/empty/Unicode boundaries; no implied grapheme/locale support |
| I03 Bytes and encoding | `collections_and_bytes.panack`, `decode_message.panack` | Chunk boundaries, checked UTF-8, malformed/truncated input and limits; map public encoding/byte operations |
| I04 Arrays, maps and sets | `count_votes.panack`, `unique_names.panack`, `collections_and_bytes.panack` | Persistent updates, stable sorting, map/reduce, absent keys and realistic aggregation |
| I05 Control flow and iteration | `fizzbuzz.panack`, `infinite_stream.panack`, iterative Euler | Early return, break/continue, bounded iteration and when recursion is appropriate |
| I06 Functions, methods and generics | `generic_functions.panack`, `generic_methods.panack`, `owned_methods.panack` | Named/default parameters, receiver methods, generic constraints and reusable helpers |
| I07 Callables, closures and effects | `callables.panack`, `network/http_state_closure/` | Pure vs effectful callbacks, captures, named functions, callback lifetime and composition |
| I08 Records, unions and abstraction | namespace projects, `network/typed_http/` | Contextual literals, field shorthand/destructuring, exhaustive variants, opaque public boundaries |
| I09 Option and defaults | `option_result.panack` | Missing vs invalid input, lazy defaults, chained optional work without inventing general optional syntax |
| I10 Result propagation and recovery | `option_result.panack`, `host_failures.panack`, async notes | Binding/discarding success, error conversion, early return, local recovery and explicit matching; no finally mechanism |
| I11 Validation and domain invariants | `guards.panack`, `validated_dispatch.panack`, `validation_policies.panack` | Runtime validation, multiple failed rules, relationships between fields and boundary/domain separation |
| I12 Modules and project structure | `namespaces/public_api/`, `trip_planner/`, `twin_sensors/` | Imports, public/private ownership, multi-file layout, dependency addition and reproducible project preparation |
| I13 CLI, console and environment | `async_console_input.panack`, `async_pipe_input.panack`, developer tools | Argument validation, help/exit status, stdin/stdout/stderr, absent/empty environment, EOF and bounded input |
| I14 Paths and filesystem | `find_files.panack`, `read_temporary_note.panack`, async notes | Typed lexical paths vs actual identity, traversal, confined reads, symlinks, metadata and errors |
| I15 Resource lifecycle and publication | `async_publish_note.panack`, `async_temporary_note.panack` | Acquire/use/release, success/failure cleanup, staging/publication failure, ownership transfer and interrupted work |
| I16 Subprocesses | `pipe_input.panack`, `async_pipe_input.panack`, developer tools | Explicit arguments/environment, binary input, exit failures, deadlines/output bounds and child cleanup |
| I17 Time and async execution | `async_timing.panack`, `network/http_uptime/` | Duration arithmetic, monotonic measurements, await/effects, immediate vs suspending operations and deadlines |
| I18 State and supported concurrency | `state/counter.panack`, contextual/closure HTTP services, `html/crawl_catalogue/` | State ownership, shared-handler behaviour, rolling crawl scheduling, cancellation, admission bounds and ordering; native owners only |
| I19 TCP and HTTP clients/URLs | `network/tcp_exchange.panack`, `http_diagnostic_client/`, `html/extract_url/` | URL construction, request/response limits, status vs transport/TLS failures, streams and resource completion |
| I20 HTTP services and contracts | TCP serve, typed/contextual/state/lifecycle servers, ESI includes | Routing, typed contracts, request validation, shared state, readiness/shutdown, bounded serving and client/server tests |
| I21 JSON and data boundaries | Public `stdlib/json` parser/encoder and `network/typed_http/src/contract.panack` request/response conversion | Dedicated parse/encode lessons, round trips, escaping, exact numbers, object order and duplicate-member rejection, structured errors, output/depth/value/digit limits, `NonFiniteDecimal`, JSON Lines and explicit domain conversion |
| I22 HTML and crawling | Nine HTML example directories | Selection/extraction, nested sections, dynamic selector identifiers, text vs markup, malformed input, routes, robots, pacing, retry and scope policies |
| I23 Digest, compression and formatting | `async_digest.panack`, `async_gzip.panack`, decimal example | Resource consumption/finalisation, chunking, invalid compressed input, expansion bounds, exact formatting choices; ordinary hashing only |
| I24 Testing and diagnosis | `test_booking_limits.panack`, reporting examples, VM walkthroughs, `tools/explain/` | Test organisation, deterministic fixtures, failure reports, source-aware errors, explanation interpretation and installed/source/saved workflows |

All entries initially have status **inventoried; teaching coverage unaccepted**.
A completion row must link canonical source, explanation and focused evidence,
identify supported versions/platforms, and state excluded behaviours. Public API
coverage is separate from test coverage: a tested API may still be difficult to learn.

Coverage observations also feed the programme's [non-alpha gap classification](idiomatic-panackelty-programme.md#classification-and-release-decisions). Record concrete user friction and proposed/agreed dispositions alongside teaching coverage; a missing lesson is neither automatically a language defect nor automatically a release blocker. GAP-001 in the design records the separate public-worker discovery.

## Existing project assets

| Project manifest under examples | Current role | Programme treatment |
| --- | --- | --- |
| `tools/developer_tools/panack.json` | Discovery, subprocess execution and build loop | Starting asset for A3; preserve its focused acceptance |
| `network/http_server/panack.json` | Directory-serving demonstration | I20 and local fixtures; link the independent tool instead of cloning it |
| `network/http_server_lifecycle/panack.json` | Server lifecycle | I15/I20 composition recipe |
| `network/http_uptime/panack.json` | Clock and immutable service context | I17/I20 recipe |
| `network/http_state_closure/panack.json` | Stateful closure handler | A4 and I07/I18 starting asset |
| `network/http_state_contextual/panack.json` | Named contextual state handler | Explain the alternative and when to choose it |
| `network/http_contextual_server/panack.json` | Contextual server | I08/I20; assess overlap before retaining separate lesson |
| `network/http_diagnostic_client/panack.json` | HTTP failure reporting | I19; link to actionable error handling |
| `network/typed_http/panack.json` | Typed client/service contract | A4 starting asset, with source/saved/relocated acceptance |
| `network/esi_includes/panack.json` | Composed HTTP include handling | I19/I20 advanced composition; document limitations |
| `html/crawl_site/panack.json` | Bounded site crawl | A1 starting asset |
| `html/crawl_catalogue/panack.json` | Typed catalogue/product routes | A2 starting asset |
| `html/extract_products/panack.json` | Product extraction | A2/I22 pattern |
| `html/extract_sections/panack.json` | Nested section extraction | I22 structural extraction pattern |
| `html/extract_url/panack.json` | Fetch and extract | I19/I22 pattern |
| `html/extract_by_id/panack.json` | Dynamic identifier selection | I22 safe selector construction |

The independent HTTP server in `tools/http-server/` is an existing operational
application and a local-fixture dependency. It does not need a replacement.
`tools/release-evidence/` is a real repository-maintenance application worth
explaining as an advanced case study; it is not an end-user prerequisite.
`tools/explain/` is compiler tooling and can teach interpretation without asking
beginners to study its implementation. Keep these ownership distinctions visible.

## Six proposed application slots

These define the initial portfolio for design, not six already accepted products
or permission to publish them. Each first implementation batch confirms its public
commands and acceptance criteria. Reuse the named assets; inspect their contracts
before claiming a new feature is supported.

| ID / application | Real user outcome and scope | Features exercised | Meaningful acceptance / gaps |
| --- | --- | --- | --- |
| A1 Site audit | Given an allowed site root, produce a bounded report of failed pages, redirects and missing page metadata, with useful partial results | Crawl policy, HTTP errors, HTML selection, collections, CLI, native-owned concurrency | Local site with redirect, duplicate, malformed, robots-denied and failing routes; deterministic report ordering, limits and shutdown. Start from crawl_site; confirm available response/report fields before promising checks |
| A2 Catalogue collector | Extract product records from category/product pages into a documented delimited report, preserving category context and reporting malformed records | Typed routes, processing identity, nested extraction, validation, exact prices, output escaping | Local multi-category catalogue, duplicate discovery, invalid/missing price, reordered completions and partial failures. Start from crawl_catalogue/extract_products; no claim of arbitrary e-commerce compatibility |
| A3 Developer build tool | Discover files and run a configured sequence of bounded subprocess tasks, with actionable failures and predictable exit status | Filesystem, paths, processes, configuration, modules, tests | Extend developer_tools; real small project, paths with spaces, failing task, timeout, output cap and cleanup. No new general parallel scheduler or full build-system replacement |
| A4 Typed stateful service and client | Maintain a small in-memory work queue through a typed HTTP API, with a CLI client to add/list/complete work | Domain types, request validation, State, callbacks, service lifecycle, HTTP client/server | Adapt typed_http and state examples; invalid requests, concurrent requests, missing item, bounded state and orderly stop. Explicitly in-memory; persistence/authentication are outside this first application |
| A5 Exact ledger reconciler | Read a documented transaction format, validate entries, reconcile balances and produce an exact discrepancy report | JSON parsing or a deliberately narrow delimited input contract, Rat/Dec, formatting, collections, domain validation, filesystem | Balanced/unbalanced input, malformed/missing fields, duplicate IDs, negative/refund cases and exact rounding policy. New application; confirm input schema before implementation. Not tax/accounting advice or a financial-system claim |
| A6 File inventory and change report | Record a bounded directory inventory and compare it with a prior snapshot to report added/changed/missing files | Paths, filesystem, digest, byte/text encoding, collections, deterministic output and staged publication | New application using find_files and async digest/stage recipes; unreadable files, Unicode/space paths, traversal rules, changed input during scan and failed output publication. Document non-atomic live scan semantics; hashing is for change detection, not a security guarantee |

A1 and A2 share crawler infrastructure but teach different complete workflows:
site health versus domain extraction with typed routing. They must have distinct
acceptance and explanations, not duplicate source trees with changed selectors.
A3/A4 extend demonstrated projects; A5/A6 provide new domains rather than another
HTTP variation. If a missing public capability blocks an application, record it
and agree a substitution or dependency instead of quietly shrinking its purpose.

## Initial quality findings and first batch

The current example and API-recipe indexes still contain alpha.15/alpha.16 or
"development" wording. The stdlib index also contains historical statements about
async availability and internal workers. These are evidence that version guidance
needs a source/release audit, not permission for blanket text replacement.
Some supported ergonomics appear only inside larger services rather than in an
easy-to-find focused lesson. JSON already has a public bounded encoder, documented
in the [JSON reference](../../reference/json.md) and used by the typed HTTP
contract. The stdlib overview's statement that encoding is separate work is stale.
There is no dedicated JSON-named example among the tracked paths; the gap is
discoverable teaching coverage, not implementation. These are inventory
observations, not assertions that the functions lack tests or application use.

B1 should deliver the catalogue and accurate entry guidance, map the 24 strands
to the existing public reference entry points, and review an initial cross-section:
Option/Result, validation, text/bytes, one async cleanup recipe, one State service,
the catalogue crawler and developer tools. Select B2's first coherent curriculum
batch and A1/A3 application acceptance together. Define representative input sizes
and bounds for those applications, and run an early catalogue discovery/adaptation
exercise before expanding the library. Do not rewrite all 81 files before
users receive a useful improved index and runnable batch.

## Tracked source snapshot

This is an exact path inventory at the baseline above, not a proposed directory
reorganisation. Obtain it with `git ls-tree -r --name-only <revision> examples`
and select `.panack` paths. Supporting modules remain listed to expose composition.

```text
examples/async_console_input.panack
examples/async_digest.panack
examples/async_gzip.panack
examples/async_pipe_input.panack
examples/async_publish_note.panack
examples/async_temporary_note.panack
examples/async_timing.panack
examples/callables.panack
examples/collections_and_bytes.panack
examples/count_votes.panack
examples/decimal.panack
examples/decode_message.panack
examples/euler001.panack
examples/euler001_iterative.panack
examples/euler002.panack
examples/euler003.panack
examples/euler004.panack
examples/euler005.panack
examples/fibonacci.panack
examples/find_files.panack
examples/fizzbuzz.panack
examples/generic_functions.panack
examples/generic_methods.panack
examples/guards.panack
examples/host_failures.panack
examples/html/crawl_catalogue/src/diagnostics.panack
examples/html/crawl_catalogue/src/main.panack
examples/html/crawl_site/src/main.panack
examples/html/extract_by_id/src/main.panack
examples/html/extract_fragment/main.panack
examples/html/extract_products/src/main.panack
examples/html/extract_saved_page/main.panack
examples/html/extract_sections/src/main.panack
examples/html/extract_url/src/main.panack
examples/html/query_saved_page/main.panack
examples/infinite_stream.panack
examples/lexer_foundation.panack
examples/namespaces/public_api/api.panack
examples/namespaces/public_api/details.panack
examples/namespaces/public_api/main.panack
examples/namespaces/trip_planner/budget.panack
examples/namespaces/trip_planner/itinerary.panack
examples/namespaces/trip_planner/main.panack
examples/namespaces/trip_planner/routes.panack
examples/namespaces/trip_planner/weather.panack
examples/namespaces/twin_sensors/main.panack
examples/namespaces/twin_sensors/navigation.panack
examples/namespaces/twin_sensors/weather.panack
examples/network/esi_includes/src/main.panack
examples/network/http_contextual_server/src/main.panack
examples/network/http_diagnostic_client/src/main.panack
examples/network/http_server/src/main.panack
examples/network/http_server_lifecycle/src/main.panack
examples/network/http_state_closure/src/main.panack
examples/network/http_state_contextual/src/main.panack
examples/network/http_uptime/src/main.panack
examples/network/tcp_exchange.panack
examples/network/tcp_serve.panack
examples/network/typed_http/src/contract.panack
examples/network/typed_http/src/main.panack
examples/option_result.panack
examples/owned_methods.panack
examples/palindrome.panack
examples/pipe_input.panack
examples/read_temporary_note.panack
examples/report_failures_only.panack
examples/state/counter.panack
examples/strings.panack
examples/test_booking_limits.panack
examples/testing_report.panack
examples/text_preview.panack
examples/tools/developer_tools/src/commands.panack
examples/tools/developer_tools/src/discovery.panack
examples/tools/developer_tools/src/main.panack
examples/tools/developer_tools/src/patterns.panack
examples/unique_names.panack
examples/validated_dispatch.panack
examples/validation_policies.panack
examples/vm_arithmetic.panack
examples/vm_branch_call.panack
examples/vm_loop.panack

```

## A4 delivery assessment

The [work queue](idiomatic-a4-work-queue.md) builds on the typed HTTP and State
patterns with a strict API, atomic mutation/result snapshots, capacity and restart
semantics, and a separate client. B3-17–B3-21 are documented in the
[guide](../../guides/WORK_QUEUE.md). This does not add task execution, durable
storage or public worker spawning. A2/A5/A6 and broader B3/B5 acceptance remain.

## A5 delivery assessment

The [exact ledger reconciler](idiomatic-a5-ledger.md) validates a bounded transaction
format, carries exact running balances through optional checkpoints, and emits
text/JSON reports with explicit discrepancy statuses. The
[guide](../../guides/LEDGER_RECONCILIATION.md) adds B2-25–B2-28. It requires no
new numeric conversion or collection API. A2/A6 and broader B3/B5 remain.

## A6 delivery assessment

The [file inventory](idiomatic-a6-inventory.md) records sorted relative paths and
content digests with a versioned exclusion policy. It compares complete validated
snapshots, reports same-size changes and publishes create-only after scanning and
encoding. Four B3 units (B3-22–B3-25) cover traversal, incremental digest ownership,
persisted formats and staged output. Live scans remain explicitly non-atomic;
this does not introduce stable file handles or a filesystem sandbox. A2 and
broader B3/B5 remain.

## A2 delivery assessment

The [catalogue collector](idiomatic-a2-catalogue.md) completes the six implemented
application slots. It turns category/product pages into exact validated records,
preserves category processing identity and reports incomplete coverage separately
from malformed products. B3-26–B3-29 teach typed routes, identity, validation and
concurrent deterministic export. It reuses the public crawler and shares contained
distribution preparation with A1. Broader B3 teaching, cross-suite coverage and
independent newcomer/agent replay remain; no whole-programme acceptance is claimed.
