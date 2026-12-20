# Exchange typed messages over HTTP

A type checked inside one process says nothing about bytes received from another
process. This example makes that boundary explicit: decode JSON, validate its
shape and version, then construct a Panackelty record. The same checks apply to
responses coming back from the other service.

The complete [project](../../examples/network/typed_http/README.md) has two source
files: [contract.panack](../../examples/network/typed_http/src/contract.panack)
defines the wire contract, and [main.panack](../../examples/network/typed_http/src/main.panack)
runs either service. It uses the alpha.17 language and HTTP package. The matching
toolchain must be installed; the alpha.16 release does not provide the POST API.

## Run the two services

Open a terminal in the example project's directory. Start the greeting service:

```sh
panack run greeting 8085
```

In another terminal in the same directory, start the gateway:

```sh
panack run gateway 8086 http://127.0.0.1:8085/greet
```

These are independent OS processes. The gateway communicates with the greeting
service over HTTP; it does not call its handler locally or share mutable state.
Both bind to `127.0.0.1`. If either port is occupied, choose another and update the
upstream URL or request accordingly. A startup failure prints a diagnostic and
exits with status 1. `GET /health` returns `ready` after a listener starts.

Send a request to the gateway:

```sh
curl -H 'Content-Type: application/json' \
  --data-binary '{"version":1,"name":"Ada"}' http://127.0.0.1:8086/welcome
```

The gateway validates the request and sends it to `/greet`. The greeting service
returns a response, which the gateway validates before forwarding:

```json
{"version":1,"message":"Hello, Ada!"}
```

Press Ctrl-C in both service terminals when finished. Each listener uses the
HTTP runtime's normal process shutdown. An outgoing request has a two-second
timeout, an 8 KiB response-header limit and a 4 KiB response-body limit. It has no
automatic retries or redirects.

## Define the contract once

The application types are small:

```panack
pub record GreetingRequest { name: Str }
pub record GreetingResponse { message: Str }

pub pure greet(request: GreetingRequest): GreetingResponse {
  { message: "Hello, ${request.name}!" }
}
```

The codec adds `"version":1` to the wire representation. It accepts exactly
`version` and `name` in requests, and exactly `version` and `message` in responses.
The version must be the JSON numeric value 1. Unknown versions and extra fields
are rejected, so a contract change needs an explicit codec/version decision.
This is a deliberately strict example, not a general compatibility policy.

The codec checks valid UTF-8 and JSON, rejects duplicate keys, and limits input
to 4 KiB, nesting to four levels and decoded values to eight nodes. Names contain
1–80 UTF-8 bytes; messages contain 1–128 bytes. JSON escaping comes from
`stdlib/json`, so quotes, newlines and Unicode remain data. Encoding validates
the record fields too: constructing a record directly does not bypass the wire
contract's bounds.

Handlers first call `decode_request`. Only a successful result reaches `greet`.
The gateway uses `encode_request` before the POST and `decode_response` afterwards.
The contract stays in ordinary Panackelty code, with explicit `Result` values.

## Send the request

The gateway's HTTP call uses the public diagnostic client:

```panack
received <- await client.post_with_limits(
  upstream, wire, "application/json", client.ClientLimits(2000, 8192, 4096)
) or problem {
  await reject(response, 502, "transport: " + problem.render())
  return Ok(())
}
```

Here `wire` is the encoded request as `Bytes`. The client frames the POST,
calculates `Content-Length` from bytes and returns a bounded HTTP response.
An HTTP 503 is a received response, not a transport error: the gateway checks
`received.status` separately, then checks the response contract. See the
[client reference](../reference/http-client.md#post) for the reusable API.

## See failures at the boundary

Change `version` to 2 in the curl command. The gateway returns HTTP 422 with
`contract: Expected version 1.` A numeric `name`, a missing field or an unknown
field also returns 422. Invalid JSON or UTF-8 returns 400. This example accepts
the exact request media type `application/json`; other values return 415.

Stop the greeting service and repeat the valid request. The gateway returns 502
with a `transport:` diagnostic. If an upstream service responds with an HTTP
error, the prefix is `upstream-status:`. If it responds successfully but sends
invalid JSON or an incompatible record, the prefix is `upstream-serialization:`
or `upstream-contract:`. Such a response is never returned as a successful typed
greeting. A failed request does not stop either listener.

These detailed errors are useful for a local demonstration. A public service
would normally log upstream detail and return a less revealing error to callers.
Authentication, persistence, request retries and service discovery are outside
this example.

## Make a project you can share

The repository example refers to the repository's HTTP package. To own and
publish an independent copy, create a project with the bundled HTTP dependency:

```sh
panack init my-greeting --http
```

Replace its generated `src/main.panack` with this example's `main.panack`, and
copy `contract.panack` beside it. These are your application sources; consumers
do not need a Panackelty source checkout. The generated project already includes
its portable HTTP dependency and a named command.

```sh
cd my-greeting
panack run greeting 8085
```

Stop it, then package and install it:

```sh
panack pack --output ../my-greeting.tar.gz
panack install ../my-greeting.tar.gz --offline
panack my-greeting greeting 8085
```

In another terminal, run
`panack my-greeting gateway 8086 http://127.0.0.1:8085/greet`.
See [share a tool](SHARE_A_TOOL.md) for publishing, installation and updates.
Consumers launch both services through `panack`; no extra executable needs to
be added to PATH.

## Acceptance

`tests/typed_http.sh` runs independent services in source and saved-bytecode
modes, checks exact replies, rejects malformed and incompatible messages in both
directions, and exercises upstream status and connection failures. It also
checks empty/binary POST bodies, GET compatibility, rejected header injection,
request/response bounds, and a packed project compiled after relocation.
Every background process is stopped and reaped by the test fixture.
