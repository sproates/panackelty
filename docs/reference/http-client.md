# HTTP Client reference

**API stability during alpha:** APIs may change between alpha releases without
advance notice. This repository reference follows its package source; use a
matching toolchain. Earlier alpha versions aren't maintained. Versioned
documentation starts with the first non-alpha release.

Use `http/client/async` to make HTTP or HTTPS GET and POST requests from a native Panackelty
program. The client checks TLS certificates and hostnames, limits response sizes
and returns errors as values. It isn't available in the browser playground.

For incoming requests, see the [Server Reference](http-server.md) and
[Server Playbook](../guides/HTTP_PLAYBOOK.md).

## Diagnostic async client

Use `http/client/async` when you need diagnostic errors, including available
transport and TLS details. Both imports are async clients and share the
GET response and limit contracts below. POST is available only through the
diagnostic import. The imports differ in their error type;
see [HttpClientError](#alpha16-detailed-errors).

## Import and dependency

```panack
import http/client/async as client
```

The compatibility import is `import http/client as client`. It returns
`HttpError` directly instead of `HttpClientError`.

Add an `http` dependency pointing to the release package's `packages/http`
directory. Dependency paths are relative to your application's `panack.json`.
Both imports re-export `Header`, `Response` and `HttpError` from `http/types`.
The diagnostic import also exports `HttpClientError`.

## get

```panack
async get(url: Str): Result[Response,HttpClientError]
```

With the compatibility `http/client` import:

```panack
async get(url: Str): Result[Response,HttpError]
```

**Parameters**

- `url: Str`: a supported absolute HTTP or HTTPS URL.

**Returns:** `Result[Response,HttpClientError]` with the diagnostic import, or
`Result[Response,HttpError]` with the compatibility import. `Ok` contains the
complete bounded response.

Send one GET request and wait for the response. Call it with `await` from an
async function. `url` must be a supported absolute HTTP or HTTPS URL.

The default timeout is 10 seconds, with up to 64 KiB of response headers and
1 MiB of response body. A valid response returns `Ok(Response)`, including HTTP
errors such as 404 or 500. Check `response.status` to decide what those mean for
your application.

**Errors:** Network, URL and protocol failures return `Error`. The diagnostic
client wraps the [HttpError](#httperror) category in `HttpClientError`; the
compatibility client returns that category directly.

## post

Added for alpha.17; available through `http/client/async`.

```panack
async post(url: Str, body: Bytes, content_type: Str): Result[Response,HttpClientError]
```

**Parameters**

- `url: Str`: a supported absolute HTTP or HTTPS URL.
- `body: Bytes`: the complete request body; empty bodies are valid. The encoded
  request, including headers and body, must fit within 64 KiB.
- `content_type: Str`: 1–256 printable ASCII characters, sent as `Content-Type`.
  Control characters, including CR and LF, are rejected.

**Returns:** `Ok(Response)` for a complete HTTP response, including HTTP error
statuses. Defaults are 10 seconds, 64 KiB of response headers and 1 MiB of
response body. The client adds a byte-counted `Content-Length`, sends one POST
and closes the connection. It does not follow redirects or retry the request.

**Errors:** `InvalidRequest` for an oversized encoded request or invalid content
type; otherwise the diagnostic client's URL, transport and protocol errors.
The client does not interpret the body or validate a media-type grammar beyond
the header safety bounds. JSON serialization and application contracts belong
to the caller.

```panack
response <- await client.post(url, encoded_json.encode_utf8(), "application/json")
```

See the [typed HTTP guide](../guides/TYPED_HTTP.md) for a complete two-service use.

## post_with_limits

```panack
async post_with_limits(url: Str, body: Bytes, content_type: Str, limits: ClientLimits): Result[Response,HttpClientError]
```

**Parameters:** the same URL, body and content type as `post`, plus
`limits: ClientLimits` for the timeout, response-header and response-body bounds.
These limits do not change the 64 KiB maximum for the complete encoded request.

**Returns:** the same `Result[Response,HttpClientError]` as `post`.

**Errors:** the same errors as `post`, plus `InvalidLimits` for a zero or
out-of-range limit. Response-bound violations return `LimitExceeded`.

```panack
response <- await client.post_with_limits(url, body, "application/json",
  client.ClientLimits(2000, 8192, 4096))
```

## get_identified

Added for alpha.17; not provided by alpha.16.

```panack
async get_identified(url: Str, limits: ClientLimits, agent: Str): Result[Response,HttpClientError]
```

Available through `http/client/async`, including its crawler re-export.

**Parameters:** `url` is an absolute supported HTTP(S) URL; `limits` supplies
timeout/header/body bounds as for `get_with_limits`; `agent` is an optional
User-Agent value, at most 256 printable ASCII bytes. An empty value omits the
header. The narrower crawler product-token rule belongs to crawl site policy.

**Returns:** a complete bounded response, including HTTP error statuses.
It does not follow crawler scope, robots or pacing policy merely because it is
called through `crawl.client`.

**Errors:** the same transport/protocol/limit errors as `get_with_limits`, plus
`InvalidRequest` for an oversized agent or control/non-ASCII characters, including
CR/LF. There is no partial response on failure.

```panack
response <- await client.get_identified(url, client.ClientLimits(3000,8192,65536), "MyTool")
```

## get_with_limits

```panack
async get_with_limits(url: Str, limits: ClientLimits): Result[Response,HttpClientError]
```

With the compatibility `http/client` import:

```panack
async get_with_limits(url: Str, limits: ClientLimits): Result[Response,HttpError]
```

**Parameters**

- `url: Str`: a supported absolute HTTP or HTTPS URL.
- `limits: ClientLimits`: timeout, response-header and response-body bounds.

**Returns:** The same result and error types as [get](#get), using the supplied
limits. `Ok` contains the complete bounded response.

Make the same GET request with your own timeout and response limits. All three
limits must be positive and within the maximum values below; otherwise the call
returns the `InvalidLimits` category before making a request.

```panack
client.ClientLimits(5000, 16384, 65536)
```

This allows five seconds, 16 KiB of headers and 64 KiB of body data. The timeout
covers the transport operation, including DNS, connection, TLS and data transfer.

**Errors:** The same categories as [get](#get), including `InvalidLimits`,
`Timeout` and `LimitExceeded`. A failure returns no partial response.

## ClientLimits

```panack
record ClientLimits {
  timeout_ms: Nat,
  header_limit: Nat,
  body_limit: Nat
}
```

- `timeout_ms`: Timeout in milliseconds. The default is 10000 (10 seconds),
  and the maximum is 60000 (60 seconds).
- `header_limit`: Maximum response header size in bytes. The default and maximum
  are both 65536 (64 KiB).
- `body_limit`: Maximum response body size in bytes. The default and maximum
  are both 1048576 (1 MiB).

## Response and Header

```panack
record Header {
  name: Str,
  value: Str
}

record Response {
  status: Nat,
  headers: [Header],
  body: Bytes
}
```

`status` is the HTTP status code. `headers` keeps the received order and repeated
fields, so don't assume that a header name occurs only once. `body` contains the
response bytes after HTTP framing has been removed. Decode it as UTF-8 only when
you know the response contains UTF-8 text. These records have no client-specific
methods; read their fields directly.

## Shared Request record

`http/types` also exports this plain data record:

```panack
record Request {
  method: Str,
  target: Str,
  headers: [Header],
  body: Bytes
}
```

`method` is the HTTP method, `target` is the request target, and `headers` and
`body` hold the request data. The GET facade builds requests internally and
doesn't accept this record as an argument. This is a different type from
`http/server.Request`, which is the request passed to routed server handlers
and has the accessors described in the Server Reference.

## Supported URLs and HTTP behaviour

Use lowercase `http://` or `https://`, followed by an ASCII DNS name or dotted
IPv4 address. An optional port must be between 1 and 65535. The default ports are
80 and 443. An omitted path becomes `/`; a query string is allowed.

URLs are limited to 8192 bytes. IPv6 addresses, credentials in the URL, fragments,
spaces, control characters and other schemes aren't supported. Encode non-ASCII
characters in paths and query strings before passing the URL.

The client sends HTTP/1.1 GET with `Accept-Encoding: identity` and
`Connection: close`. It handles fixed-length, chunked and connection-close
response bodies. It doesn't follow redirects, decompress content, reuse
connections or provide cookies, proxies, authentication helpers, custom request
headers or request bodies. A redirect is returned as an ordinary response.

HTTPS uses the platform libcurl trust configuration and verifies both the
certificate chain and hostname. `CURL_CA_BUNDLE` can select a PEM CA bundle;
there is no option to disable verification. Linux release users need the libcurl
runtime library; macOS uses the system library. No C build tools are needed to
use an extracted release package.

## HttpError

The shared `HttpError` enum is available through `http/client` and `http/types`.
Its string payloads explain the failure; don't depend on their exact wording.

- `InvalidUrl(Str)`: The URL is malformed or uses an unsupported form.
- `InvalidLimits`: A supplied limit is zero or exceeds the supported maximum.
- `UnsupportedHost`: The hostname or address isn't supported, including IPv6.
- `DnsFailure`: The hostname couldn't be resolved.
- `ConnectFailure`: A connection couldn't be established.
- `TlsVerificationFailure`: The server certificate or TLS trust configuration could not be verified. This does not distinguish a hostname mismatch, an untrusted or expired certificate, or a local trust-store problem.
- `TlsFailure`: Another TLS connection failure occurred; a verification failure has not been identified.
- `Timeout`: The operation exceeded its deadline.
- `ProtocolError(Str)`: The response is malformed, incomplete or ambiguously framed.
- `LimitExceeded(Str)`: A response exceeded a size limit.
- `UnsupportedVersion(Str)`: The HTTP version isn't supported.
- `UnsupportedTransferEncoding`: The response uses an unsupported transfer encoding.
- `InvalidResponse`: The response couldn't be represented as a valid result.
- `TransportFailure(Str)`: Another transport failure occurred.
- `Cancelled`: Shared enum variant; the GET facade doesn't expose a cancellation method.
- `UnsupportedMethod(Str)`: Shared protocol variant; the GET facade doesn't accept a method argument.
- `InvalidRequest`: Shared protocol variant; the GET facade constructs the request itself.

Import variants explicitly when matching a particular failure, for example
`import http/client::{HttpError.Timeout}`. Handle other failures too. Task
cancellation is governed by the async runtime; the presence of `Cancelled` in the
shared enum doesn't promise that cancelling a task returns a normal result.

## Try a complete client

This example uses the compatibility import. The diagnostic import accepts the
same calls; its richer error value can be rendered with `problem.render()`.

Start the server from the [playbook](../guides/HTTP_PLAYBOOK.md#your-first-server).
Create a directory called `http-client-example` beside your extracted `panackelty`
directory, then save this as `http-client-example/src/main.panack`:

```panack
import http/client as client
import stdlib/async_host as host

async main(): Unit {
  match await client.get("http://127.0.0.1:8080/") {
    Ok(response) => {
      status = response.status
      ignored = await host.stdout("Status: ${status}")
      body_written = await host.stdout(response.body.decode_utf8())
      ()
    },
    Error(problem) => {
      ignored = await host.stderr("The HTTP request failed")
      await host.exit(1)
    }
  }
}
```

Save this as `http-client-example/panack.json`:

```json
{
  "schema": 1,
  "package": "examples.http_client",
  "version": "0.1.0",
  "language": "modules-v1",
  "toolchain": "0.1.0-alpha.17",
  "source": "src",
  "entry": "main.panack",
  "exports": {},
  "dependencies": {
    "http": { "path": "../panackelty/packages/http" }
  }
}
```

From the directory containing both folders, run:

```sh
./panackelty/bin/panack deps lock --project http-client-example/panack.json
./panackelty/bin/panack run --project http-client-example/panack.json
```

The output starts with `Status: 200`, followed by `hello from Panackelty HTTP server`.
The body already ends with a newline, so printing it adds a blank line. To try
custom limits, replace `client.get(...)` with
`client.get_with_limits("http://127.0.0.1:8080/", client.ClientLimits(5000, 16384, 65536))`.

### Migrating TLS error handling

Certificate and trust verification failures now use `TlsVerificationFailure`
in both client facades and `http/stream`. Existing exhaustive matches over
`HttpError` need this additional case. Handle both TLS cases if the old handler
was intended to cover every TLS failure. Neither category is a reason to disable
certificate verification or to retry automatically. The native transport and
its verification settings are unchanged.

## Alpha.16: detailed errors

### HttpClientError

```panack
record HttpClientError {
  kind: HttpError,
  transport: Option[HttpStreamError],
  endpoint: Option[Str]
}
```

- `kind`: the [HttpError](#httperror) category for control flow.
- `transport`: the underlying transport failure when one is available, including
  TLS details. URL, limit and protocol errors may have no transport error.
  Native diagnostic text is available through `transport.native` for explicit
  inspection. Treat it as potentially sensitive, untrusted diagnostic text; do
  not print it automatically. TLS `render()` messages use controlled wording.
- `endpoint`: the scheme, host and port as text when the URL was parsed and a
  request attempted. It excludes the request path and query.

### HttpClientError.render()

```panack
pure render(): Str
```

**Parameters**

None.

**Returns:** `Str`, a human-readable explanation with available endpoint and transport details.

Pure. Match `kind` for control flow; do not parse the rendered wording.

The diagnostic import was added in alpha.16. The original `http/client` and
blocking `http/stream` remain compatible. Try the complete
[diagnostic client example](../../examples/network/http_diagnostic_client/README.md).
