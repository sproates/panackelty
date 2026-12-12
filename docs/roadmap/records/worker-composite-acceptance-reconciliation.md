# Composite worker acceptance reconciliation

Development checkpoint, 11 December 2026, for
[GI#789](https://github.com/sproates/panackelty/issues/789), following the
[application-completion fixture](worker-application-completion-acceptance.md).
This record separates existing evidence, the focused ownership additions and
the remaining compatibility and workload decisions. It does not accept the
programme's performance costs or promote v10.

## Existing evidence and the focused batch

The audit compared the composite contract's acceptance list with actual test
assertions, rather than treating historical pending statements as missing code.

| Boundary | Existing evidence | Reconciliation |
| --- | --- | --- |
| Data kinds and exact values | snapshot.c scalars/equivalent cover all twelve core kinds, decimal representation, native Path bytes, compact Range and exact/short budgets. | No repeated primitive matrix is needed. |
| Records, variants, collections and identity | Native snapshot/queue tests and saved typed_snapshots fixtures cover nested data, shared nodes, foreign nominal owners, wrong handlers and exact endpoint schemas. | Catalogue/product spellings are not separate behaviour. |
| Excluded resources | Callable, endpoint, State and host-schema tests reject ineligible schemas, including empty containers and unused variants. | Resource-bearing phantom arguments and bounded recursive eligibility now follow the stored-value contract, as recorded below. |
| Shared plain/refined values | Guard and mixed-schema tests already exist. | New guard_snapshot_shared_aliases checks one physical scalar through plain and guarded fields, both field orders, valid/invalid values, exact shared-copy charge and unchanged nonzero quota on rejection. |
| Source admission ownership | Existing typed_async_completions checks success, closed/quota rejection and cancellation before/after polling. | The same five modes now use a one-element prefix sharing a backing store with a 1 MiB hidden string. The sender's live parameter owns one original reference; the adapter owns none after admission. |
| Escaped aliases | Existing tests retain children across queue/service/Program destruction, including the application fixture's Error(ack.message). | New retained_holder_lifetimes uses real State and derived-array holders. Both release orders keep the full reservation until the final holder is released, then observe zero charge. |
| Pressure and rollback | Queue/service/source tests cover full capacity, one-event rings, cancellation, abort, leases and allocation-failure sweeps. The application fixture composes eighteen schedules. | No new scheduler or duplicate failure matrix is needed. |

The large-backed control keeps an independent extended view alive deliberately.
Releasing that view early correctly trims the hidden suffix, which was the first
fixture setup failure. During source admission, the caller has released its
logical prefix; the pending sender frame still legitimately owns that parameter.
After group teardown the independent peer still owns the backing; releasing it
removes the final backing reference. These assertions prove logical-prefix
snapshot isolation and no extra adapter retention. They do not claim that
admission frees live frame locals or other caller-owned views.

Normal focused checks and supported ASan/UBSan checks pass. Independent review
is clear after correcting the setup. Canonical make check passes in 1149.5 seconds; the
[validation record](../../../tests/VALIDATION_PROFILE.md#gi789-alias-and-admission-ownership-11-december-2026)
retains results and source pins. The batch changes tests only.

## Confirmed compatibility boundaries

An isolated saved-v10 probe uses identical stored fields in Marker[Str] and
Marker[Fn[Nat,Nat]]. Both compile, verify and execute normally. The first is
snapshot-eligible and copies with a 217-byte charge on this build; the second is
ineligible and returns SNAPSHOT_INVALID with zero charge. Both preflight budgets
return to zero. The original staged sources are removed from their executable
paths before native execution. Evidence is retained in
/tmp/panack-phantom-resource-preflight/report.json, SHA-256
006393a57e0053a784d020a710e9bce1fc9d4d159c9ed802faed6713428c623c.

That probe established the original discrepancy. The 12 December correction now
follows the agreed stored-value principle. A bounded least fixed point identifies
which declaration parameters reach stored fields or any enum variant payload.
Eligibility follows only those nominal arguments, while retaining every argument
in nominal identity. Stored resources, empty resource containers and unused
resource-bearing variants remain rejected.

Native tests cover 49 declaration/argument combinations: direct and nested
phantoms, stored parameters, regular recursion, expanding recursion and parameter
swapping that reveals a resource only through recursion. Arguments include Nat,
Str, callable, State, endpoint, host resource and Void. Two further cases exercise
the highest parameter bit at arity 64. Phantom records and empty expanding
recursive records copy with exact equality and return their snapshot charge to
zero. Five saved-v10 fixtures include the new callable-phantom record and expanding
phantom record, and exercise snapshot, queue, typed handler and generic handler
round trips after source removal. Normal and supported ASan/UBSan checks pass;
the new highest-parameter regression rejects both the unchanged runtime baseline
and an isolated mutation that clears every stored-parameter mask.

The fixed point uses the existing 64 KiB schema workspace, with a compile-time
size assertion, no new allocations and no persistent cache. Its work shares the
eligibility check's 65536-step limit; exhaustion rejects rather than using partial
masks. Concrete handle traversal remains depth-bounded, and declaration recursion
never expands handles. Canonical make check passes in 1228 seconds for this source change.
This resolves the recorded phantom-policy discrepancy and the bounded recursive
generic acceptance cases; it does not settle performance or backend acceptance.

The callable-name boundary also depends on artifact version. Verified v10
execution rejects ordinary function-name text as a callable; the current tests
exercise this and reject callable-typed snapshots. Legacy v9 deliberately retains
string-callable resolution. The typed source worker adapter requires verified v10 execution. A saved v10
queue round-trip of matching-name text would strengthen composition coverage;
it is not permission to prohibit existing v9 calls or a prerequisite for the
next bounded workload preflight.

## Typed order processing preflight

Use a useful nested-data computation, separate from the earlier byte normaliser.
First establish untimed source-free compilation, exact results, ownership and
capacity fit. Freeze measurement inputs only after that preflight and review.
The first fixed wall/CPU/RSS series is recorded below; per-record latency remains
unmeasured.

The proposed saved-v10 model is Line(SKU, quantity, unit price, optional fixed
discount), Order(run, ID, lines, optional route), and Summary(run, ID, line totals,
total, discounted SKUs, route). Numeric fields are Nat; variants are Option and
collections are arrays. Process 256 orders with sixteen lines each. Use run ID 1 and IDs 0 through 255. For ID i
and line j, use SKU=1000+j, quantity=1+(i+j)%4 and unit price=100+7*j. Discount is
Some((i+j)%7) when j%3=0, otherwise None; route is Some("catalogue") for even IDs
and None for odd IDs. Each line total is quantity times price minus the optional
discount. Preserve Some(0), every line total and the original route variant.
Reject discounts larger than the gross price, then use exact signed arithmetic
and the existing checked natural-number projection, as core Str.ends_with does.
The first direct Nat subtraction failed because the checker supports constant
bounds, not relations between two variables. Preserve that diagnostic; no
unchecked arithmetic, compiler change or new native bridge is introduced.

An independent BigInt oracle calculates every field and emits canonical bytes
before timing. Prefix the canonical result with an unsigned 64-bit record count
and emit records sorted by ID. Encode numeric fields and array lengths as unsigned 64-bit
big-endian values; encode the route with a 0/1 tag and, for Some, a 32-bit byte
length plus its ASCII bytes. Native output checking rejects missing/duplicate
IDs and checks every field, then orders records by ID outside timing. A checksum
alone is insufficient.

| Resource | Proposed frozen bound |
| --- | --- |
| Modes | One serial whole-batch call; cooperative W1, W2 and W4 |
| Tasks | Persistent producer, W handlers with exact 256/W quotas, persistent consumer |
| Queues | Typed Order and Summary; sixteen message slots, one buffered slot each; four input receivers and one output receiver |
| Snapshot limits | 8 MiB per queue, 256 nodes and 16384 work units per snapshot; revised after the original 4096-work rejection below |
| Groups/service | Eight events and eight wait records per group, 1024-instruction pumps in fixed producer/handler/consumer order |
| Success | 256 sends and receives per queue, 1024 outcomes, exactly-once operations/releases, W+2 expected normal task outcomes and exact output |

The initial single-Order probe used the original 4096-work bound before
building the scheduler driver. A read-only implementation assessment estimates
91–92 physical nodes for distinct scalar/Option values. The current linear memo
search charges both planning comparisons and copy lookups; an unshared n-node
tree needs (n−1)(n+2) traversal work, or 8370–8554 for those shapes. Shared values
can change that cost. The executed saved-v10 probe now confirms those physical node counts and
SNAPSHOT_LIMIT at 4096 for both route shapes, with null output, zero snapshot
charge and unchanged source fields, pointers and references. Independent review
verified the evidence. The assessment cap is explicitly revised to 16384 while
retaining the sixteen-line corpus, ordinary allocation, 8 MiB and 256-node bounds.
This changes no runtime default and establishes no performance improvement.
The predeclared exact/one-short controls pass: Some route succeeds at 8554 and
rejects at 8553; None succeeds at 8370 and rejects at 8369. Both succeed at 16384.
The pricing function executes all 256 inputs and one whole-batch serial call;
every result field and both canonical outputs match the independent oracle.
Two excess-discount controls return the expected Error. Retaining 256 copied
results charges 723196 bytes, with 2776–2874 bytes per result, and returns to zero
after release. Normal and supported ASan/UBSan runs pass; independent code review
is clear. See the [preflight evidence](../../../tests/VALIDATION_PROFILE.md#gi789-typed-order-capacity-preflight-11-december-2026).
That first stage established capacity and pure/serial correctness. The subsequent
[cooperative preflight](../../../tests/VALIDATION_PROFILE.md#gi789-typed-cooperative-order-preflight-11-december-2026)
now passes W1/W2/W4 with exact oracle output, 1024 unique operation outcomes and
512 exact-once lease releases per mode. The two-worker held-output-lease
cancellation control reconciles all ten operations and five leases, with zero
queue charges before destruction. Normal and supported ASan/UBSan runs pass.
Retained successful outputs remain valid after service/group destruction;
723196 bytes is their observed charge before destruction, not a post-service
zero reading. Independent review covers implementation and evidence. No timings
were collected in that correctness checkpoint. The subsequent fixed performance
series below is separate evidence.

The first cooperative-owner run passed W1/W2 but W4 returned two resource-limit
Errors with four wait records per group. Completed, undrained records can coexist
with new admissions inside one group pump. Independent review selected one
assessment-only revision to eight wait records, keeping corpus, quantum, drain
cadence and turn cap fixed. This is a workload-specific capacity hypothesis,
not a universal two-records-per-task bound or a runtime change. All selected
modes and held-lease cancellation pass at eight. The original diagnostics remain
preserved; no further capacity increase or scheduling change was made.

All modes use the same price function and collection helper. Consumer results
retain snapshot reservations after lease release, so output budget must cover
all collected records. Report retained snapshot charges separately from empty
message slots. Require preflight fit under the declared bounds; stop and review
failure rather than increasing capacity or searching input sizes. Preserve
results across owner teardown and release them after checking, without inventing
a post-service budget observation that the API cannot provide.

The proposed native interval begins after artifact verification and input
construction, immediately before serial execution or worker-owner creation. It
ends after processing, result retention and owner teardown. Oracle checking and
file writing are outside timing in every mode; required runtime checks and
operation/lease accounting remain inside. Record wall time, records/second,
process CPU and peak RSS. RSS includes startup and checking, and is not a live
payload measurement. Pipeline-minus-serial includes several costs and cannot be
called copying overhead or CPU scaling.

After successful preflight, the fixed series uses one retained warmup per
mode and four rotated rounds, each in a fresh process without concurrent project
workloads. Pin source, writer, artifact, executable, objects, flags, corpus,
oracle, scripts and machine metadata. Retain every result and failure; report
absolute values, ranges and matched comparisons without inventing an acceptance
threshold or statistical confidence.

The [first fixed series](../../../tests/VALIDATION_PROFILE.md#gi789-typed-order-performance-comparison-11-december-2026)
now completes all twenty cells, retaining four warmups and four measured rounds
per mode. Native wall medians are 10.779ms serial, 18.637ms W1, 18.125ms W2 and
21.775ms W4. All outputs and ownership checks pass. The worker medians are
1.73×, 1.68× and 2.02× serial for this short batch; overlapping ranges do not
support a reliable W1/W2 ranking. The interval includes owner bookkeeping, so
these are not isolated copy costs. Background previews and other host activity
are recorded; no idle-machine or statistical-confidence claim is made.
Performance acceptance remains open. No repeated series or optimisation is
selected automatically.

Per-record latency now uses a separate observer executable with existing test
hooks, without a production clock bridge. Bound start/end storage to 256 IDs and
verify exact function/frame correlation before measuring. Serial starts at
per-record pricing; cooperative starts at producer send attempt, including
subsequent queue wait. Both end at the shared collection helper's successful
typed-return hook, with the complete Summary appended and validated, before frame cleanup and caller
continuation. Validate start-before-end per ID, allowing valid
out-of-order completion across handlers. Report the distributions separately,
not as a worker-latency-overhead ratio or sink completion time. If hooks cannot
establish exact correlation, leave latency open. The quantile rule and exact
observer series must be frozen in the reviewed measurement manifest first.

The [completed observation](../../../tests/VALIDATION_PROFILE.md#gi789-typed-order-latency-observation-12-december-2026)
passes normal and supported sanitizer correlation checks, including rejection of
a missing completion, then all twenty frozen cells. Worker per-run p95 medians
are 0.2365/0.2305/0.2465 ms for W1/W2/W4. These instrumented timings close this
observation task; sink latency and isolated copying cost remain unmeasured.
The engineering recommendation is to retain the cooperative implementation
without another optimisation search, while ordinary-runtime and opt-in v10
compiler performance acceptance stay separate. The type-eligibility correction below the original probe closes that discrepancy;
the selected real-file backend below adds the next acceptance evidence.

## Separate real-backend step

The [selected local-file sink](worker-application-completion-acceptance.md#selected-synchronous-file-backend-contract-12-december-2026)
now implements ten real-file schedules, separate from throughput measurement. Reuse the two-item application fixture, write unique files with
exclusive creation, check write/close and exact readback, then acknowledge.
Test destination and finalisation conflicts without truncating sentinels,
cancellation before write and after commit but before Ack observation, and a
late completed write followed by failed-run cleanup. Remove only fixture-owned
paths after verification.

That policy means process-observed write/close/readback, not fsync durability,
atomic publication or crash recovery. Synchronous calls may overrun the work
deadline; stop new effects afterward and reconcile completed work. Quiescence
means all calls returned, descriptors closed and no callback/thread remains.
It does not establish asynchronous host cancellation. Deterministic injected
failures must remain labelled as such. The adapter contract was selected and self-reviewed before implementation.
Normal and supported sanitizer runs pass, including source-free queue/handler
execution, physical file inspection after teardown and preservation of conflict
sentinels. Two isolated mutations confirm exclusive creation and readback checks
are effective. Canonical make check passes in 1173 seconds. This completes the selected
synchronous backend evidence; no asynchronous backend or
stronger durability contract is silently added to the current delivery scope.
