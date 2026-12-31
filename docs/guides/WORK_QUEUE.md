# Build a stateful work queue

This application gives a small team a shared checklist. One process owns the
queue; other terminals add tasks, list them and mark them complete. The useful
part of the example is how the service joins strict input validation, atomic
state changes and a client that checks what it receives.

It does not execute tasks. For running commands in order, use the
[developer tool](DEVELOPER_TASKS.md). For the distinction between immutable route
configuration and shared state, see the [HTTP playbook](HTTP_PLAYBOOK.md).

## Run it

Use native alpha.20 or a matching development toolchain with this source checkout.
From `examples/network/work_queue`, start the service:

```sh
panack run serve 8090
```

In another terminal in the same directory:

```sh
panack run add http://127.0.0.1:8090 'Review the release notes'
panack run add http://127.0.0.1:8090 'Check the installation guide'
panack run list http://127.0.0.1:8090
panack run complete http://127.0.0.1:8090 1
```

The first add returns:

```json
{"version":1,"task":{"id":"1","title":"Review the release notes","done":false}}
```

List returns a versioned `tasks` array in creation order. Complete returns the
selected task with `done:true`. Completing it again succeeds with the same result.
Press Ctrl-C in the service terminal to stop it. Restarting starts an empty queue.

The service binds only to `127.0.0.1`. It has no authentication or persistence;
use it on a trusted local machine. The client accepts HTTP(S) origins, but this
service itself speaks plain HTTP and is not a public internet deployment recipe.
Do not expose its port through a proxy without designing the missing controls.

## Install a named command

The development manifest imports the sibling HTTP package. A distribution needs
that dependency inside its own directory. The included Panackelty preparation
utility copies bounded, regular source files into a create-only staged directory;
it refuses links and existing destinations. From the repository root:

```sh
mkdir -p build
panack run examples/network/work_queue/prepare.panack "$PWD" "$PWD/build" work-queue-dist
panack deps lock --project build/work-queue-dist/panack.json
panack install --path build/work-queue-dist --offline
```

Now use `panack work-queue serve 8090`, `panack work-queue list
http://127.0.0.1:8090`, and the other commands from any directory. No additional
executable or PATH entry is needed. The installed application owns its copy of
the sources, so moving the prepared directory does not break it. A publisher can
use the existing `panack pack` workflow on the prepared project. This example
has not been published as an independently versioned application.

## The API

| Method and path | Input | Success |
| --- | --- | --- |
| GET `/health` | None | 200, `ready` followed by newline |
| GET `/tasks` | None | 200, `{"version":1,"tasks":[...]}` |
| POST `/tasks` | `{"version":1,"title":"Review draft"}` | 201, `{"version":1,"task":{...}}` |
| POST `/complete` | `{"version":1,"id":"1"}` | 200, the completed task |

POST requires exactly one `Content-Type: application/json` header. Unknown fields,
duplicate JSON keys, unsupported versions, wrong types and query parameters are
rejected. Unsupported method/path combinations return 404. The application uses
400 for malformed JSON/UTF-8, 415 for the media type, 422 for invalid fields,
404 for a missing task and 409 when the queue is full. Error bodies have this shape:

```json
{"version":1,"error":{"code":"missing","message":"Task does not exist."}}
```

Titles contain 1–256 UTF-8 bytes, cannot be all ASCII spaces and cannot include
ASCII control characters. This is byte validation, not Unicode normalisation or
a claim to recognise every visually blank string. IDs are decimal strings from
`"1"` to `"128"`, without leading zeroes. Keeping them as identifiers avoids
suggesting that callers should do arithmetic on them.

The queue retains at most 128 tasks, including completed tasks. Completion does
not release capacity. The fixed limit keeps both state and a complete list
response bounded; this first version deliberately has no deletion or pagination.
JSON requests are limited to 4096 bytes. The underlying HTTP listener also has
a limit of four admitted requests and 16 open connections, with HTTP 503 on
capacity overflow. These limits can reject a request before the
application produces its JSON error body.

## One state change, one result

[model.panack](../../examples/network/work_queue/src/model.panack) contains pure
operations. It knows nothing about sockets or response writers. Each operation
returns a new queue containing the tasks and the result of that operation.

[service.panack](../../examples/network/work_queue/src/service.panack) stores that
queue in `State[Store]`, together with each task's encoded JSON. Adding a task uses a single `state.update` to check the
bound, assign an ID and append the task. The returned snapshot also contains the
correct result for that caller. Reading the cell again to find the result would
be wrong: another request might already have changed it.

The same update encodes just the changed task, using the public JSON encoder. A
list joins these trusted fragments with fixed array punctuation. Domain state and
its encoded representation commit together, so a list cannot contain stale task
data. This avoids re-encoding every unchanged title on each read. A failed encode
leaves the previous domain state intact. The client also preserves the validated
wire document rather than encoding it again.

The same rule makes completion idempotent without a read-then-write race. A list
reads one snapshot, so it does not mix tasks from different versions. Concurrent
adds have unique IDs, but their admission order is unspecified. HTTP owns the
request tasks; this application does not create workers or demonstrate a general
worker-spawning API.

## Failure does not always mean nothing happened

The state change commits before the response is sent. If the connection breaks
at that point, the client cannot know whether an add succeeded. It reports the
failure and does not retry. Inspect the list before deciding to add again.
Identical titles are allowed, so a title is not an idempotency key.

Completion can safely be repeated for the same ID while this service process
remains alive. IDs restart at 1 after a restart; they do not identify tasks across
service lifetimes. Rejected requests leave tasks unchanged.

The client gives each request a five-second deadline, an 8192-byte header limit
and a 131072-byte response-body limit. It checks JSON structure, content type,
expected HTTP status and the relevant title or ID before writing JSON to stdout.
Output is chunked to respect the console API's per-write limit. A later write
failure can leave partial output; consumers must check the exit status and parse
a complete document.

Exit 0 means success, 2 means invalid command arguments and 1 means a transport,
protocol, service or output failure. Diagnostics go to stderr. The service destroys its listener if startup fails. A successful `listen` starts
the runtime-owned service and returns; the runtime keeps it alive after `main`
returns and releases it on SIGINT/SIGTERM. Calling `destroy` immediately after a
successful `listen` would stop the service immediately.

## Focused checks and teaching coverage

Run `sh tests/work_queue.sh` from the repository root. It checks the pure model
and wire contract, source/saved execution, malformed requests and peers, concurrent
mutations up to capacity, shutdown/rebind and installed relocation. It does not
run the whole compiler or runtime verification suite.

The application contributes these practical learning units to the
[examples programme](../roadmap/records/idiomatic-panackelty-programme.md):

| Unit | What to learn | Boundary case |
| --- | --- | --- |
| B3-17 | Translate a strict wire contract into domain values | Wrong kinds, unknown fields and byte limits |
| B3-18 | Return a mutation's result atomically with its state | Concurrent callers and full capacity |
| B3-19 | Separate immutable snapshots from shared State | List during mutation; repeat completion |
| B3-20 | Validate a peer before trusting its output | Wrong status, media type, shape or task identity |
| B3-21 | Own a service's lifetime and explain uncertain outcomes | Shutdown, restart and a lost mutation response |

These are application-level composition lessons, not five new standard-library
features. The [smaller typed HTTP example](TYPED_HTTP.md) remains useful for learning
just the request/response boundary.
