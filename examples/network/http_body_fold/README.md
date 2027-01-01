# Count an HTTP response body without retaining it

Run against an intended local HTTP peer, using the matching native alpha.20 APIs:

```sh
./bin/panack run --project examples/network/http_body_fold/panack.json http://127.0.0.1:8082/
```

The example is available in the development checkout, not the alpha.20 archive.
It prints `HTTP STATUS; COUNT body bytes.` The callback counts body chunks after
the package has handled HTTP framing. Content-Length, chunked transfer and
connection-close bodies are supported by the public `http/stream` API.

The timeout is two seconds for the stream; the body limit is 4096 bytes. A 404
is reported with its body count and exits 1. Transport/protocol/budget failures
print a diagnostic on stderr and exit 1; wrong argument count exits 2. The stream
is closed after a successful or failed fold, and a cleanup failure is preserved.
The ordinary fold is synchronous and should not be inserted into an async server
handler. It counts bytes, not characters, and does not decode individual chunks.

See the [composition guide](../../../docs/guides/COMPOSITION_EXAMPLES.md) for the
raw async transport comparison, error policy and source/saved acceptance.
