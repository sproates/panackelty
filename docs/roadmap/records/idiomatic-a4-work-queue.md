# A4: stateful work queue

GI#310 A4 delivery. The command/API contract was recorded before implementation.

Build a bounded in-memory task service and a command-line client using the public
HTTP package and State API. This is a shared checklist: tasks are added and marked
complete, not scheduled or executed. No leases, worker pool, persistence or
authentication are implied.

## Command and wire contract

```
work-queue serve PORT
work-queue add ORIGIN TITLE
work-queue list ORIGIN
work-queue complete ORIGIN ID
```

The installed spelling is `panack work-queue ...`. The service binds to
127.0.0.1 only. PORT is decimal 1–65535. ORIGIN is an HTTP(S) origin without a
query, fragment or non-root path. Titles contain 1–256 UTF-8 bytes, including
at least one non-space character, with ASCII control characters forbidden.
IDs are canonical decimal strings 1–128. They are identifiers, not JSON numbers.

| Request | Success |
| --- | --- |
| GET /health | 200, plain `ready` plus newline |
| GET /tasks | 200, version 1 and tasks in creation order |
| POST /tasks, `{"version":1,"title":"Review draft"}` | 201, version 1 and the new task |
| POST /complete, `{"version":1,"id":"1"}` | 200, version 1 and the completed task |

A task is `{"id":"1","title":"Review draft","done":false}`. Single-task
responses contain `task`; list responses contain `tasks`. Requests and responses
reject unknown fields, wrong types, duplicate keys and unsupported versions.
POST requires one Content-Type header exactly `application/json`. Requests with
queries are rejected. JSON request decoding is bounded to 4096 bytes; client
response decoding to 131072 bytes. Transport admits at most four requests and 16 open connections. Overflow may
return a plain HTTP 503 before the application runs.

Application errors use `{"version":1,"error":{"code":"...","message":"..."}}`:
400 malformed input, 415 media type, 422 domain/shape validation, 404 missing task
or route, 409 capacity reached. A full queue retains completed tasks; completing
one does not make room. IDs are never reused during a run. Repeated completion
returns the same completed task. A rejected mutation does not alter tasks.
Unsupported method/path combinations receive the same 404 route error.

Each mutation executes one pure transformation under State.update. Its returned
snapshot includes that operation's result; a subsequent read must not be used to
recover the result. GET returns one consistent snapshot. Concurrent admission
order is unspecified. A response or connection failure does not undo a committed
mutation. The client never retries POST automatically: an uncertain add may have
succeeded, so inspect the list before adding again.

The client writes validated JSON plus newline to stdout, errors to stderr. Exit
0 means success, 2 invalid command arguments, 1 transport/protocol/service/output
failure. Client requests have a 5-second deadline, 8192-byte header limit and
131072-byte body limit. Response shape, content type, expected status and requested
ID/title must agree before output. The service exits cleanly on SIGINT/SIGTERM,
releases its listener and loses its queue. Restarting begins empty.

## Acceptance

Focused pure-model/contract tests, source and saved-bytecode service/client
round trips, malformed peer responses, concurrent adds/completions, capacity,
shutdown/rebind, and packaged installed-command relocation. Teach strict wire
validation, atomic state transformations, mutation uncertainty and lifecycle
ownership in the guide. Reuse unchanged HTTP/compiler checks; no full verification.

Website: add a guide link when a release containing this application is selected.
No website publication or release assignment is part of this delivery.

## Delivery and evidence

The application separates its pure model, JSON contract, service, client and
command dispatch. The [guide](../../guides/WORK_QUEUE.md) adds B3-17–B3-21 and links
to canonical source. A create-only distribution utility includes the HTTP package
for existing pack/install commands; the development manifest keeps its ordinary
sibling dependency. No compiler, runtime, HTTP package or installer change was
needed.

Local focused acceptance passes for pure model/contract boundaries; source and
verified saved-bytecode round trips; 128 adds in batches of four concurrent callers;
unique IDs with each caller's own result; concurrent idempotent completion; full
capacity; malformed/oversized input; incompatible peers; startup failure,
shutdown/rebind and empty restart; packed installed service/client use after
source relocation. Linux additionally exercises console failure with `/dev/full`.
The complete local gate after the representation change took 21.78 seconds on the development Mac with reusable
compilation. This is test-run evidence, not a service throughput benchmark.

The first hosted run (53024349134, head 9d7a05f1) failed on both platforms when
encoding the maximum escaped-title list exceeded the five-second client transport
deadline. This was an application boundary failure, not accepted flakiness. The
service now retains each task's JSON representation inside the same atomic Store
update as the domain state. Only the changed task is encoded; list joins trusted
fragments. Encoding failure preserves the previous state, and the client returns
its validated wire document without encoding it again. The original capacity,
worst-case workload and five-second deadline are retained. Hosted rerun evidence
is recorded on the PR; no broader JSON/VM optimisation is included here.

Self-review corrected an initial mistaken assumption that listen blocks, accounted
for worst-case JSON escaping in the response bound, and made admission limits
explicit after the 16-caller trial received HTTP 503. The correctness test now uses
the documented four-request admission bound; a simulated plain 503 checks client
failure handling. The client neither retries nor hides overload. A maximum-title
list exceeds 64 KiB and checks chunked output. Snapshot work is bounded by 128
retained tasks; no unbounded history, polling loop or background application task
is added. There is no general performance or public-deployment acceptance claim.

Documentation, workflow routing, layout and fixture-inventory checks accompany the
exclusive manual `work_queue` Linux/macOS gate. Exact-head hosted results are
recorded on the delivery PR and GI#310. No full verification was run.

A1, A3 and A4 now provide a crawler, configured developer tool and stateful service.
A2/A5/A6, broader B3 coverage and independent B5 adaptation/acceptance remain.
The separate public worker API is not a prerequisite or part of this delivery.
