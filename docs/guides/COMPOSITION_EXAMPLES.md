# Timing, streaming and finding failures

These lessons finish the selected B3 curriculum with complete programs for the
parts that are easy to get wrong when composing I/O. The applications remain
the canonical examples for subprocesses, publication, services and crawling.
You don't need to copy a second implementation of those workflows.

The source lives on `next`, not in the alpha.20 distribution. The examples use
public native APIs available in alpha.20. Use a matching native toolchain and a
checkout containing the linked sources. The crawler's corrected FIFO pacing is
newer than alpha.20; see the [catalogue guide](CATALOGUE_COLLECTION.md).

From the repository root:

```sh
./bin/panack run examples/io/composition/deadlines.panack
./bin/panack run examples/io/composition/gzip_boundaries.panack
./bin/panack compile examples/io/composition/deadlines.panack -o /tmp/deadlines.bc
./bin/panack run /tmp/deadlines.bc
```

Installed users can run their own source copies with `panack`. Package projects
use `--project` and their checked-in manifest/lock, as in the other application
guides. These examples are learning programs, not additional installed commands.

## Time is a budget

[Deadlines](../../examples/io/composition/deadlines.panack) derives instants from
one clock read, then checks three decisions: nine milliseconds fit before a
10 ms deadline, exactly 10 ms do not, and an expired deadline cannot admit even
zero additional work. That strict boundary is the example's chosen policy.
It is tested through arithmetic, so a busy machine does not have to wake on an
exact tick for the example to pass.

A duration and an instant serve different purposes. A duration is an amount of
time; adding it to an instant gives another instant. `difference` measures elapsed
time. `from_seconds(1/8)` gives exactly 125000000 nanoseconds; `1/3` of a second
cannot be represented as a whole number of nanoseconds and returns an error.
Representation in nanoseconds does not promise nanosecond clock accuracy.

The final sleep checks only that the clock hasn't moved backwards. It does not
assert that sleeping for a millisecond takes exactly a millisecond. Compare the
smaller [async timing example](../../examples/async_timing.panack) and the
[uptime service](../../examples/network/http_uptime/README.md): uptime uses a
monotonic start instant held in immutable context, rather than a calendar date.

Compute a deadline once for a multi-step operation. Creating a fresh two-second
budget on every read could let an operation run indefinitely. The HTTP stream's
opening timeout covers time between reads as well as transport work. The
[developer task runner](DEVELOPER_TASKS.md) instead supplies each configured child
with its documented execution limit. Those are different contracts.

`await` marks effectful async work; it doesn't create a worker. A clock read can
complete immediately. A timer or network read can suspend the current task.
Use `time/async` inside an async handler. Blocking ordinary I/O belongs in an
ordinary command, not in a cooperative handler that must let other work progress.

## Choose body streaming or raw transport deliberately

For an HTTP response body, use the [body-fold project](../../examples/network/http_body_fold/README.md):

```sh
./bin/panack run --project examples/network/http_body_fold/panack.json http://127.0.0.1:8082/
```

Start an intended local peer first, for example the [HTTP tool](../../tools/http-server/README.md).
The fold callback receives body bytes after HTTP framing is handled by the
package. Content-Length, chunked transfer and connection-close bodies therefore
produce the same kind of count. The example keeps only a count rather than
accumulating the whole response. It rejects malformed/truncated framing and
limits the body to 4096 bytes. HTTP 404 still has a response and a body; the
command prints that summary, then exits with status 1 by its application policy.

The public `http/stream` fold is ordinary synchronous I/O. Its callback returns
a new accumulator in `Result`; it does not launch async work. The stream is
closed after either the fold's success or its returned failure. Closing failure
is reported too. Do not retain and reuse the response handle after closing it.

[Raw stream bytes](../../examples/io/composition/http_stream_bytes.panack) teaches
the lower-level async resource boundary separately:

```sh
./bin/panack run examples/io/composition/http_stream_bytes.panack 8082
./bin/panack run examples/io/composition/http_stream_bytes.panack 8082 1
```

The first command counts the complete wire response, including HTTP headers and
framing. The second deliberately gives it a one-byte response budget. This is
not an HTTP body parser. Use the body fold or [async client](../reference/http-client.md)
when you need HTTP status, headers and decoded framing.

An empty read means end of stream. A nonempty chunk is an arbitrary byte boundary,
not necessarily a complete line, HTTP field or UTF-8 scalar. The counter never
decodes individual chunks. For bounded text, assemble the permitted bytes and
then decode, as in the [practical input example](PRACTICAL_IO_EXAMPLES.md).

The raw example has a fixed loopback destination, validates its port and budget,
and counts without retaining chunks. Its 65536-byte default applies to all wire
bytes. It saves the operation's result, closes the stream, then returns the result.
If both work and cleanup fail, it preserves both messages. No exception or
`finally` mechanism is involved. For a controlled deadline exercise, the focused
check copies this source, requests the fixture’s delayed route and selects a
one-millisecond timeout. Both source and saved execution must report the deadline.

## A status is different from a failed connection

The existing [diagnostic client](../../examples/network/http_diagnostic_client/README.md)
shows the higher-level async decision:

```sh
./bin/panack run --project examples/network/http_diagnostic_client/panack.json http://127.0.0.1:8082/missing
```

A received 404 is a successful transport exchange with an HTTP error status.
A connection failure, deadline or TLS verification failure arrives as `Error`.
Use the error's `render()` method to retain the available native detail. Do not
infer an expired certificate from a generic TLS failure, or disable verification
to make the example succeed. The controlled TLS fixture checks a specific wrong
hostname against a private test CA; it does not depend on an external website.

## Decode compressed input incrementally

[Gzip boundaries](../../examples/io/composition/gzip_boundaries.panack) feeds a
known gzip member in pieces of at most three bytes. Each decoding result reports
how much input it consumed. Advance by that amount and resubmit the unconsumed
suffix; do not assume that offering a chunk consumes all of it. Mark input final
only when the slice reaches the end of the supplied compressed data.

The output budget is chosen when the decoder is created. Five bytes allow the
message `hello`; four bytes produce `OutputLimitExceeded`. The same program
checks truncated input, invalid gzip and an alias used after close. Its short
messages are deliberate domain translations of those error kinds; unexpected
errors retain the standard renderer. It stores only this small message. A larger
consumer should process output chunks as they arrive rather than joining them
into one unbounded byte buffer.

Finishing gzip decoding does not close its handle. The example closes after
success and failure, preserving a cleanup error. In contrast,
[SHA-256 finish](../../examples/async_digest.panack) consumes its context even if
finalisation fails. The [file inventory](FILE_INVENTORY.md) applies that contract
to bounded file chunks and closes the context on an earlier read/update failure.
These lessons use hashing only for ordinary change detection.

Copying a handle does not create another resource. Closing one alias invalidates
the others. Don't treat an invalid-handle error as permission to repeat the work
with that handle; start a fresh operation when recovery is appropriate.

## Reuse the concurrent applications

The [catalogue collector](CATALOGUE_COLLECTION.md) already owns the lessons for
typed extraction contexts, processing identity and deterministic export. Follow
`collect.panack` from listing discovery through product messages to the serial
collector. Then follow `report.panack`, which sorts the collected records. A
stable report does not imply that requests completed in input order.

Compare concurrency 1 and 4 against the same controlled site. The existing
acceptance checks compare records and findings and separately prove that requests
overlap. They also exercise a request-capacity refusal. A report with some useful
records is still incomplete when a fetch, deadline or capacity limit prevented
work. The [site audit](../../examples/html/site_audit/README.md) makes the same
finding-versus-incomplete distinction for a different domain.

Rolling scheduling fills a vacated worker slot; per-origin pacing controls when
a request may start. They solve different problems. Cancelling a waiting worker
must remove its pacing position, and cancellation must not be presented as a
successful fetch. The existing crawler checks and GAP-009 acceptance establish
those behaviours without another implementation in this guide.

For shared mutable state, use the [work queue](WORK_QUEUE.md) lessons on atomic
mutation/results and immutable snapshots. An ordinary captured value isn't shared
mutable storage. These examples use native-owned concurrency. General source
worker creation remains the separately tracked public-worker design.

## Test the boundary, then practise a repair

[Booking limits](../../examples/test_booking_limits.panack) tests one seat below
the boundary, exactly enough seats, and one spare. Copy the file and change
`seats >= 2` to `seats > 2`. The `exactly enough` test must fail and the process
must exit nonzero. The focused check performs this adaptation from source and
saved bytecode; it does not replace the expected result to accommodate the bug.

[Checked reporting](../../examples/testing_report.panack) deliberately contains
one failed assertion. Its demonstration exits successfully only when that expected
failure is present. A real test suite instead exits nonzero whenever the returned
failure count is positive. Reporting failure itself also needs an error path.

Now run the deliberately unsafe diagnostic exercise:

```sh
./bin/panack run --source-errors examples/io/composition/diagnostic_failure.panack
```

Find `items[index]` in the `pick` frame. The function receives an index outside
the array. This is a runtime trap, not a returned `Error` that a caller can recover
from. [The repaired version](../../examples/io/composition/diagnostic_repaired.panack)
checks the boundary before indexing and returns `Result[Nat,Str]`. Run it to see
both `Ok(7)` and the explicit missing-item result.

For a saved artifact:

```sh
./bin/panack compile examples/io/composition/diagnostic_failure.panack -o /tmp/failure.bc --source-map /tmp/failure.pmap
./bin/panack run --source-errors /tmp/failure.bc --source examples/io/composition/diagnostic_failure.panack --source-map /tmp/failure.pmap
```

Use the matching source and map. The [runtime diagnostics guide](RUNTIME_ERRORS.md)
explains identity checks and fallback when context cannot be established. Fixing
the source requires recompilation; a different map does not repair old bytecode.

## Learning units and evidence

| Unit | Task and canonical source | Boundary or adaptation |
| --- | --- | --- |
| B3-30 | [Monotonic measurement](../../examples/async_timing.panack) | A sleep need not last exactly its requested duration |
| B3-31 | [Exact duration and deadline decisions](../../examples/io/composition/deadlines.panack) | Fractional nanosecond, equal deadline and expired deadline |
| B3-32 | [Raw async stream ownership](../../examples/io/composition/http_stream_bytes.panack) | Whole-wire limit, EOF and cleanup after a failed read |
| B3-33 | [HTTP body folding](../../examples/network/http_body_fold/src/main.panack) | Chunked/close framing, truncation, bounded body and HTTP status |
| B3-34 | [HTTP failure diagnosis](../../examples/network/http_diagnostic_client/src/main.panack) | Status versus transport; preserve TLS detail rather than guessing |
| B3-35 | [Incremental gzip input](../../examples/io/composition/gzip_boundaries.panack) | Three-byte slices and consumed-prefix accounting |
| B3-36 | [Gzip failures and handle aliases](../../examples/io/composition/gzip_boundaries.panack) | Output budget, invalid/truncated input, closed alias |
| B3-37 | [Boundary-test design](../../examples/test_booking_limits.panack) | One-character regression must fail the exact-boundary case |
| B3-38 | [Test-report exit policy](../../examples/testing_report.panack) | Deliberate demonstration failure versus a real suite's exit policy |
| B3-39 | [Locate and repair a trap](../../examples/io/composition/diagnostic_failure.panack) | Source/saved locations; checked Result repair |

Digest ownership, shared State and concurrent report ordering retain their
existing application-unit identities. They are connected here, not counted again.
`tests/composition_examples.sh` checks the new transcripts, local stream/body
fixtures, retained examples and repair exercises. The
[current coverage ledger](../roadmap/records/idiomatic-coverage-current.md) separates
this teaching evidence from deferred API work and independent B5 usability replay.
