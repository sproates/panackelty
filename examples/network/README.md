# Network examples

These examples use the native toolchain. Use [alpha.15](../../docs/guides/INSTALLATION.md)
for the released TCP and routed HTTP examples. The uptime example below requires
the alpha.16 development toolchain. Run them from the root of the extracted archive with `./bin/panack`.
The same command path works in a built source checkout.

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

## HTTP healthcheck with uptime (alpha.16 development)

The [uptime service](http_uptime/README.md) keeps its start instant in immutable
context and awaits the monotonic clock inside `/health`. It also reads a service
name through `stdlib/environment/async`. This requires the development toolchain
with async stdlib imports; alpha.15 does not support this example.

## Diagnostic HTTP client (alpha.16 development)

The [diagnostic client](http_diagnostic_client/README.md) uses `http/client/async`,
explicit bounds and rendered transport details. It distinguishes received HTTP
error statuses from failed requests.

## Shared request count and uptime (alpha.16 development)

The [closure version](http_state_closure/README.md) retains an immutable start instant
and State handle in an anonymous handler. The [contextual version](http_state_contextual/README.md)
uses a named handler with the same data in an explicit context. Both increment the
shared count atomically, await the clock and return the same status/count semantics.
They require the alpha.16 development toolchain.
