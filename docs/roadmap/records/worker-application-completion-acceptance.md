# Proposed worker application completion acceptance case

Design checkpoint, 11 December 2026, supporting
[GI#789](https://github.com/sproates/panackelty/issues/789). No implementation or
performance acceptance is claimed by this document.

This is a recommended bounded fixture design, not an agreed production guarantee. It extends the existing native-owner/source-handler boundary without a public worker constructor, source networking authority, multicore execution or new language syntax. The established contracts distinguish queue commitment from sink acknowledgement and leave sink finalisation, composed progress and real-host quiescence as later acceptance gates.

## Concrete typed case

Use a saved v10 artifact running after its fixture source has been removed. One persistent source handler processes two fixed item IDs using the existing byte normalisation transform. It receives typed Response records, emits typed Output records, then awaits typed Ack records through `stdlib/internal/worker/typed.panack`. The native owner supplies explicit invocation-bound endpoints. Typed source Result completions and endpoint minting are implemented; historical byte-only comments in `worker_service.h` are not the capability inventory.

Proposed fixture records use ordinary existing record fields:

| Record | Fields and meaning |
| --- | --- |
| Response | `run_id: Nat`, `item_id: Nat`, `body: Bytes` |
| Output | `run_id: Nat`, `item_id: Nat`, `body: Bytes` |
| Ack | `run_id: Nat`, `item_id: Nat`, `content_id: Bytes`, `committed: Bool`, `message: Str` |

For these two small fixed outputs, `content_id` is the exact canonical output bytes, giving collision-free content correlation without introducing a hashing policy. This duplicates bounded fixture data; it is not a proposed production identity format. The handler and owner validate the full run/item/content tuple. A positive Ack means only the controlled sink's specified commit event. A negative Ack identifies failure and cannot complete an item successfully.

An unknown sink outcome produces no invented positive or negative Ack. It remains
an explicit unknown state in the owner ledger. The controlled sink commits each
item before acknowledgement; finalisation is a separate end-of-run event and
does not supply those item commits retroactively. A real sink whose commit occurs
only at batch publication needs a different ordering contract before adoption.

Before any effectful admission, reserve the two-entry item ledger, correlation state, and independent control/outcome capacity. Each ledger entry records admission, expected content, transport dispositions, known sink outcome and acknowledgement observation. Setup or admission at full capacity rejects without starting an effect; no capacity increase, unbounded waiter or retry allocation rescues pressure.

## Proposed pressure schedule

Two IDs are sufficient only with deliberate gates. Freeze queue, bridge, receive-lease and control capacities before execution, using one buffered data item per queue and a one-entry task completion ring where supported. The native response producer commits the second response while the handler waits for acknowledgement of the first; the response data path therefore remains full while control must progress. Hold the first output receive lease across the sink gate, then release it independently of acknowledgement observation.

A separate pressure subcase fills the applicable completion ring with a valid outstanding completion before making an Ack delivery ready. The owner must retain that same acknowledgement and retry completion delivery after space is drained, without resubmitting the item or duplicating a sink effect. The concrete harness must demonstrate the ring is actually full and the Ack remains pending; do not treat a normal source await as proof of pressure. Use the existing completion API and a dedicated bounded control participant if needed; its exact schedule/capacity ledger requires review before implementation freeze.

Poll request admission, host-response readiness, output/sink progress and control independently, with bounded fair turns. Drain owner outcomes and leases while handlers remain live or suspended. No path may require the handler to finish, a data queue to become empty, or a source consumer to drain native owner records before the owner can make control progress.

## Distinct completion boundaries

| Event | What it establishes |
| --- | --- |
| Request admission | The owner accepts bounded application responsibility. |
| Queue send commitment | Transport accepted the message; source send may succeed. |
| Queue receive commitment | A receiver acquired the message or lease, not processing success. |
| Lease release | Transport ownership is reconciled, not application acknowledgement. Escaped typed aliases can retain snapshot charges independently. |
| Known sink commit | The sink confirms its configured effect boundary. The fixture models this event, not durable storage. |
| Ack observed | The identified handler/owner observed a valid application disposition. |
| Successful finalisation | Every admitted item is known committed and its positive Ack observed, then the sink's configured finalisation succeeds. |
| Host quiescence and owner drain | No adapter action can later access the invocation; waits, outcomes, leases and authority are reconciled before destruction. |

The controlled sink and host adapter provide explicit deterministic commit/failure/quiescence gates. They do not establish filesystem durability, process-crash recovery, socket ownership in VMTasks or actual host cancellation guarantees.

## Cancellation, acknowledgements and failure policy

Keep the existing rule: cancellation before transport commitment can remove uncommitted work; cancellation after commitment does not undo its effects. Already committed transfers retain their owner outcomes even if the source never observes success. Retry only completion delivery for the same operation generation when an event ring is full, never the underlying transfer.

For this fixture, recommend no automatic item replay after commitment. Distinguish:

- **Known committed, Ack unobserved:** the owner has positive sink evidence, but the caller did not observe it. Preserve both facts and fail successful-run completion; do not call the item unprocessed or resend it.
- **Unknown sink outcome:** the adapter cannot establish whether an effect committed. Preserve uncertainty; neither success nor rollback may be inferred.
- **Known rejection/failure:** no positive acknowledgement is fabricated. Already committed effects elsewhere remain committed.

Reject wrong-run, wrong-item, wrong-content and stale acknowledgements before they change ledger state or resume an unrelated invocation. A duplicate acknowledgement must not add a second disposition, release a lease twice, or repeat a sink effect; record it as a rejected control input. Test both duplicates before and after the valid Ack has been observed. Application correlation never substitutes for runtime endpoint authority or operation generation validation.

Proposed first-fixture finalisation policy: successful finalisation is permitted only when every admitted item is known committed and has an observed positive Ack. A negative Ack, rejection, failed effect or unknown outcome fails the run and follows an explicit abort/cleanup path. Lost acknowledgement also prevents successful completion. Abort does not roll back already committed effects. Finalisation failure itself fails the run and still requires cleanup.

## Shared deadline and shutdown

Use one shared absolute work deadline across admission, host response, handling, sink acknowledgement and finalisation; do not reset it at stage boundaries. Expiry stops new admission and initiation of new effects. In-flight effects may still finish and require reconciliation. Expiry is not proof of cancellation, quiescence or permission to destroy the owner.

Do not introduce a second cleanup deadline in this first fixture. After work failure the owner remains live until the controlled adapter explicitly reports quiescence, then all outstanding runtime records and leases are drained before destruction. Demonstrate that destruction is withheld while the barrier is closed, including after a late in-flight completion. This is a fake barrier oracle, not real-host quiescence acceptance or a production policy for an indefinitely stuck backend.

## Acceptance and smallest next batch

Cover normal exact output; data pressure with continuing control progress; full event-ring retry; cancellation before and after output commitment; known sink commit with lost Ack; unknown sink outcome; sink rejection/failure; wrong/stale/duplicate acknowledgements; finalisation failure; deadline expiry with an in-flight operation; and late completion before explicit quiescence. Assert per-ID dispositions, no duplicate effect or implicit replay, no premature success Ack/finalisation, exactly one transport release/disposition, no post-quiescence callback, and zero remaining owner usage before successful destruction. Use deterministic gates and virtual deadlines, not sleeps or performance thresholds.

The smallest next implementation batch is one typed saved-artifact handler and a native application-owner correctness fixture with the bounded ledger and controlled host/sink gates. Existing queue/source/snapshot tests remain independent. Normal and sanitizer execution should cover the fixture. The proposed capacity ledger and forced-pressure schedule below have source-level review; actual typed-helper compatibility and snapshot charges still require preflight before running the protocol cases. No reusable application framework or production API is selected here.

Production choices remain open: real sink durability/publication/crash recovery, compact content identity and durable deduplication, ledger persistence after cancellation, eventual retry/reconciliation policy, and recovery from a host that never quiesces. Existing primitives provide transport, checked typed payloads, invocation grants, revocation, generations, bounded outcomes, leases, close/drain/abort and task cancellation; those do not settle these application policies.

References: [source capability contract](source-worker-capability-contract.md),
[composite payload contract](composite-worker-payload-contract.md),
[typed source adapter](../../../src/stdlib/internal/worker/typed.panack),
[native service](../../../src/vm/worker_service.c) and
[source adapter tests](../../../tests/unit/vm/worker_source.c)
(typed_async_completions). Implementation/tests take precedence over historical
capability comments.

## Proposed capacity ledger and forced schedule

Design only; no implementation, compilation or execution performed. Source references
are relative to the core checkout. This makes the proposal in
the pressure schedule above concrete;
it is a proposed next-batch schedule, not a validated fixture.

### Participants and fixed capacities

Use one verified, saved v10 Program, decoded after removing its source. Resolve
Response, Output, Ack and their Endpoint schemas in that Program's owner; never
reuse the Array[Str] handles from the synthetic typed worker fixture. Follow the
saved-source schema extraction in `tests/unit/vm/typed_execution.c:182–205` and
configured typed service/endpoint binding in `tests/unit/vm/worker_source.c:481–550`.

| Resource | Fixed capacity and role |
| --- | --- |
| Application ledger | Two entries, item IDs 1 and 2, one run ID; expected canonical output bytes, admission/transport/sink/Ack/finalisation dispositions |
| Handler group G | Two independent roots, **one completion event**: persistent source handler H and control participant C |
| Native-driver group D | Two independent roots, one completion event: response driver P and sink/control driver S |
| Service | Groups `[G,D]`, `waits_per_group=2`, three configured typed queues; four bridge records and four invocation reservations allocated by setup |
| Response queue R | `VMWorkerQueueLimits {1,1,1,4096}`: one message, one buffered slot, one receiver, bounded snapshot bytes |
| Output queue O | Same limits; its single message slot includes the held receive lease |
| Ack queue A | Same limits; independent of R/O so a full data path cannot consume control storage |
| Typed snapshot limits | Per queue `max_nodes=64,max_work=512`; fixed tiny record/byte fixtures must fit these declared ceilings; admission failure is failure, never a reason to increase limits mid-run |
| Native control state | One outstanding operation ID per P/S/C, one H Ack operation ID, one held Output lease, one held Ack payload/correlation, two fixed sink ledger entries and bounded per-operation outcome counters |

Only H has a service invocation: R RECEIVE, O SEND, A RECEIVE. Mint its three
schema-matching endpoints before start and bind once. C/P/S have **no invocation**
and no source endpoints. Mark every participant's normal termination expected
before pumping; no dynamic admission/replacement after group start.

H processes exactly two IDs sequentially: receive Response, validate identity,
normalise bytes, send Output, receive/validate Ack for the same run/item/content,
then proceed. Sink commitment and finalisation stay outside source execution.
A successful transport Result is never application acknowledgement.

P/S use the existing trusted native-driver convention: short bounded source helper
functions yield actual `print` host requests, and the owner routes those current
Void waits through `vm_worker_service_send_value` / `receive_value`. See
`tests/unit/vm/worker_service.c:12–33`, `src/vm/worker_service.c:703–734`.
These are real VM-issued waits, not invented IDs or calls to async_fake_read.
Include the simple helpers in the verified artifact (two P waits; four S waits:
receive O1, send A1, receive O2, send A2). They do not acquire network authority.
This reuses the internal native fixture protocol; it is not a new source task API.

C is simpler: one real `print("control-ready")`, then return. The native owner
captures and checks this exact control output, but deliberately withholds its
successful print completion until the pressure gate. Unlike P/S, C is never routed
through a service queue. Completing C acknowledges that captured print, not a
fictional queue effect. `vm_worker_group_complete` accepts its current Void wait;
`src/vm/tasks.c:363–378` distinguishes Void, worker receive and already-queued waits.

The three queue ceilings are intentionally separate from bridge/event capacity.
`src/vm/worker_queue.h:35–48` counts received leases and pending outcome storage
against messages; one buffered item alone does not mean one total live item.
The same separation is already tested at `tests/unit/vm/worker_source.c:569`.
Drain a finished bridge outcome before reusing that participant's next wait.

### Forced success/data-pressure schedule

1. Preallocate the ledger, groups/service, schemas/endpoints, input records and
   fixed control state. Freeze two tiny literal input bodies: ` A\r\n` and `B\t C\n`, with canonical outputs `a\n` and `b c\n` (including the final LF). Apply the existing normalisation transform, not the old 4,209-byte corpus. Validate exact typed snapshot byte/node/work charges against the fixed limits before effectful admission. Validate identities and canonical bytes too. Use one shared absolute deadline.
2. Start G and D; bounded pumps stop at known waits. H waits on R; C waits on its
   captured control print; P and S each expose their first native Void request.
   Register S's receive on O and P's send of Response1 through the service. Poll,
   pump and drain outcomes. Release H's Response1 receive lease once its terminal
   service outcome is available; the source's checked snapshot alias is independent.
3. H sends Output1. S receives it; retrieve the typed payload via
   `vm_worker_service_value`, verify run/item/exact bytes, and **hold its receive
   lease**. Drain S's bridge outcome so its next native wait is available. Complete
   H's send delivery and pump G until H waits on A for item1. C stays waiting.
4. P's next current Void wait sends Response2. Pump/drain D as needed, without
   letting H pass its Ack await. Assert R usage `messages=1,buffered=1`; no second
   response receive is registered. O usage `messages=1,buffered=0` proves the held
   Output1 lease, independently of R's full buffered slot. No third item is submitted.
5. Open the explicit sink gate: verify Output1 again, set its committed ledger bit
   exactly once, then create Ack1 with the exact output bytes as content_id. Release
   the Output1 lease now, before Ack observation, and record its one release. Keep
   the separate Ack gate closed until this ordering is proved. Releasing O must not
   mark Ack observed or finalisation successful. R remains buffered/full.
6. In the ordinary subcase, acknowledge C's captured control print, pump G and require its normal expected terminal outcome. Then send Ack1 through S's second native wait. Service
   polling completes H's receive. H validates it, consumes Response2 and repeats
   the output/commit/Ack sequence. The full-ring subcase replaces this step below.
7. After both valid Acks, require normal expected terminal outcomes for C/P/S, H's normal terminal result, and two committed
   entries, two observed matching Acks and exact two sink outputs. Only then invoke
   the separately controlled finalisation step. Drain every terminal service/group
   outcome; release each receive lease once. Stop/end, abort and drain any remaining
   buffered data on failure; assert zero usage and successful service destruction.

### Actual one-event-ring saturation, without a fake completion

Use a fresh instance of the same fixture; run steps 1–5. Record H's current A1
receive operation `(task,generation)` and verify `TASK_WAIT_WORKER_RECEIVE`.
Ensure G has no previously queued completion (H and C both expose unqueued waits;
these are its only roots). Do not pump G during the following gate:

1. Acknowledge C's already captured real control print with
   `vm_worker_group_complete(G,c_operation,NULL) == true`. Assert
   `vm_worker_group_wait(G,c_operation) == TASK_WAIT_QUEUED`. G was created with
   exactly one event slot, so this valid queued event **fills that ring**. A
   duplicate completion is not used as a capacity probe: it would fail even in
   a non-full ring.
2. Using S's current unbound Void wait in D, submit Ack1 once with
   `vm_worker_service_send_value(service,D,A,s_operation,ack1)`. Poll service and
   pump only D to receive/drain its QUEUE_COMMITTED outcome. This proves the Ack
   transfer committed. Because H's receive is already registered, A usage is one
   message and zero buffered entries, not an unsent application value.
3. Repeated bounded service polls, **without pumping G**, must leave C QUEUED and
   H at the same unqueued worker-receive generation. H cannot have observed Ack1;
   no terminal H receive outcome should be returned yet. Record R still buffered
   full, sink commit count exactly one, one Ack submission, and unchanged A usage.
   Source evidence explains retention: `worker_wait.c:193–231` prepares one Result
   per wait; `:270–288` retains it when completion enqueue fails, and `:324–337`
   only exposes an outcome after the wait finishes. Do not call
   `complete_worker` directly for H: the service exclusively owns that operation.
4. Call `vm_worker_group_pump(G,now,0)` once: event delivery drains C's event without
   executing H's source body. Then call service poll. Require the **same H operation**
   to become TASK_WAIT_QUEUED, with no second Ack send or sink commit. Pump G with a
   bounded positive budget; drain H's A receive outcome, check its lease and release
   once. Require the source to validate Ack1 before item2 progresses. Finish item2
   and finalisation normally.

This is observable via existing wait kinds and fixed event capacity, not an event
count API addition. It distinguishes completion pressure from ordinary suspension,
queue capacity rejection and an uncommitted Ack. The immutable Ack contents and
operation generation must survive; pointer identity of the bridge-private Result
is not exposed and must not be asserted through an invented accessor.

### Boundaries and review questions before implementation

- One handler alone cannot fill its own ring with another valid outstanding
  operation while waiting for Ack: C is necessary for this schedule. Putting C in
  D would fill the wrong ring. Pumping G while staging Ack would remove the pressure.
- Service entry points poll internally (`worker_service.c:172–215,253–278,662–699`).
  They may publish completions but never dispatch G bytecode or drain its event
  ring. Schedule assertions must account for publication occurring inside send or
  next, not assume source_poll is the sole publication point.
- Fixed driver waits are an existing native fixture mechanism, not realistic
  external I/O. The next batch must verify the saved helper functions' typed print
  signatures and exact operation kinds before routing; no forged host completion
  or source grant is permitted to rescue a mismatch.
- Unknown sink outcome, lost/wrong/stale/duplicate Ack, cancellation and deadline
  subcases must reuse this ledger with explicit gate transitions; do not infer
  quiescence from a timeout or cancellation. The native fake host must expose a
  deterministic final barrier before destruction. No sleeps or new cleanup deadline.
- This plan fixes topology and pressure assertions. Fixture serialization sizes and
  all failure subcase sequences still need implementation review; this source-only
  review does not claim the proposed record bodies have executed within the ceilings.
