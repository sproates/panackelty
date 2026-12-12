# Worker application completion acceptance fixture

Development checkpoint, 11 December 2026, supporting
[GI#789](https://github.com/sproates/panackelty/issues/789). This bounded fixture
checks application completion using the existing native-owned service. The
12 December extension adds the selected synchronous file-backend acceptance
below; broader durability, asynchronous host cancellation and performance
acceptance are not established.

The fixture is implemented on the coordinated development branch. Registered
normal and supported ASan/UBSan VM checks pass, as does canonical make check
(1170.5 seconds). The saved-v10 preflight checks helper waits, schema identities and
fixed snapshot limits before exercising the protocol cases. See the
[validation record](../../../tests/VALIDATION_PROFILE.md#gi789-typed-application-completion-fixture-11-december-2026).

It extends the existing native-owner/source-handler tests without a public worker constructor, source networking authority, multicore execution or new language syntax. Queue commitment, sink acknowledgement and controlled finalisation have separate oracles. The selected file adapter now checks process-observed commitment and synchronous
quiescence. Crash durability and asynchronous host cancellation need separate
backend contracts; they are not implied by this bounded acceptance.

## Concrete typed case

The runner compiles a saved v10 artifact, removes its staged fixture source and executes from an unrelated working directory with absent source/stdlib fallback roots. One persistent source handler processes two fixed item IDs using the prior byte normalisation loop on explicitly ASCII-only inputs. It receives typed Response records, emits typed Output records, then awaits typed Ack records through `stdlib/internal/worker/typed.panack`. The native owner supplies explicit invocation-bound endpoints. Typed source Result completions and endpoint minting are implemented; historical byte-only comments in `worker_service.h` are not the capability inventory.

Preflight found that the current typed writer rejects host_decode_utf8 through the
checked UTF-8 wrapper. The reviewed fixture adjustment removes only that wrapper's
decode/re-encode prepass and checks the frozen input bodies are ASCII before
execution. The byte loop and exact output oracle are preserved for this domain.
This fixture does not cover UTF-8 validation or add typed native-call support;
the existing UTF-8 tests remain separate. The failed preflight is retained as
evidence rather than described as successful compilation.

Fixture records use ordinary existing record fields:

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

## Pressure schedule

Two IDs are sufficient only with deliberate gates. Freeze queue, bridge, receive-lease and control capacities before execution, using one buffered data item per queue and a one-entry task completion ring where supported. The native response producer commits the second response while the handler waits for acknowledgement of the first; the response data path therefore remains full while control must progress. Hold the first output receive lease across the sink gate, then release it independently of acknowledgement observation.

A separate pressure subcase fills the applicable completion ring with a valid outstanding completion before making an Ack delivery ready. The owner must retain that same acknowledgement and retry completion delivery after space is drained, without resubmitting the item or duplicating a sink effect. The concrete harness must demonstrate the ring is actually full and the Ack remains pending; do not treat a normal source await as proof of pressure. The implementation uses the existing completion API and a dedicated bounded control participant, following the reviewed fixed capacity ledger and schedule below.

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

Queue teardown and snapshot allocation lifetime are separate. In the negative-Ack
case, returning Error(ack.message) retains a member of the typed Ack snapshot in
the completed handler's result. Require zero message, buffered and receiver slots
in every case, but permit precisely that snapshot's charge until the result is
released. Derive the expected charge from a separate preflight of the same
negative Ack, verify the error and its snapshot attachment after service
destruction, then destroy the groups normally. Other cases require zero charged
bytes before service destruction. The service API does not expose the retained
budget after destruction, so this fixture cannot directly measure the final
zero-byte transition. Existing snapshot lifetime tests cover reservation release;
the new case checks the escaped result and ordinary group cleanup under sanitizers.

## Cancellation, acknowledgements and failure policy

Keep the existing rule: cancellation before transport commitment can remove uncommitted work; cancellation after commitment does not undo its effects. Already committed transfers retain their owner outcomes even if the source never observes success. Retry only completion delivery for the same operation generation when an event ring is full, never the underlying transfer.

The fixture never automatically replays an item after commitment. It distinguishes:

- **Known committed, Ack unobserved:** the owner has positive sink evidence, but the caller did not observe it. Preserve both facts and fail successful-run completion; do not call the item unprocessed or resend it.
- **Unknown sink outcome:** the adapter cannot establish whether an effect committed. Preserve uncertainty; neither success nor rollback may be inferred.
- **Known rejection/failure:** no positive acknowledgement is fabricated. Already committed effects elsewhere remain committed.

Reject wrong-run, wrong-item, wrong-content and stale acknowledgements before they change ledger state or resume an unrelated invocation. A duplicate acknowledgement must not add a second disposition, release a lease twice, or repeat a sink effect; record it as a rejected control input. Test both duplicates before and after the valid Ack has been observed. Application correlation never substitutes for runtime endpoint authority or operation generation validation.

Successful finalisation is permitted only when every admitted item is known committed and has an observed positive Ack. A negative Ack, rejection, failed effect or unknown outcome fails the run and follows an explicit abort/cleanup path. Lost acknowledgement also prevents successful completion. Abort does not roll back already committed effects. Finalisation failure itself fails the run and still requires cleanup.

## Shared deadline and shutdown

Use one shared absolute work deadline across admission, host response, handling, sink acknowledgement and finalisation; do not reset it at stage boundaries. Expiry stops new admission and initiation of new effects. In-flight effects may still finish and require reconciliation. Expiry is not proof of cancellation, quiescence or permission to destroy the owner.

Do not introduce a second cleanup deadline in this first fixture. After work failure the owner remains live until the controlled adapter explicitly reports quiescence, then all outstanding runtime records and leases are drained before destruction. Demonstrate that destruction is withheld while the barrier is closed, including after a late in-flight completion. This is a fake barrier oracle, not real-host quiescence acceptance or a production policy for an indefinitely stuck backend.

## Coverage and remaining acceptance

Coverage includes normal exact output; data pressure with continuing control progress; full event-ring retry; cancellation before and after output commitment; known sink commit with lost Ack; unknown sink outcome; sink rejection; wrong/stale/duplicate acknowledgements; finalisation failure; deadline expiry with an in-flight operation; and late completion before explicit quiescence. Assertions check per-ID dispositions, no duplicate effect or implicit replay, no premature success Ack/finalisation, exactly one transport release/disposition, no post-quiescence callback and drained owner records before successful destruction. The retained-error snapshot exception is accounted for separately. Tests use deterministic gates and virtual deadlines, not sleeps or performance thresholds.

The implementation consists of the [saved-artifact handler](../../../tests/fixtures/workers/application_completion.panack), [native application-owner fixture](../../../tests/unit/vm/worker_application.c) and [source-free runner](../../../tests/worker_application.cjs). Run it with `make worker-application-check`; it is also registered in `typed-execution-check` and the sanitizer VM shard. Existing queue/source/snapshot tests remain independent. No reusable application framework or production API is selected here.

Eighteen fresh owner instances cover five success/finalisation schedules, four
owner/source identity-rejection schedules, three otherwise-eligible deadline
gates and six failure schedules. Every instance checks bounded operation
identities and generations, exactly-once dispositions and lease release, explicit
quiescence before destruction and exact sink bytes where a write occurs. The
full-ring case proves delivery retry for the same operation while the response
queue stays full. The negative-Ack case preserves the retained-result lifetime
described above rather than asserting that lease release frees every alias.

Production choices remain open: real sink durability/publication/crash recovery, compact content identity and durable deduplication, ledger persistence after cancellation, eventual retry/reconciliation policy, and recovery from a host that never quiesces. Existing primitives provide transport, checked typed payloads, invocation grants, revocation, generations, bounded outcomes, leases, close/drain/abort and task cancellation; those do not settle these application policies.

References: [source capability contract](source-worker-capability-contract.md),
[composite payload contract](composite-worker-payload-contract.md),
[typed source adapter](../../../src/stdlib/internal/worker/typed.panack),
[native service](../../../src/vm/worker_service.c) and
[source adapter tests](../../../tests/unit/vm/worker_source.c)
(typed_async_completions). Implementation/tests take precedence over historical
capability comments.

## Fixed capacity ledger and schedule

The following reviewed schedule defines the fixture's fixed topology and
capacity bounds. Source references are relative to the core checkout. The
implementation retains these bounds; preflight failure is not repaired by
increasing capacity.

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
| Native control state | One outstanding operation ID per P/S/C, one H Ack operation ID, one held Output lease, one held Ack payload/correlation, two fixed sink ledger entries; twelve operation records, six lease records and a 96-entry event trace reserved before admission |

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

C is simpler: one real `print("control")`, then return. The native owner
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
   buffered data on failure; assert empty owner records and successful service
   destruction, with only the separately checked negative-Ack result charge
   permitted to outlive the service.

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

### Boundaries retained by the implementation

- One handler alone cannot fill its own ring with another valid outstanding
  operation while waiting for Ack: C is necessary for this schedule. Putting C in
  D would fill the wrong ring. Pumping G while staging Ack would remove the pressure.
- Service entry points poll internally (`worker_service.c:172–215,253–278,662–699`).
  They may publish completions but never dispatch G bytecode or drain its event
  ring. Schedule assertions must account for publication occurring inside send or
  next, not assume source_poll is the sole publication point.
- Fixed driver waits are an existing native fixture mechanism, not realistic
  external I/O. Preflight checks the saved helper functions' typed print
  signatures and operation kinds; the controller checks exact request labels
  and ordering before routing. No forged operation ID or source grant rescues a
  mismatch.
- Unknown sink outcome, lost/wrong/stale/duplicate Ack, cancellation and deadline
  subcases must reuse this ledger with explicit gate transitions; do not infer
  quiescence from a timeout or cancellation. The native fake host must expose a
  deterministic final barrier before destruction. No sleeps or new cleanup deadline.
- Snapshot preflight checks every frozen record against the declared ceilings and
  releases its charge back to zero. Failure subcases retain exact transport
  dispositions and distinguish controlled sink results from application success.

## Selected synchronous file-backend contract, 12 December 2026

The next acceptance batch uses an isolated native-owner file sink with the same
saved-v10 handler and two-item protocol. The adapter creates a fresh private
fixture directory, exclusively creates each fixed item path, checks write and
close, then reopens it and checks exact bytes and EOF before reporting commitment.
A separate exclusively created completion file records successful finalisation
only after both positive acknowledgements have been observed. Existing files
are never truncated. Adapter cleanup removes only paths it successfully created;
conflict sentinels belong to the fixture and must survive adapter cleanup.

This is process-observed completion, not fsync durability, atomic batch publication
or crash recovery. Calls are synchronous: the adapter admits no further work after
cancellation or expiry, but reconciles an already completed write without replay.
Its quiescence barrier requires all calls returned and every opened stream closed;
there are no callbacks or background workers. This establishes that selected
backend's quiescence, not asynchronous host cancellation in general.

The batch covers successful finalisation, Ack delivery pressure without duplicate
writes, item-path and completion-path conflicts, cancellation before write,
after write and after Ack delivery, completion observed after a shared deadline,
lost confirmation and corrupt readback. Deadline advancement, lost confirmation
and corruption are deterministic test injections, labelled separately from real
filesystem conflict behaviour. Actual unexpected stream-close failures fail the
fixture rather than claiming quiescence. Disk effects and stream counts are
checked independently of the owner ledger and remain inspectable after service
teardown, before fixture cleanup. This bounded contract has been self-reviewed
against the existing lease, acknowledgement and teardown ordering before coding.

The ten file scenarios are implemented in worker_application_file.h and run with
the existing eighteen controlled scenarios through the registered source-free
runner. Normal and supported ASan/UBSan checks pass. Isolated mutations that
replace exclusive creation with truncation, or ignore a readback mismatch, are
rejected by independent write-count and disposition assertions. Item conflict
also travels through a negative Ack into the saved handler's Error result,
retaining the existing snapshot-lifetime check. Canonical make check passes in 1173 seconds.
No runtime, compiler, bytecode or public source API changes are required.
