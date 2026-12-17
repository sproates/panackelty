# Crawl development package

This package currently provides the source-facing single-page report contract
through `crawl/report`. It is available through a local path dependency in this
checkout. It is not published, bundled in native distributions, or a runnable
crawler yet. The typed async execution bridge and `crawl.run` entry point remain
implementation work; the native invocation owner already exercises actual HTTP
handlers and acknowledged output.

```text
import crawl/report as reports

pure inspect(report: reports.Report): Str {
  items = reports.delivery(report)
  if reports.complete(report) {
    return "Completed with ${items.acknowledged} acknowledged items"
  }
  "Incomplete: ${items.failed} failed writes, ${items.unknown} uncertain writes"
}
```

`Report` is opaque. Access `handler`, `stop_reason`, `delivery` and `sink`
explicitly. Handler completion, item acknowledgement and sink finalisation are
independent facts. `HandlerOutcome.Completed` means the handler returned success, while `Failed`
retains its returned error. A VM task can terminate normally in either case; acknowledgements
can survive a later failure; finalisation does not establish storage durability.
`complete` concerns this single-page invocation, not coverage of a whole website.
A successful handler which emits no items can still complete its invocation.

`terminal(handler, stop, delivery, sink)` constructs a report only when every
accepted item has exactly one terminal disposition. It rejects both missing and
excess accounting; it does not infer that an uncertain write failed. This helper
validates supplied arithmetic, not the authenticity of observations. The runtime
bridge must supply those observations from the owned invocation and sink.

`Delivery` counts accepted items as acknowledged, rejected before submission,
definitely failed without a write, or externally uncertain. An admission refusal
is not an accepted item. Acknowledgement means acceptance under the sink's stated
contract. It need not mean durable storage.

The initial stop reason is preserved separately from subsequent handler and sink
outcomes. Requested stopping, deadlines or limits prevent a complete report even
when all accepted items were acknowledged. `FinalisationFailed` and `Unfinished`
remain visible and prevent completion too. Terminal cancellation of the caller
cannot promise a returned report.
