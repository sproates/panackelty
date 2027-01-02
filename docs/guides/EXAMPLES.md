# Find an example by task

Start with the job you want to do. Each link below leads to canonical source or
its project guide; supporting modules belong to that example, not to a second
copy of the lesson. For syntax questions, use the [language tour](LANGUAGE_TOUR.md)
and [reference](../reference/SPEC.md).

The [composition guide](COMPOSITION_EXAMPLES.md) covers timing/deadlines, raw streams,
HTTP body folds, gzip boundaries and diagnostic repair. The [current coverage ledger](../roadmap/records/idiomatic-coverage-current.md)
maps all 24 teaching strands and distinguishes delivered lessons from remaining acceptance.
The [practical examples review pack](EXAMPLES_REVIEW.md) brings together developer
tasks, site auditing and exact ledgers for human acceptance, reusing existing evidence.

## Obtain a complete source workspace

Download the [reviewed source ZIP](https://github.com/sproates/panackelty/archive/d2c2eb809434371eb8d28162c98902c92806191b.zip)
and extract it into a directory you own. It contains the whole repository at
`d2c2eb80`, including `examples/`, `packages/`, `docs/guides/`, the ledger's
`tasks.json` and `batch/` inputs. Commands below start at the extracted root.
You do not need to create manifests or collect individual files from GitHub.

This is development source, not a compiled toolchain. Follow that snapshot's
[contributor setup](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/CONTRIBUTING.md)
for source-build requirements and use its compiler, VM and standard library
together. Examples labelled post-alpha.20 require that matching development
build. The snapshot predates the native crawler-packaging correction but includes
the crawler source needed by these workspace examples.

Installing a named application makes an owned command available through
`panack NAME`; it does not install this workspace. Minimal application archives
include only their selected files. Keep the source workspace for the developer
task and worker-batch walkthroughs. Future release preparation will replace the
development snapshot with the selected release's source and exact toolchain pins.

## Choose a toolchain and run a program

The catalogue baseline is **native alpha.20**, with explicitly labelled later additions.
The updated [grouped-order example](../../examples/group_orders.panack) uses
the new [Map methods](../reference/maps.md) and also needs the later toolchain.
The [numeric stock report](../../examples/io/stock_report/README.md) needs the matching
development toolchain after alpha.20. At the B1 assessment, the example
sources, standard library, HTTP/HTML/crawl packages and compiler seed matched the alpha.20
tag exactly. This establishes source compatibility, not a new acceptance run on
every installed platform. Use a matching compiler, VM, library and project
manifest. A historical introduction version is not a requirement to downgrade.
Browser support is a separate contract; files, processes and listeners here need
the native toolchain. See [installation](INSTALLATION.md).

From the repository or extracted archive root, try:

```sh
./bin/panack run examples/decode_message.panack
./bin/panack compile examples/decode_message.panack -o /tmp/decode-message.bc
./bin/panack run /tmp/decode-message.bc
```

This prints `hello λ` and then `Message contains invalid UTF-8`. The second line
is deliberate recovery from malformed input. Change the message in a working
copy to try your own data; keep checked decoding at the input boundary.

Projects use their manifest, which supplies imports and dependencies:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json --help
```

With an installed command, substitute `panack` for `./bin/panack` and supply the
path to your own copy of the source or manifest. Installation does not make every
example a named command. For distributing a program, use [Create a tool and share
it](SHARE_A_TOOL.md); recipients should not need to reconstruct your manifest.

Use `panack --help` for the compiler's command synopsis. To check the same project
as saved bytecode, use `panack compile --project PATH/panack.json -o /tmp/tool.bc`,
then `panack run /tmp/tool.bc` followed by that application's arguments. Keep the
same input and compare both the output and exit status, including a failing case.

## Language/data learning path

The [24 worked language/data units](LANGUAGE_DATA_EXAMPLES.md) add focused JSON,
configuration, exact-price, grouped-order, record-update and pattern examples,
alongside retained fundamentals. The new files are on `next`, not in the published
alpha.20 archive; use a checkout or your own source copy. Each has a source/saved
transcript and a suggested adaptation. See the [B2 gap record](../roadmap/records/idiomatic-b2-language-data.md)
for the numeric conversion, collection and guarded-port issues surfaced while writing them.

## Small programs and language patterns

“Current” means a useful current pattern. “Foundation” teaches part of a topic,
not its whole API. “Compatibility” deliberately uses an older interface. These
labels are teaching assessments, not an assertion that every linked program was
re-executed in this batch. The [coverage and check record](../roadmap/records/idiomatic-b1-assessment.md)
separates inspection, execution and outstanding work.

| I want to… | Start here | What to notice / what it does not teach |
| --- | --- | --- |
| Calculate without losing decimal precision | [Exact decimal arithmetic](../../examples/decimal.panack) | Foundation: exact arithmetic; rounding and conversion need their own lessons. See [formatting](../reference/decimal-formatting.md) |
| Shorten or inspect Unicode text | [Display-name preview](../../examples/text_preview.panack), [strings](../../examples/strings.panack) | Current: scalar positions differ from UTF-8 bytes and user-perceived characters. Empty/zero-width preview is explicit |
| Decode untrusted bytes | [Decode a message](../../examples/decode_message.panack) | Current: success and malformed UTF-8 are handled separately; this is a whole-buffer decoder, not an incremental text reader |
| Aggregate and deduplicate data | [Count votes](../../examples/count_votes.panack), [unique names](../../examples/unique_names.panack), [collections and bytes](../../examples/collections_and_bytes.panack) | Current: retain returned persistent collections, check missing map keys, preserve first-seen order; use `sort_by` for stable sorting |
| Iterate or stop after enough results | [Pattern search](../../examples/pattern_search.panack), [Fizzbuzz](../../examples/fizzbuzz.panack), [bounded use of an infinite stream](../../examples/infinite_stream.panack) | Pattern search teaches `break`/`continue`; ranges and lazy demand cover different iteration needs |
| Write reusable generic functions and methods | [Generic functions](../../examples/generic_functions.panack), [owned methods](../../examples/owned_methods.panack), [generic methods](../../examples/generic_methods.panack) | Foundation: receiver ownership and inference; see [method migration](METHOD_MIGRATION.md) for old spellings |
| Pass a function or retain context | [Callable values](../../examples/callables.panack), [closure service](../../examples/network/http_state_closure/README.md) | Pure array callbacks versus effectful service callbacks; [closures and State](CALLABLES_AND_STATE.md) explains captures |
| Model data and hide implementation details | [Validated dispatch](../../examples/validated_dispatch.panack), [public API facade](../../examples/namespaces/public_api/main.panack) | Current records, field shorthand and public/private imports; an independent opaque-type lesson remains to add |
| Distinguish missing values from failed operations | [Option and Result matching](../../examples/option_result.panack) | Foundation: exhaustive `Some`/`None` and `Ok`/`Error`; use [configured_port](../../examples/configured_port.panack) for `??`, propagation and recovery. See [ergonomics](LANGUAGE_ERGONOMICS.md) |
| Propagate an error and still clean up | [Async temporary note](../../examples/async_temporary_note.panack) | Current: `<-`, `or problem`, error conversion, and saving an outcome before explicit cleanup. Returning early before cleanup would leak the file |
| Validate input against domain rules | [Validated dispatch](../../examples/validated_dispatch.panack), [policies](../../examples/validation_policies.panack), [guards](../../examples/guards.panack) | Current dispatch uses `validate` recovery; inspect failed rules rather than assuming a constructor accepts arbitrary input. [Walkthrough](VALIDATED_DOMAIN_TYPES.md) |
| Split a project into modules | [Trip planner](../../examples/namespaces/trip_planner/main.panack), [distinct Reading types](../../examples/namespaces/twin_sensors/main.panack), [public facade](../../examples/namespaces/public_api/main.panack) | Foundation: imports, aliases and ownership. Use [Projects](PROJECTS.md) for dependencies and automatic preparation |
| Read input and publish a report | [Text report](../../examples/io/text_report/README.md), [practical I/O guide](PRACTICAL_IO_EXAMPLES.md) | CLI/environment, bounded UTF-8, confined reads and create-only publication with explicit failure handling |
| Read bounded standard input | [Async console input](../../examples/async_console_input.panack) | Current: bytes, EOF and checked decoding; terminal input waits for EOF. [Input guide](ASYNC_INPUT_AND_FILES.md) |
| Find files or safely publish output | [Developer tools](../../examples/tools/developer_tools/README.md), [async publication](../../examples/async_publish_note.panack) | Current composition: traversal policy, bounds, atomic file writes versus create-only staged directory publication |
| Run another executable | [Async pipe input](../../examples/async_pipe_input.panack) | Current: explicit command, environment and limits; a successful launch is not a successful exit. Requires `/bin/cat` |
| Measure elapsed time | [Async timing](../../examples/async_timing.panack), [uptime service](../../examples/network/http_uptime/README.md) | Monotonic durations, not calendar dates; async does not necessarily mean a separate worker |
| Share controlled state | [Counter](../../examples/state/README.md), [closure service](../../examples/network/http_state_closure/README.md), [contextual service](../../examples/network/http_state_contextual/README.md) | Current: atomic updates through a State handle; not a captured mutable variable or a public worker-spawning API |
| Consume bytes with a resource owner | [Digest](../../examples/async_digest.panack), [bounded gzip decoding](../../examples/async_gzip.panack) | Current: finish/close and chunk consumption; do not reuse a consumed handle. [Resource guide](ASYNC_RESOURCES.md) |
| Test rules and explain failures | [Boundary tests](../../examples/test_booking_limits.panack), [failure-only report](../../examples/report_failures_only.panack), [checked reporting](../../examples/testing_report.panack) | Deliberate failing assertions teach reporting; the examples' expected exit policy is not the policy for a real failing test suite. See [runtime diagnostics](RUNTIME_ERRORS.md) |

For retained compatibility contracts, see [host failures](../../examples/host_failures.panack),
[temporary note](../../examples/read_temporary_note.panack), [pipe input](../../examples/pipe_input.panack)
and [file search](../../examples/find_files.panack). Prefer the domain/async
recipes above when writing new I/O code. The [API recipes](API_RECIPES.md) explain
these differences and show expected output.

## HTTP, HTML and complete projects

Run servers and crawlers only against intended targets. The acceptance fixtures
are local and controlled; the examples are not an instruction to crawl arbitrary
sites. Project READMEs own invocation arguments, limits and failure semantics.

| I want to… | Canonical project / guide | Important boundary |
| --- | --- | --- |
| Serve a directory | [Independent HTTP tool](../../tools/http-server/README.md) | Use the installed tool; the [one-client server fixture](../../examples/network/http_server/README.md) is not a long-running service template |
| Build a typed service and client | [Typed HTTP](../../examples/network/typed_http/README.md) | Explicit JSON-to-domain conversion, bounded requests, separate processes; no automatic record codec |
| Share a bounded task queue | [Work queue](WORK_QUEUE.md), [application](../../examples/network/work_queue/README.md) | Atomic state/result updates, strict HTTP contracts, concurrent callers, uncertain mutation outcomes and installed use |
| Configure or stop a server | [Contextual routes](../../examples/network/http_contextual_server/README.md), [listener lifecycle](../../examples/network/http_server_lifecycle/README.md), [HTTP playbook](HTTP_PLAYBOOK.md) | Distinguish immutable configuration, per-request values and shared State |
| Diagnose an HTTP request | [Diagnostic client](../../examples/network/http_diagnostic_client/README.md) | HTTP error status differs from transport failure; see [client reference](../reference/http-client.md) |
| Use a lower-level connection | [TCP exchange](../../examples/network/tcp_exchange.panack), [finite TCP service](../../examples/network/tcp_serve.panack) | Needs a peer; explicit bounds and framing, not an HTTP replacement |
| Compose page fragments | [ESI includes](../../examples/network/esi_includes/README.md) | Local, bounded include example; read its stated supported subset |
| Parse saved HTML | [Extraction guide](HTML_EXTRACTION.md), [product extraction](../../examples/html/extract_products/README.md), [nested sections](../../examples/html/extract_sections/README.md) | Public document parsing and selection; not merely link discovery |
| Extract structured page data | [Products](../../examples/html/extract_products/README.md), [nested sections](../../examples/html/extract_sections/README.md), [dynamic ID](../../examples/html/extract_by_id/README.md), [fetch a URL](../../examples/html/extract_url/README.md) | Scope queries to their owning section; use selector-identifier escaping for dynamic identifiers |
| Crawl a bounded site | [Site crawl](../../examples/html/crawl_site/README.md), [crawling guide](CRAWLING.md) | Native-owned concurrent fetching, robots, pacing, retry and scope policies; not arbitrary source-created workers |
| Audit a website | [Site-audit application](../../examples/html/site_audit/README.md) | Development-source application: sorted text/JSON findings, bounded partial results, robots/pacing and concurrent page work; includes a self-contained distribution recipe |
| Collect a catalogue | [Catalogue crawler](../../examples/html/crawl_catalogue/README.md) | Typed route contexts, pagination, deduplication, CSV/JSON Lines, partial output and nonzero failures; extracted prices are text |
| Reconcile exact transaction balances | [Ledger guide](LEDGER_RECONCILIATION.md), [application](../../examples/tools/ledger/README.md) | Exact JSON numbers, strict domain validation, running checkpoints, discrepancy reports and installed use |
| Inventory files and report changes | [Inventory guide](FILE_INVENTORY.md), [application](../../examples/tools/inventory/README.md) | Bounded traversal, incremental digests, strict snapshots, deterministic comparison and create-only publication |
| Collect validated catalogue records | [Catalogue guide](CATALOGUE_COLLECTION.md), [application](../../examples/html/catalogue_collector/README.md) | Typed routes, category identity, exact prices, concurrent extraction and deterministic CSV/JSON reports |
| Run configured task sequences | [Developer task guide](DEVELOPER_TASKS.md), [application](../../examples/tools/developer_tools/README.md) | Strict configuration, exact launch inputs, ordered steps, bounded child lifetime and partial-completion reporting |
| Build files using another tool | [Developer tools](../../examples/tools/developer_tools/README.md), [complete guide](DEVELOPER_TOOLS.md) | Sorted serial builds by default; `build --jobs 1..4` uses the public streaming worker pool on the matching post-alpha.20 development toolchain |

The [practical I/O guide](PRACTICAL_IO_EXAMPLES.md) adds complete input/report,
resource-lifetime and public HTML lessons. The formerly internal
[saved-page](../../examples/html/extract_saved_page/README.md),
[query](../../examples/html/query_saved_page/README.md) and
[fragment](../../examples/html/extract_fragment/README.md) projects now declare
public `html/document` dependencies and have source/saved acceptance.

For checked whole-number JSON quantities, use the [stock report](../../examples/io/stock_report/README.md)
and [numeric API](../reference/numeric.md) on the matching development toolchain.

For small JSON programs, start with [round trips](../../examples/json_round_trip.panack),
[configuration decoding](../../examples/json_configuration.panack) and
[explicit limits](../../examples/json_limits.panack). The [worked guide](LANGUAGE_DATA_EXAMPLES.md)
explains them; the [typed HTTP contract](../../examples/network/typed_http/src/contract.panack)
shows the same boundaries inside a larger application.

## Run concurrent tasks

These examples need the matching development compiler, VM and standard library
after alpha.20. Start with the [worker guide](WORKERS.md) for ownership, typed
recovery and cancellation. Public workers run ordinary source handlers;
execution is cooperative within one VM, not multicore CPU execution. The crawler
above supplies its own page-scheduling abstraction over concurrent work.

| Task | Canonical example | What to learn |
| --- | --- | --- |
| Start a task and collect its result | [Scoped worker](../../examples/concurrency/scoped_worker/README.md) | Spawn, join and scope lifetime; prints `42` |
| Read a finite list of files | [Worker map](../../examples/concurrency/mapped_workers/README.md) | Bounded concurrency and typed per-item errors in input order |
| Process a stream while discovery continues | [Streaming pool](../../examples/concurrency/streaming_pool/README.md) | Bounded channels, backpressure, concurrent collection and explicit closure |
| Connect processing stages | [Two-stage pipeline](../../examples/concurrency/two_stage/README.md) | Incremental results and failure cancellation across stages |
| Keep a worker serving requests | [Request/reply](../../examples/concurrency/request_reply/README.md) | Forty request cycles and safe channel reuse |
| Give a stage its own lifetime | [Nested workers](../../examples/concurrency/nested_workers/README.md) | Child scopes, ancestor channel borrowing and cancellation boundaries |
| Overlap external commands | [Process workers](../../examples/concurrency/process_workers/README.md) | Start both commands before joining; host permissions still apply |
| Reconcile a batch of account files | [Ledger worker workflow](LEDGER_BATCH.md), [concurrent developer builds](DEVELOPER_TOOLS.md#concurrent-builds-in-the-development-version) | Compile the ledger once; bounded worker processes produce exact reports with configurable per-file timeouts and partial failure |

The [accepted worker evidence](../roadmap/records/public-worker-pw6-acceptance.md)
is separate from the [pending human examples review](EXAMPLES_REVIEW.md).

## Explore algorithms or VM execution

The [palindrome](../../examples/palindrome.panack) compares scalar values exactly;
[fibonacci](../../examples/fibonacci.panack) contrasts memoisation and iteration.
The [Euler examples](../../examples/README.md#project-euler) are algorithm exercises,
not a substitute for I/O and application guidance. [Lexer foundation](../../examples/lexer_foundation.panack)
shows a small scanner. The [VM guide](VM_GUIDE.md) owns the arithmetic, branch/call
and loop walkthroughs. They explain execution, not the preferred starting point
for an application author.

## For coding agents

Locate a task here, read its canonical source and guide, and check the public
reference before adapting it. Preserve limits, failure handling and cleanup.
Check source and saved-bytecode behaviour for the changed task using its focused
runner; do not treat a successful compile as application acceptance. Record any
missing capability or repeated source lookup with a concrete reproduction.
The [programme](../roadmap/records/idiomatic-panackelty-programme.md) describes
how those observations inform non-alpha readiness; they do not automatically
expand release scope.
