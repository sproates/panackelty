# Stdlib coverage inventory

> Archived delivery record. Status, commands and measurements below describe the
> original work. For current use, start with [the documentation index](../../README.md).

29 November 2026. This inventory accounts for all 69 tracked stdlib source
modules. Existing assertion evidence has been reconciled; the completion
checklist records the selected remaining tests and acceptance work. The [machine-readable inventory](../../STDLIB_COVERAGE_INVENTORY.json)
lists public function declarations, imports and candidate direct test consumers.
References are discovery evidence, not proof that a test runs or asserts the
relevant contract. The evidence tables distinguish asserting tests from discovery
references and source instrumentation. This is not a claim of exhaustive coverage.

## Completion checklist, reconciled 29 November 2026

This is the completed acceptance checklist. The chronological notes below explain
how the evidence was obtained; their older counts and “remaining review” wording
are not additional tasks. The final test batch passes 47 sessions over 68 modules in 41.7 seconds while
bootstrap refresh was also running. The earlier idle-machine result was 37.8
seconds; these are not like-for-like timing comparisons. Its 26 unobserved
functions are not 26 missing tests.

- [x] Reconcile existing assertions with the module inventory. Record the normal
  test evidence below instead of treating missing instrumentation as missing tests.
- [x] **C1: Finish one test batch.** Complete exact diagnostic assertions for
  `filesystem/errors`, `digest/sha256/errors`, `compression/gzip/errors`,
  `network/http_stream/errors`, `network/tcp/errors`, `time/errors` and
  `validation`. Reuse existing assertions; cover each remaining action/reason
  branch, relevant value interpolation and native-detail handling, not every
  Cartesian combination of actions and reasons. Add direct success/consumption
  checks for the retained numeric `filesystem_stage.publish` wrapper and a
  standalone ordinary `process.exit` status check. These are the selected final
  wrapper checks, not a request to instrument all unobserved functions.
- [x] **C2: Final local acceptance.** Run the affected tests after C1, refresh the
  bootstrap for the accumulated compiler attribution fixes, perform applicable
  unchanged-artifact compatibility checks, then run one final `make check` and
  focused collection. Fix actual failures within this scope; do not repeat the
  full run after documentation-only corrections.
- [x] **C3: Integrate and publish evidence.** Core PR #721 merged as `c85039c`; [hosted collection 46209316883](https://github.com/sproates/panackelty/actions/runs/46209316883) passed with 78 sessions over 103 production sources. [Publication 46210239490](https://github.com/sproates/panackelty-coverage/actions/runs/46210239490) passed, including live-file verification. The public source provenance identifies that exact core commit.
  Publisher PR #9 is merged as `381a322`, with 18 local tests and green CI.
  Core full local validation passed in 791 seconds. The hosted stdlib figures
  match the local result, with no unavailable measurements. See the
  [per-module comparison](STDLIB_COVERAGE_RESULTS.md). Collection runs after
  full validation to avoid temporary functional fixtures invalidating its snapshot.

C1 replaces the open-ended instruction to keep finding another stdlib family.
Existing data, State, console, filesystem, process and networking tests remain
required in final validation. No percentage or claim of exhaustive native branch
coverage is an acceptance criterion. A newly discovered product defect must be
reported with a specific disposition, not silently added as another programme.

### Final test batch evidence, 29 November 2026

The error-contract suite passes 358 assertions. The final additions contain 128
literal diagnostic checks covering all six remaining resource-error reason tables
and action/value formatting, plus 38 structured validation diagnostic checks.
They cover singular/plural units, empty and nonempty facts, relation operators,
control-code formatting and one-based positions, ordered failures, empty-string
context and safe fallback text for incomplete public records. Expected strings
are fixed test data, not generated from the implementation during test execution.

The shared legacy filesystem fixture asserts numeric-stage publication preserves
the bytes and consumes aliases; its normal source/bytecode runs pass. The support
suite separately asserts ordinary process.exit returns status 7, produces no
output and never executes the following statement, from source and bytecode.
Fresh collection observes filesystem_stage.publish. No runtime behaviour or API
changed in this final test batch. Existing native fault/cancellation evidence is
retained; renderer tests do not pretend to create native failures.

Bootstrap refresh passed with identical stage 2/3/4 compilers and stdlib artifacts
and output. The new seed includes the earlier attribution/inventory corrections.
Unchanged-program native-oracle artifact checks pass; the refreshed seed is
byte-identical to the candidate used for the focused tests.
The final full suite passed in 791 seconds, including unit, bootstrap, functional,
release smoke and quick start. The historical timing warning remains informational;
concurrent development collection means this is not an isolated performance trial.
The stable integrated collection passed its policy. Its first render destination
already existed, so complete raw sessions and assertions were revalidated and the
report rendered to a fresh directory without rerunning tests. This remains a
development report; hosted exact-commit collection/publication is still required.

### Existing evidence that does not need duplicate tests

| Family | Evidence retained for acceptance |
| --- | --- |
| Core, collections, bytes, paths and UTF-8 | `stdlib_unit`, `stdlib_compatibility_unit`, `encoding_values.sh`, and the collections/core_methods/host_types/stdlib functional fixtures with exact expected outputs; native collection and value contracts remain in `make check`. |
| Digest and gzip, including compatibility wrappers | Shared cpu_resources/resource_errors fixtures, literal SHA-256 vectors, member consumption/output-limit/lifetime assertions, and the existing cpu-resources allocation-failure selector. Remaining prose branches are C1. |
| State | Completed operation matrix below: aliases, snapshots, contention, cancellation, rollback, payload/effect restrictions and cached caller rejection. |
| Console | Completed operation matrix below: exact streams, input/EOF, byte boundaries, cancellation, closed descriptors and allocation failures. |
| Filesystem | Shared canonical, confined, staging and legacy fixtures; `root_read.c` cancellation/temporary cleanup; `filesystem_stage_native.c` committed replacement, conflicting targets, symlink/renamed-parent rejection, abandoned stages and post-publication cleanup failures. Remaining diagnostic branches and numeric publish forwarding are C1. |
| HTTP and TCP | Existing peer/source/bytecode fixtures, routed parser/socket fixtures, `http_package.sh` contextual listeners and the network-io native contracts. Remaining diagnostic branches are C1. |
| Time and environment | `async_stdlib.sh`, domain_errors, host_runtime_unit and host-types fixtures assert conversions, zero/negative/excessive waits, monotonic clock results and present/empty/missing environment values. Remaining timer prose branches are C1. |
| Process and host compatibility | domain_errors, host_runtime_unit, continuous_service.sh, stdlib_support.sh and native process I/O/fault tests assert execution, exact environment, timeout/output limits, binary streams, exit status, nested execution and descendant cleanup. Ordinary process.exit gets a direct wrapper check in C1. |
| Testing helpers | Shared testing_support fixture checks discovery/workspace cleanup, process match/mismatch, captured reports and failed capture preserving an existing file; library_commands/library_reports fixtures check comparison reasons and exact reporting. The compatibility suite checks all pure assertion helpers. |
| Validation | domain_constraints functional fixture checks structured failures and rendered output with its saved transcript. C1 closes remaining rendering branch assertions; it does not reopen validated-domain-type language design. |
| Re-exports | Prelude import/dispatch functional cases and runtime/bytecode nested source/bytecode assertions. Declaration-only modules do not require artificial executable probes. |

### Measurement limitations retained at completion

Exact-environment subprocess tests remain normal asserting tests outside the
focused collection: injecting a coverage ticket would violate their contract.
Testing subprocess and nested-bytecode fixtures also retain their normal tests;
registering their child plans is not required for this test-improvement task.
Reports must label these paths unobserved by this collector and link the separate
test evidence, rather than imply that zero observations means untested behaviour.
Native allocation, cancellation and fault tests provide separate behavioural
evidence, not Panack source hit counts. The declaration-only runtime/bytecode
module stays in the inventory with no executable denominator.

These limitations must be visible in the published report. Do not weaken the
complete-session reader, change process environments or launch a general coverage
redesign to remove them. If the existing publication contract cannot represent
this distinction, C3 must report that concrete blocker before broadening scope.

## Measurement investigation

The published baseline contains 138 unavailable stdlib lines:

| Module | Lines | Evidence |
| --- | ---: | --- |
| core.panack | 97 | Inventory function names use `$owned$…`; emitted core methods use `$core_$owned$…`. The current association helper uses the general symbol rule instead of the callable rule. A focused correction recovered 44 lines in the existing 42-assertion stdlib unit suite; unused methods can still remain un-emitted. |
| testing_commands.panack | 29 | Retained plans have function associations but mode 5 for one or more expressions on each affected line: no unique source probe. These are not proof of absent tests. |
| filesystem.panack | 6 | Same mode-5 association limitation. |
| process.panack | 5 | Same mode-5 association limitation. |
| time.panack | 1 | Same mode-5 association limitation. |

A diagnostic exporter found 66 mode-5 items in the scope fixture, all with zero
matching probes and all receiver items. Their source text is an imported namespace
qualifier (for example `errors`, `std_testing` or `std_process`), which is resolved
at compile time. These include the remaining 41 unavailable baseline lines.
The candidate inventory now records these as explicit `namespace-qualifier`
exclusions. It uses the compiler's namespace resolution and tracks lexical bindings,
so parameters, local declarations, anonymous-function parameters, match bindings
and loop variables remain executable receivers when they shadow an import.
The original source IDs and spans remain visible; no hit counts are invented.
Coverage attribution advances only at function declarations, so an exclusion
inside a function cannot disrupt the following functions.

The core-method correction uses the existing callable-symbol rule shared by
emission. Focused candidate validation now passes:

- 30 inventory assertions, including namespaces, re-exports, enum constructors,
  lexical shadowing and scope restoration.
- Two-path CLI/exporter parity for 746 items per path, with independent execution
  assertions for a core method and a receiver that shadows a namespace.
- Plan-cache integration with four distinct fresh sessions.
- All 15 reader tests and the existing 42-assertion stdlib unit suite.

Re-exporting the scope fixture classifies all 66 namespace qualifiers explicitly:
filesystem 15, filesystem/legacy 14, process 6, testing_commands 30 and time 1.
There are no remaining mode-5 probe associations in that fixture's stdlib sources.
Un-emitted functions remain unavailable. These results explain measurement defects;
they are not additional behavioural tests or a new whole-stdlib coverage result.
Full validation, bootstrap refresh and integration remain outstanding.

## Filesystem compatibility adapters

The shared `filesystem_legacy` fixture runs the same assertions in ordinary and
async modes, from source and saved bytecode in `async_filesystem_general.sh`, and
in the focused collector. All 14 public functions in each adapter are exercised.

| Operations | Assertions |
| --- | --- |
| create_temp_directory, temp_directory, create_temp_file, temp_file | Distinct resources, initially empty files, successful removal. |
| write, read, metadata | Exact binary bytes including NUL and 255; regular-file kind and byte size; empty contents; oversized read limit and missing-file errors. |
| read_chunk | Exact offset bytes, EOF at and beyond the file end, oversized chunk rejection with the original operation and code. |
| write_atomic | Replacement contents and truncation to empty; directory listing contains no leftover temporary file. |
| list_directory | Two distinct relative child names resolving to the created files, then an empty directory after removal. |
| create_directory, remove_directory, remove_file | Directory kind, nonempty-directory rejection, successful cleanup and missing-file read after removal. |
| directories_overlap | Separate directories do not overlap; parent/child overlap in both argument orders. |

For oversized chunks, ordinary execution preserves `filesystem_error` from the
native EINVAL result, while async preflight returns `out_of_range`. The test
asserts each existing result separately. It does not change or normalise the API.
Fresh collection passes 47 sessions over 68 modules in 37.8 seconds.
These wrapper checks supplement the existing native filesystem tests; they do not
establish complete permission, cancellation or allocation-failure coverage.

## Reviewed assertions: bytes, paths and checked UTF-8

[encoding_values.sh](../../../tests/encoding_values.sh), registered in `make check`,
runs the same asserting fixture from source and saved bytecode. Its trap fixtures
also require a VM trap, rather than merely any nonzero result.

| Operation | Existing assertions | Remaining gaps or collection work |
| --- | --- | --- |
| `encoding/utf8.decode` | Empty and multilingual text; valid scalar boundaries; all 256 single-byte inputs; all six error kinds; first-error offsets, including a multibyte prefix. | Move the existing fixture into measured collection without losing its assertions. Native validation still needs its own coverage evidence. |
| `Utf8Error.render` | Exact messages and zero-based offsets for all six error kinds. | Five missing rendering assertions added to the shared fixture. |
| `Bytes.len` | Agrees with `length`; explicit empty, ASCII and multibyte byte counts. | Independent length assertions added to the shared fixture. |
| `Bytes.slice`, `bytes.slice` | Whole and empty slices, method/free-function agreement, reversed and excessive bounds trap. | Independent expected `bc` byte sequence now asserted for both the method and free function. |
| `Path.parent` | Agrees with `directory` for root, current, relative, absolute, trailing-slash and repeated-separator forms. | Existing host-types functional expectations independently cover directory results. Include both fixtures when collecting. |

This is a partial assertion review, not completion of SCV1. The remaining public
operations, re-exports and native contracts still need the same review.

## Focused collection pilot

Run the current forty-seven-case batch without compiler self-compilation:

```sh
node scripts/stdlib_coverage.cjs build/stdlib-coverage-report build/compiler/candidate.bc
```

Build the native peers with `make build/vm/http_fixture build/vm/http_client build/vm/tcp_client` if absent.
Collection now needs localhost socket access. The collector starts an independent
native peer on a dynamically allocated port and reaps it on success or failure;
its executable and source hashes are retained with the other inputs. No public
network service is used. Startup failure, invalid ports, timeout and cleanup after
an assertion failure have harness regression tests.

Omit the compiler argument to use the checked-in bootstrap compiler. The collector
compiles the exporter from current sources, generates fresh plans and executes
fresh sessions. It currently has no preparation cache. The initial nine-case collection
took 12 seconds; the latest forty-seven-case batch took 37.8 seconds.
These are local measurements on one Mac, not a performance guarantee.

The [batch manifest](../../../tests/source_coverage/stdlib.json) fixes the forty-seven cases and
68 included source modules. The remaining module, `runtime/bytecode`, contains
only a re-export; its nested-execution contract is checked outside this batch. Module membership must match the actual compiler plans; all 69 modules must
still match the inventory. Output assertions, complete sessions, source snapshots,
compiler identity and VM identity are checked. Unexpected child executions are
rejected. Server fixtures admit exact counts for their handlers/readiness callback;
Panack child-process collection has not yet been integrated into this pilot.

The JSON report uses a distinct development schema and `publishable: false`.
It cannot pass the existing publication gate. Raw plans, sessions and stdout remain
in the reported build directory for diagnosis. This is separate evidence from the
published baseline; their percentages must not be compared as identical scope.

| Existing test reused | Assertions retained | Collection evidence and remaining review |
| --- | --- | --- |
| `stdlib_unit` | 42 sorting, suffix, Option/Result, owner-dispatch and duration assertions. | All assertions execute under coverage. Broader core contracts still need review. |
| `encoding_values` | UTF-8 classification, offsets, byte/path methods and exact output. | Checked decoder and rendering measured; the five previously untested error-rendering branches now execute. Bounds/decode trap cases remain in the normal shell test, outside this successful-session batch. |
| `async_stdlib` | Sleep bounds, duration conversion, present/empty/missing environment values, argument forwarding, monotonic clock reads and stdout. | Existing async assertions execute under coverage. Effect-rejection cases remain in the normal shell test. |
| State ordinary/async/captures/recursive fixtures | Retained updates and reads, aliases versus distinct cells, captured cell state, generic payload recursion. | All three ordinary and three async wrapper functions execute. Recursive fixture is a successful-execution check; cancellation, contention, rejection and native behaviour need their separate existing tests reviewed. |
| Error contract unit suite | 192 assertions for HTTP, TCP, process, digest, gzip, timer and console error conversion, boundary classification, preserved operation/native details, successful values and selected diagnostic messages. | No host failure is fabricated as runtime evidence: converters are tested directly; native failure injection remains separate. |
| Filesystem errors ordinary/async | Missing paths, path kinds, limits, confinement, staging conflicts/stale handles, native details, compatibility and exact messages. | Three added assertions check destination/staged-content preservation on failed publication and directory removal after discard. |
| Resource errors ordinary/async | Oversized chunks, corrupted/truncated gzip, retry after rejected arguments, stopped/closed handles, quota exhaustion, preserved native details and exact messages. | Existing assertions now execute under coverage. |
| HTTP streaming ordinary/async | Complete raw response bytes, bounded chunks, repeated EOF, successful close, alias invalidation, invalid timeout categories/context, response-limit category/context and successful cleanup. | Same fixture runs in the normal source/bytecode suite. The native peer is separate from Panack child execution; it does not weaken child-session completeness checks. TLS, handler yielding and effect rejection remain in their normal tests. |
| Testing filesystem/reporting ordinary/async | Workspace creation, sorted directory discovery, refusal to remove nonempty directories, cleanup and exact reporting output. | Four new assertions cover empty discovery, file-versus-directory errors and empty reporting. Subprocess assertions run in the full normal suite, but the measured selection explicitly excludes them. Imported process modules remain in the denominator; inclusion is not evidence their operations executed. |
| Functional domain constraints, core methods and host types | Existing saved expected output for validation failures/success, core dispatch, paths, durations and clock values. | Existing functional fixtures and their exact stdout files are reused without duplicating their expectations. |
| CPU resources ordinary/async | Digest updates and finish, close-after-finish, update-after-close; gzip member consumption, output bounds, finished decoder and repeated close. | All four async digest wrapper functions execute. Resource-error tests are now included; cancellation and native fault tests remain separate. Three added known-vector checks now assert literal SHA-256 digests for one-shot abc, one-shot empty input and a fresh streaming context. The streamed abc result is also checked against the verified one-shot result. |

The ordinary test scripts and coverage collector share the extracted fixture files
and resource preparation script. Existing source/bytecode, disassembly, traps and
compile-time rejection checks remain in the normal scripts. Ten new assertions
close the first identified UTF-8-rendering and byte-value gaps; no existing assertion
has been removed. The scripts were rerun after extraction. The second batch adds 53 direct error-contract assertions and three filesystem-state assertions. The third adds four testing-helper assertions; its full ordinary/async source and bytecode suite also passes.

### Exact-environment process limitation

The ordinary domain-error suite passes its output assertions but its coverage
record is rejected as `Partial or gapped collection`. It uses
`ProcessEnvironment.ExactEnvironment`, so the VM deliberately does not inject
`PANACK_COVERAGE_TICKET` and marks the child unobserved. Both ordinary
(`src/vm/host_capabilities.c`) and async (`src/vm/process_async.c`) implementations
preserve this contract. The reader's rejection is unchanged.

Both domain-error variants are explicitly listed in the batch's omissions, with
this reason. The testing-helper subprocess sections are also explicitly omitted
until child execution registration is integrated; their normal assertions are retained. [domain_errors.sh](../../../tests/domain_errors.sh) still runs their complete
source/bytecode assertions in normal validation, using the same extracted fixture.
No VM behaviour, process environment or coverage completeness rule was changed to
admit them. Direct console/timer error-contract tests supply narrower measured
evidence; they do not replace process execution tests. This limitation needs an
explicit collection design or retained measurement exclusion before SCV2 closes.

## Reviewed networking contracts

The new error-contract cases check conversion directly. They do not manufacture
DNS, TLS or socket failures and call them native test evidence.

| Public operations | Asserting evidence | Remaining work |
| --- | --- | --- |
| HTTP errors: `convert` | All 18 recognised native categories, both exact text and newline-delimited native details; each category rejects a similar prefix. Operation, native detail and empty-byte success are preserved. Existing host-runtime cases cover unknown text. | No remaining classification category gap found; native causes remain the transport tests' responsibility. |
| HTTP errors: `render` | Exact incomplete-response warning added; TLS details and invalid arguments are checked by `http_stream_errors.sh`. | Audit remaining action/reason combinations before marking rendering complete. |
| TCP errors: `convert` | All 24 recognised native texts mapped to expected categories and retained exchange context. Bounded/streaming server and read-chunk contexts are preserved. Identical native text remains ambiguous for continuous-service and client callbacks. Existing host-runtime cases cover unknown text and successful conversion. | Remaining rendering categories still need review. |
| TCP errors: `configuration`, `outcomes` | Zero-valued success, duration failure details, empty outcomes, mixed success/failure ordering, callback/native ambiguity and outer server failure. | These are wrapper assertions, not cancellation or socket-lifecycle evidence. |
| TCP errors: `render` | Exact exchange context, duration/limit and unsafe-retry warning. | Remaining action/reason combinations need review. |
| TCP async: `exchange`, `serve_bounded`, `serve_stream`, `serve`, `read_chunk` | Shared `tcp_limits.panack` exercises negative, zero, sub-millisecond and excessive durations, valid boundary durations and invalid-address errors. Existing `tcp_canonical.sh` checks real loopback exchange and all three server forms in source and bytecode. | Limit, exchange and all three server success fixtures are measured, including streaming reads and continuous-service readiness. All TCP wrapper functions execute; this is not complete branch coverage. |

Native cancellation/lifecycle assertions already exist in
`tests/unit/vm/http.c`, `tests/unit/vm/tcp.c` and
`tests/unit/vm/tcp_server.c`. Their existence is recorded here, not counted as a
fresh execution or proof of complete native coverage. This batch adds 87 network
error-contract assertions and reuses the prelude and async-await functional
fixtures with their saved expected output. The prelude has declarations only;
its presence does not imply executable lines needing hits.

The 140-assertion error suite, 22-session collection, collector regression tests
and documentation checks passed. The full TCP canonical suite passed against
local peers in source and saved-bytecode modes, including callback error
preservation. The extracted duration fixture is byte-identical to its original.

### HTTP streaming follow-up

The shared fixture previously accepted any response longer than 50 bytes and
several failures of any kind. It now also asserts the complete expected response,
checks the error category and operation for closed aliases, invalid timeouts and
response limits, and requires close to succeed after exceeding the response limit.
Both ordinary and async variants run in coverage. The complete normal suite passes
from source and saved bytecode, including effect rejection and a handler yielding
to another handler. Native cancellation remains covered separately by the VM tests;
this batch does not claim to have rerun those native tests.

### Native networking assertion review

The focused `build/vm/test_modules network-io` selector runs the existing TCP,
TCP server, HTTP transport and HTTP state contracts without unrelated VM suites.
It passes locally with loopback sockets. These are native behavioural assertions,
not stdlib source coverage or evidence that every native branch executes.

| Public contract | Native assertion evidence |
| --- | --- |
| TCP exchange and cancellation | `tests/unit/vm/tcp.c`: binary response assembled from partial writes, request half-close, a fast exchange progressing beside a stalled one, timeout, 32 cancellation/peer-EOF cases, invalid arguments/IPv4 addresses and forged-effect rejection. |
| Bounded TCP serving | `tests/unit/vm/tcp_server.c`: binary echo, empty requests, slot reuse while another client stalls, request/response limits, client/admission deadlines, conflicting listeners, drain/destruction closing sockets, and malformed/trapping/endless handlers. |
| Streaming TCP and `read_chunk` | The streaming cases reply before the peer half-closes, enforce request limits and reject chunk sizes 0 and 16385. Reading without the server service traps. The request-limit assertion now checks the exact failure text, rather than its length alone. |
| Continuous TCP service | 300 successful clients followed by a stopped waiting client produce an exact summary of 301 accepted, 300 succeeded and one failed. Explicit stop also terminates an endless readiness callback. Retained callback tests check captured context lifetime. |
| HTTP streaming and cancellation | `tests/unit/vm/http.c`: exact 32 MiB content in bounded chunks, response-limit rejection, deadline/readiness races, cancellation during plain/TLS connection setup, typed delivery and cancellation, malformed arguments, owner isolation and stale handles. |
| HTTP stream lifetime errors | Eight strengthened assertions distinguish invalid owner/forged/cancelled handles, competing reads/close while busy, and an ended invocation. Each now checks exact error text, so an unrelated failure cannot satisfy it. |
| Routed HTTP state and response ownership | `tests/unit/vm/http_state.c`: duplicate routes retain the first handler, closed registration fails, invalid endpoint/port bounds, forged state rejection, retained route captures, single response commit, and ended-writer rejection. |

Seven new Panack assertions preserve HTTP read/close context and TCP operation
context, including callback ambiguity. The error suite passes 192 assertions.
Fresh collection passes all 37 sessions over 68 modules in 26.6 seconds locally.
The HTTP connection/body wrapper mapping was addressed below; complete diagnostic
rendering review remains outstanding. Native
fault-injection coverage is separate from this successful focused run.
No product code changed. The selector only exposes existing test groups; the new
assertions add negligible work to those groups. Public documentation and website
behaviour are unchanged.

### Additional peer and collection evidence

The shared HTTP transport fixture now uses the same independent peer for raw TCP
exchange. It checks the complete response bytes at the exact response-size limit,
the typed error and operation context when the limit is too small, and a fresh
successful exchange after that failure. These assertions pass in source and saved
bytecode alongside the existing stream lifetime and handler-yield checks. The
async fixture executes them under coverage as well; no additional peer or service
is needed. TCP does not interpret the HTTP response.

The existing `collections` and `stdlib` functional fixtures are now measured with
their unchanged expected-output files. They cover persistent collection snapshots,
mutation during iteration, sorting, map/set access, UTF-8 operations, Option/Result
values and prelude environment access. Collection explicitly removes the fixture's
environment key, matching its expected missing-value result. A run with that key
set in the parent environment still passes. These are newly measured existing
assertions, not newly implemented collection behaviour.

The expanded 39-session batch passes over the same 68 modules in 30.0 seconds
locally. All eight collector regression groups pass. No product code or website
claims changed. Server collection was addressed in the following batch; other
operation-review gaps stay open.

### TCP server collection

Bounded, streaming and continuous fixtures now share one template and preparation
script between `tcp_canonical.sh` and coverage. Their existing assertions and
independent native client are retained: concurrent binary/empty requests, streaming
response before client EOF, and the continuous service summary/readiness port.
The complete normal source/bytecode suite passes after extraction.

Collection requires exactly three execution records for bounded serving, two for
streaming, and three for continuous serving. These comprise the root and its
expected handlers/readiness callback. Missing or extra records fail admission.
The reader now recognises the existing VM `server-ready` child kind; a regression
checks acceptance with complete records, rejects it as a root kind, rejects an
unknown child kind and rejects a missing child record. No VM format changed.

The server/client runner enforces deadlines, checks client exit and output, sends
SIGTERM for normal continuous-service shutdown, and reaps both children on every
exit path. Tests cover finite/continuous success, client failure, unexpected client
output and server timeout. All 25 reader/collector regression tests pass.

Fresh collection passes 42 sessions over 68 modules in 28.9 seconds locally.
Every function in the canonical TCP wrapper, retained TCP adapters and TCP error
module is observed. Remaining zero branches and unrelated operation gaps stay
visible; no whole slice is accepted. The result remains development evidence.
Changes affect tests and collection only, with no compiler rebuild or website
change required for this batch. Final full validation remains outstanding.

### Routed HTTP collection and exit finalisation

The existing package `parser_test`, `routed_test` and `routed_socket_test` fixtures
now run under collection without changing their programs. The socket fixture uses
the existing native client's 35 table requests and three fragmented-body requests.
Collection requires the root plus all 38 handler records, exact readiness stdout
and all eight expected diagnostics. Deliberate handler traps are retained as
trapped records; no terminal or counter-integrity check is relaxed.

| HTTP runtime operations | Asserting evidence |
| --- | --- |
| context, setup_error, invalid_route, register, bytes_slice | Measured routing-policy fixture checks contextual values, duplicate routes/fallbacks, invalid endpoints/routes and response/header/body boundaries. |
| writer_get_status, writer_get_headers, writer_reject, writer_status, writer_headers, writer_commit | Measured socket fixture checks response status/headers/body, rejected oversized or invalid responses, empty 204/304 responses, missing sends and failures after a committed response. |
| connection_writer, connection_routes, connection_fallback, connection_admit, connection_invoke | Measured requests check routing, case-sensitive paths, method rejection, body echo and handler failure isolation. |
| body, body_size, body_append, connection_continue | Measured fixed-length/chunked bodies, fragmented writes, 100-continue, malformed framing and body limits. |
| listen_ordinary, close, destroy | Socket and existing lifecycle collection cover serving and shutdown; lifecycle assertions retain invalid/repeated operations and port reuse. |
| listen_contextual | Still unobserved in this batch. The existing `http_package.sh` contextual source/bytecode examples assert responses through this wrapper. The native writer/typed-invocation fixture was rerun and verifies context 42 reaches the handler, but is not a measured invocation of this wrapper. |

All HTTP runtime wrapper functions except `listen_contextual` now execute in the
development batch. The nine-scenario native writer fixture also passes, including
header replacement, repeated send/status mutation, invalid responses and retained
first-response bytes. Existence of these assertions is not complete branch coverage.

This integration exposed a VM coverage lifecycle defect: explicit exit bypassed
`main`'s final coverage write. Graceful routed HTTP shutdown therefore left all
handler records but no sealed root record. The explicit-exit path now finalises
its invocation and any suspended bytecode parents before exiting. Native regressions
verify root/nested sealing and unchanged exit statuses 0 and 7. A write failure
still reports incomplete coverage; the reader still rejects missing records.
The change adds no work during ordinary execution and only walks invocation parents
at process exit. No compiler rebuild or bytecode-format change was needed.

All 45 collection cases pass over 68 modules in 34.8 seconds locally, including
the complete HTTP session. The 25 reader/collector regressions and documentation
checks pass. The native fix still requires the branch's final full validation;
this is not a published coverage result or completion of the whole programme.
No website change is needed because public APIs and ordinary program exit statuses
are unchanged.

## Reviewed compatibility operations

| Module and public operations | Direct assertion evidence | Remaining review |
| --- | --- | --- |
| `compiler_paths`: join, parent, suffix, is_absolute, with_suffix, resolve | Seventeen cases cover relative/absolute joins, parent traversal, trailing separators, hidden files, directory dots, replacement/removal of suffixes, empty input and lexical absolute resolution. | Relative resolution depends on the working directory; existing CLI tests exercise it, but this direct suite does not yet assert it. NUL traps remain in native/host tests. |
| `compiler_files`: exists, read_text, read_file_bytes, write_file_bytes | Missing/existing files, multilingual UTF-8 text, exact binary bytes including NUL/invalid UTF-8, overwrite/truncation and cleanup. | Trapping missing/unreadable/invalid-UTF-8 cases remain in `cli_environment_files` and host-runtime tests; they are not measured as successful sessions here. |
| `digest`: sha256_open, update, finish, close | Literal empty/abc SHA-256 vectors, update success, consumed handles after finish/close. | Native unsupported-host, exhaustion and injected failures still need their existing assertions mapped. Typed-resource error conversion is measured separately. |

The compatibility suite has 38 assertions and is registered in normal runtime
probes as well as focused collection. The typed digest fixture adds three literal
known-vector assertions in each ordinary/async run. Its complete normal
source/bytecode, ownership and effect-rejection suite passes. These additions
strengthen assertions; they do not change product behaviour.

### Remaining adapter collection

The retained `stdlib/gzip` adapter now has eight direct assertions in the shared
ordinary resource fixture. They verify exact `hello` bytes, complete input
consumption and finished state at the five-byte output limit; rejection after
completion; successful close; rejection of closed handles for both close and
step; output-limit failure at four bytes with successful cleanup; and rejection
of a decoder limit above 256 MiB. This adapter has no async API; the existing typed
ordinary/async assertions remain unchanged. All source/bytecode and effect checks
in `cpu_resources.sh` pass, and all three legacy gzip wrapper functions execute
under coverage.

Six compatibility assertions check `testing.expect`, `equal_nat` and `equal_str`:
success retains the supplied name, failure retains an empty reason, and unequal
natural/text values produce the expected message with actual and expected values
in the correct order. The compatibility suite passes all 38 assertions. Existing
reporting fixtures separately check pass/fail counts and exact output. Every
function in `stdlib/testing` is now observed; subprocess testing helpers retain
their separate measurement limitations.

The new `build/fault/test_faults cpu-resources` selector reuses the existing
SHA-256 and typed digest/gzip allocation sweeps. They pass with no live tracked
allocations, including resource values surviving teardown of their invocation
table. These are VM allocation-failure checks, not injected OpenSSL/zlib internal
failures or whole-native coverage. No duplicate sweep implementation was added.

Fresh collection passes 45 sessions over 68 modules in 35.2 seconds. This batch
changes tests only, with no product, compiler, website or API change. Final full
validation of the accumulated branch remains outstanding.

The shared host-capabilities link fixture retains its sixteen expected output
lines: relative and dangling links, ancestor-symlink/traversal rejection, duplicate
links, cleanup and closed handles. The original complete host-capabilities test
still passes its unchanged expected output from source and saved bytecode.

The HTTP fixture now also checks the retained raw adapters. Blocking streaming
asserts exact response bytes, bounded chunks, repeated EOF, close, stale handles
and invalid deadlines. Async exchange asserts exact response bytes and invalid
deadlines. The full ordinary/async source/bytecode HTTP suite passes.

The existing routed lifecycle fixture now runs under coverage using its own
package source root and a dynamically reserved local port. Its assertions cover
invalid setup, duplicate routes, repeated listen/close/destroy, a conflicting
listener and reusing the port after shutdown. Writer, connection and body
operations still need mapping to the existing native and routed-socket tests;
importing the module does not establish those operations executed.

All executable stdlib modules are now represented in this batch's plans, but many
operations remain unexecuted or require native evidence. The only module outside
the batch is `runtime/bytecode`, a declaration-only re-export of `host.run`.
`stdlib_support.sh` retains its source/bytecode nested argument/output assertions
and async rejection test. Measuring nested execution needs registered child plans;
no local runtime lines or execution percentage are invented for the re-export.

## State contract matrix

This review covers both `state` and `state/async`. All six wrapper functions
execute in the focused batch. Scheduling and payload enforcement belong to the
VM, so wrapper hits alone are not the acceptance evidence.

| Operations and risk | Existing asserting evidence | Review outcome |
| --- | --- | --- |
| create: initial value, distinct cells, shared aliases | Ordinary/async fixtures; native `creation_effects` and `reservations_preserve_snapshots`. | No additional gap identified. |
| read: retained immutable snapshot and subsequent value | Source fixtures; native snapshot assertions before/after commit and queued-reader result assertions. | No additional gap identified. |
| update: transformation and captured immutable data | Ordinary/async/captures fixtures; native `captured_transforms_and_payload_rejection`. | No additional gap identified. |
| contention and independent-cell progress | Native `scheduler_reservations` advances exact instruction boundaries, queues a reader/updater and verifies an unrelated cell progresses. | Existing deterministic test is preferable to a timing-based duplicate. |
| cancellation/trap before commit and cancellation after commit | Native scheduler modes verify the resulting value, waiter/reader progress and released references. `deadlines_release_cells` verifies deadline cancellation. | No additional gap identified. |
| invalid handles, effects and payloads | Native invalid-handle, forged-effect, payload-sealing and collection-key tests; compile-time rejection fixtures. | Both static rejection and forged-bytecode enforcement have evidence. |
| cached generic callers cannot bypass payload rules | `state_cells.sh` checks cold/warm bytecode equality, code reuse and rejection after a caller edit. | Existing test passed unchanged. |

Fresh verification: `build/vm/test_modules state-cells` and the complete
`tests/state_cells.sh` passed using the candidate compiler. No extra State tests
were needed. This closes the State portion of the operation review, not SCV1 as a
whole and not a claim of complete native line coverage.

## Process contract review

The error suite adds 29 direct assertions. Conversion covers every current error
category, all recognised host-failure codes, unknown-code preservation, zero and
negative timeouts, the 365-day boundary, and a positive timeout that really means
`TimedOut`. Representation conversion preserves binary stdout/stderr, nonzero
exit status and signal precedence. An exact timeout rendering assertion includes
secret arguments/input/environment in the command and confirms they do not appear
in the diagnostic.

The native exact-environment isolation test and both ordinary/async domain-error
source/bytecode suites passed again. These establish real process behaviour
outside coverage; the converter tests do not replace them. Exact-environment
execution remains excluded from measured sessions because adding an instrumentation
variable would violate its contract. Focused native process I/O and fault selectors
rerun the existing VM tests: environment snapshotting, worker exhaustion,
direct-child cancellation/reaping, timeout, allocation failures and injected
pthread/pipe/fork/poll/read failures all pass.

An added native regression starts a descendant that holds a FIFO reader open.
The test retains the writer, preventing EOF from independently ending the child.
Cancellation, timeout and output-limit termination each leave no FIFO reader and
no active async process worker. The timeout and output-limit cases also assert
their error codes. This tests descendant resource cleanup through the async
adapter and shared native process implementation; it does not measure subprocess
Panack source coverage or claim cleanup of descendants that escape the process
group. The focused `process-io` suite passes. Runtime code is unchanged; the test
adds one three-second timeout case, with bounded readiness and cleanup waits.
There is no website impact because the public API and behaviour are unchanged.
The remaining ten process diagnostic categories now have exact-message assertions. Together with existing timeout, output-limit and launch-error assertions, every current rendering category is checked. Execution evidence remains a separate review.

## Filesystem operation review

Six ordinary/async fixture variants were extracted from
`tests/async_filesystem_general.sh` and are shared with collection. The normal
script still runs all source/bytecode and numeric-handle rejection checks. The
ordinary general fixture retains its narrower original scope; the async fixture
also exercises metadata, listing, bounds and failure paths.

| Operations and risk | Evidence now measured | Native or remaining evidence |
| --- | --- | --- |
| Temporary files/directories, read/write, metadata, listing and removal | General fixtures assert payload bytes, size/kind, listing counts, missing-file errors and cleanup. | `temporary_contracts` verifies abandoned/cancelled creation leaves no unreported object. |
| Atomic write and chunk reads | Exact `cde` slice after writing `abcdef`; EOF beyond the end and excessive chunk limit in async fixture. | Atomic publication/failure semantics need their remaining native/package-test mapping; success alone does not establish crash durability. |
| Directory overlap | Same directory, nested directory, newly added disjoint siblings and reverse ancestor ordering. | Both ordinary and async new assertions pass. |
| Confined root identity, read and read_link | Identity matches the read result; exact file/link bytes; permitted internal symlink; escape/traversal rejection. | Native root tests cover physical aliases and escaping/racing links; shared async contracts check completion/cancellation. |
| Staging create/path/directory/symlink/write/publish/discard | Successful CreateOnly, conflict, ReplaceExisting payload, alias consumption and discard, alongside the existing typed-error fixture. | `stage_creation_contracts` checks unaccepted stages are removed. `stage_cancelled_publication` verifies cancellation does not undo a committed rename. |

The focused `build/vm/test_modules filesystem-root` selector now includes the
existing `root_read_contracts` suite. It passes, as do the complete filesystem
source/bytecode script and the expanded source collection. No new native test
logic or product behaviour was added. The two overlap assertions run in each
ordinary/async general fixture; the rest is existing test evidence now measured.
The current completion checklist supersedes this earlier open review: legacy
forwards now have shared assertions and native failure evidence is mapped above.
The selected remaining filesystem checks are in C1.

## Console operation and diagnostic review

The shared ordinary/async console fixtures now run under coverage. Collection
supplies the exact binary stdin bytes from the manifest, checks stderr separately
from stdout, and records hashes for all three streams. Unexpected stderr now
fails any case that does not declare expected stderr. Regression tests reject
malformed input encoding and missing/extra diagnostic output.

| Operations and risk | Asserting evidence | Review outcome |
| --- | --- | --- |
| write, write_line, write_error, write_error_line | Exact separate output/error streams, empty text, Unicode and newline behaviour in source, bytecode and collection. Native checked-output tests also preserve embedded NUL bytes. | Success, stream separation and actual 16384/16385-byte native boundary reviewed. Optional newline is outside the byte limit; rejection emits no prefix or newline. |
| read | Exact binary data including NUL and invalid UTF-8 bytes, nonempty chunks within the requested bound, repeated EOF, invalid limits. | Both wrappers execute in collection. Normal source/bytecode tests retain maximum-size regular-file reads, closed stdin and legacy line-buffer interaction. |
| busy, cancellation and recovery | Native console input tests reject a second reader, cancel a waiting read and verify the next read receives the original bytes; race cases repeat cancellation. | Focused native console contracts passed. |
| allocation failure and ownership | Existing console read/write fault sweeps verify recovery, remaining input and worker/reference/descriptor cleanup. | Added a focused `console-io` selector to the fault executable; both sweeps passed. No native product code changed. |
| error conversion and rendering | Existing category/context tests plus six new exact renderings. Together they cover all seven reasons, five operation labels and zero/nonzero host error-number suffixes. | Console diagnostic review complete for the current contract. |

Fresh checks: `console.sh`, `console_input.sh`, native console contracts,
console allocation-failure sweeps, the 185-assertion error suite, collector
regressions and complete focused collection all passed. Existing tests were
extracted, not replaced by weaker smoke tests. Input boundary/closed-descriptor
cases remain in normal validation rather than being claimed as measured sessions.

### Console boundary follow-up

The native suite now tests all four output forms, both ordinary and async, with
16384-byte and 16385-byte UTF-8 messages. The payload uses two-byte characters so
a character-count mistake cannot pass. Every accepted result has exact bytes and
the correct optional newline; every rejection has the expected native category
and emits zero bytes. No workers remain afterwards. The shared Panack fixture
also checks all four oversized-operation categories/context before its successful
small writes, proving subsequent output still works.

The full console source/bytecode suite and native contracts pass. This closes the
identified console size-boundary gap and the canonical console operation review.
The process I/O and allocation-fault selectors also pass. These selectors expose
existing tests for focused use; they do not change runtime behaviour.

## Module accounting

“Direct consumers” counts source references, including fixtures; zero does not
mean untested because imports can be transitive and core is loaded implicitly.

| Module | Published measurement | Direct consumers | Declared public functions |
| --- | --- | ---: | ---: |
| [async_filesystem](../../../src/stdlib/async_filesystem.panack) | unmeasured | 0 | 2 |
| [async_host](../../../src/stdlib/async_host.panack) | unmeasured | 4 | 4 |
| [bounded_filesystem](../../../src/stdlib/bounded_filesystem.panack) | unmeasured | 2 | 3 |
| [bytes](../../../src/stdlib/bytes.panack) | eligible | 53 | 2 |
| [compiler_files](../../../src/stdlib/compiler_files.panack) | eligible | 8 | 4 |
| [compiler_paths](../../../src/stdlib/compiler_paths.panack) | eligible | 3 | 6 |
| [compression/gzip](../../../src/stdlib/compression/gzip.panack) | unmeasured | 1 | 3 |
| [compression/gzip/async](../../../src/stdlib/compression/gzip/async.panack) | unmeasured | 0 | 3 |
| [compression/gzip/errors](../../../src/stdlib/compression/gzip/errors.panack) | unmeasured | 2 | 2 |
| [console](../../../src/stdlib/console.panack) | unmeasured | 2 | 5 |
| [console/async](../../../src/stdlib/console/async.panack) | unmeasured | 2 | 5 |
| [console/errors](../../../src/stdlib/console/errors.panack) | unmeasured | 1 | 2 |
| [core](../../../src/stdlib/core.panack) | eligible | 6 | 27 |
| [digest](../../../src/stdlib/digest.panack) | unmeasured | 0 | 4 |
| [digest/sha256](../../../src/stdlib/digest/sha256.panack) | unmeasured | 1 | 5 |
| [digest/sha256/async](../../../src/stdlib/digest/sha256/async.panack) | unmeasured | 0 | 4 |
| [digest/sha256/errors](../../../src/stdlib/digest/sha256/errors.panack) | unmeasured | 2 | 2 |
| [encoding/utf8](../../../src/stdlib/encoding/utf8.panack) | unmeasured | 1 | 2 |
| [environment](../../../src/stdlib/environment.panack) | eligible | 25 | 1 |
| [environment/async](../../../src/stdlib/environment/async.panack) | unmeasured | 2 | 1 |
| [filesystem](../../../src/stdlib/filesystem.panack) | eligible | 7 | 14 |
| [filesystem/async](../../../src/stdlib/filesystem/async.panack) | unmeasured | 1 | 14 |
| [filesystem/confined](../../../src/stdlib/filesystem/confined.panack) | unmeasured | 1 | 3 |
| [filesystem/confined/async](../../../src/stdlib/filesystem/confined/async.panack) | unmeasured | 1 | 3 |
| [filesystem/errors](../../../src/stdlib/filesystem/errors.panack) | unmeasured | 1 | 2 |
| [filesystem/legacy](../../../src/stdlib/filesystem/legacy.panack) | unmeasured | 34 | 14 |
| [filesystem/legacy/async](../../../src/stdlib/filesystem/legacy/async.panack) | unmeasured | 4 | 14 |
| [filesystem/staging](../../../src/stdlib/filesystem/staging.panack) | unmeasured | 2 | 7 |
| [filesystem/staging/async](../../../src/stdlib/filesystem/staging/async.panack) | unmeasured | 1 | 7 |
| [filesystem_stage](../../../src/stdlib/filesystem_stage.panack) | unmeasured | 3 | 7 |
| [gzip](../../../src/stdlib/gzip.panack) | unmeasured | 0 | 3 |
| [host](../../../src/stdlib/host.panack) | eligible | 82 | 7 |
| [host/async](../../../src/stdlib/host/async.panack) | unmeasured | 5 | 0 |
| [http_runtime](../../../src/stdlib/http_runtime.panack) | unmeasured | 3 | 25 |
| [http_stream](../../../src/stdlib/http_stream.panack) | unmeasured | 2 | 3 |
| [http_transport](../../../src/stdlib/http_transport.panack) | eligible | 2 | 1 |
| [network/http_stream](../../../src/stdlib/network/http_stream.panack) | unmeasured | 1 | 3 |
| [network/http_stream/async](../../../src/stdlib/network/http_stream/async.panack) | unmeasured | 1 | 3 |
| [network/http_stream/errors](../../../src/stdlib/network/http_stream/errors.panack) | unmeasured | 2 | 2 |
| [network/tcp/async](../../../src/stdlib/network/tcp/async.panack) | unmeasured | 1 | 5 |
| [network/tcp/errors](../../../src/stdlib/network/tcp/errors.panack) | unmeasured | 1 | 4 |
| [package_filesystem](../../../src/stdlib/package_filesystem.panack) | unmeasured | 5 | 2 |
| [package_filesystem/async](../../../src/stdlib/package_filesystem/async.panack) | unmeasured | 0 | 1 |
| [path](../../../src/stdlib/path.panack) | eligible | 53 | 3 |
| [prelude](../../../src/stdlib/prelude.panack) | eligible | 4 | 0 |
| [process](../../../src/stdlib/process.panack) | eligible | 4 | 3 |
| [process/async](../../../src/stdlib/process/async.panack) | unmeasured | 3 | 1 |
| [process/errors](../../../src/stdlib/process/errors.panack) | unmeasured | 1 | 2 |
| [process/legacy](../../../src/stdlib/process/legacy.panack) | unmeasured | 26 | 2 |
| [process/types](../../../src/stdlib/process/types.panack) | unmeasured | 0 | 1 |
| [runtime/bytecode](../../../src/stdlib/runtime/bytecode.panack) | unmeasured | 1 | 0 |
| [state](../../../src/stdlib/state.panack) | unmeasured | 14 | 3 |
| [state/async](../../../src/stdlib/state/async.panack) | unmeasured | 3 | 3 |
| [tcp](../../../src/stdlib/tcp.panack) | eligible | 4 | 4 |
| [tcp_service](../../../src/stdlib/tcp_service.panack) | unmeasured | 0 | 1 |
| [testing](../../../src/stdlib/testing.panack) | eligible | 64 | 4 |
| [testing/filesystem](../../../src/stdlib/testing/filesystem.panack) | unmeasured | 0 | 2 |
| [testing/filesystem/async](../../../src/stdlib/testing/filesystem/async.panack) | unmeasured | 1 | 3 |
| [testing/process](../../../src/stdlib/testing/process.panack) | unmeasured | 0 | 1 |
| [testing/process/async](../../../src/stdlib/testing/process/async.panack) | unmeasured | 1 | 3 |
| [testing/reporting](../../../src/stdlib/testing/reporting.panack) | unmeasured | 0 | 1 |
| [testing/reporting/async](../../../src/stdlib/testing/reporting/async.panack) | unmeasured | 1 | 1 |
| [testing_async](../../../src/stdlib/testing_async.panack) | eligible | 5 | 1 |
| [testing_commands](../../../src/stdlib/testing_commands.panack) | eligible | 23 | 6 |
| [testing_files](../../../src/stdlib/testing_files.panack) | eligible | 28 | 3 |
| [time](../../../src/stdlib/time.panack) | eligible | 42 | 8 |
| [time/async](../../../src/stdlib/time/async.panack) | unmeasured | 2 | 2 |
| [time/errors](../../../src/stdlib/time/errors.panack) | unmeasured | 1 | 2 |
| [validation](../../../src/stdlib/validation.panack) | eligible | 1 | 1 |

## Next verification

Trace the listed consumers to their registered runners and assertions; attach
success, error, boundary and lifecycle cases per operation. The namespace association cause is resolved in the candidate. Reuse existing
fixtures in focused collection before introducing duplicate programs. No
percentage threshold is a task acceptance criterion.
