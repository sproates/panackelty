# Network examples

Use the matching native alpha.20 toolchain and packages for the current
[catalogue baseline](../../docs/guides/EXAMPLES.md). Run from the repository or
extracted archive root with `./bin/panack`. Introduction versions below describe
history, not a requirement to install an older compiler.

| Example | What it demonstrates |
| --- | --- |
| [Typed HTTP services](typed_http/README.md) | Two independent services, explicit JSON contracts and bounded POST requests (alpha.17) |
| [TCP exchange](tcp_exchange.panack) | A bounded request/response exchange; requires a listening peer |
| [Finite TCP server](tcp_serve.panack) | Explicit client counts, concurrency and deadlines |
| [Routed HTTP server](http_server/README.md) | GET and POST handlers with response writers (alpha.14) |
| [Contextual HTTP server](http_contextual_server/README.md) | Shared typed configuration, query access and fallback routing (alpha.14) |

The [local ESI include example](esi_includes/README.md) serves two pages that share an editable HTML fragment.

For ordinary directory serving use [panack-http-server](../../tools/http-server/README.md).
For application HTTP APIs and limitations, read the [HTTP package guide](../../packages/http/README.md).

## HTTP healthcheck with uptime

The [uptime service](http_uptime/README.md) keeps its start instant in immutable
context and awaits the monotonic clock inside `/health`. It also reads a service
name through `stdlib/environment/async`. These async imports are included in the alpha.20 baseline.

## Diagnostic HTTP client

The [diagnostic client](http_diagnostic_client/README.md) uses `http/client/async`,
explicit bounds and rendered transport details. It distinguishes received HTTP
error statuses from failed requests.

## Shared request count and uptime

The [closure version](http_state_closure/README.md) retains an immutable start instant
and State handle in an anonymous handler. The [contextual version](http_state_contextual/README.md)
uses a named handler with the same data in an explicit context. Both increment the
shared count atomically, await the clock and return the same status/count semantics.
Both are included in the alpha.20 baseline.

## Stateful application

The [work queue](work_queue/README.md) combines a bounded in-memory service with a
command-line client. Its [guide](../../docs/guides/WORK_QUEUE.md) explains atomic
State updates, concurrent requests, strict JSON and installation.
