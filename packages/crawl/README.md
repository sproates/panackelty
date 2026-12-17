# Crawl development package

`crawl/run` runs one typed asynchronous handler with an acknowledged item sink
and explicit sink finalisation. `crawl/report` exposes its opaque report. This
local path dependency is available in the checkout; it is not published or bundled
in native distributions. Multi-page crawling, URL policy and retries remain ahead.

```text
import crawl/run as crawl
import crawl/report as reports
import stdlib/console/async as console

record Context { label: Str }
record Item { text: Str }

async extract(context: Context, output: WorkerEndpoint[Item]): Result[Unit,Str] {
  await crawl.emit(output, Item(context.label))
}
async write(item: Item): Result[Unit,Str] {
  await console.write_line(item.text) or problem { return Error(problem.render()) }
  Ok(())
}
async finish(): Result[Unit,Str] { Ok(()) }

async main(): Unit {
  report <- await crawl.run(@extract, Context("hello"), @write, @finish,
    crawl.Limits(65536, 65536, 128, 4096, 2000)) or problem {
      await console.write_error_line(problem) or failure { return () }
      return ()
    }
  if !reports.complete(report) {
    await console.write_error_line("The invocation did not complete successfully") or failure { return () }
  }
  ()
}
```

The handler currently must be a named, non-generic async function. Context is
explicit and snapshotted before execution. Sinks and finalisation callbacks can
capture values. Their retained state and external buffering remain the sink's
responsibility; the item budget does not bound arbitrary callback allocations.
A sink must bound any retained items independently.

`Limits` contains context bytes, in-flight item bytes, snapshot nodes, snapshot
work and timeout milliseconds, in that order. Values must be positive; maximums
are 16 MiB for each byte budget, 65,536 nodes, 1,048,576 work units and 60,000 ms.
The invocation deadline includes handler execution and item delivery. Finalisation
gets a separate interval of the same timeout, allowing cleanup after a deadline.
These limits do not impose a total VM heap limit.

Items reach the sink sequentially. `Ok(())` acknowledges an item under that
sink's stated contract, which need not mean durable storage. `Error`, trap, exit
or cancellation after submission is conservatively counted as an uncertain write.
The framework does not replay it. A sink callback that cannot be started has not
written its item. `finish` runs after the handler and all submitted items settle.
Its failure does not erase prior acknowledgements or the first stop reason.

Finalisation errors retain at most 1,024 UTF-8 bytes. An empty, oversized or
NUL-containing diagnostic is replaced by an explicit diagnostic-limit message.
The caller's terminal cancellation cancels the active sink before releasing its
borrowed item; it cannot promise a returned report or roll back external effects.

Ordinary CLI execution grants the bridge network, filesystem and console access.
An embedded execution needs an explicit crawl grant; its existing service grants
are passed to the sink. The extraction worker receives only the network grant.
Crawl grants are not inherited by callbacks, so nested crawls are unavailable.

`Report` is opaque. Access `handler`, `stop_reason`, `delivery` and `sink`
through `crawl/report`. `HandlerOutcome.Completed` means the handler returned
success; `Failed` retains its returned error. Traps/exits and cancellation are
separate from ordinary returned errors. `complete` requires a successful handler,
no stop reason, successful finalisation and no adverse item outcomes. It concerns
this invocation, not coverage of a whole website or storage durability. An empty
successful invocation can be complete.

`terminal(handler, stop, delivery, sink)` validates that every accepted item has
one terminal disposition. It rejects missing or excess accounting without
inventing an outcome. This pure helper validates arithmetic supplied by its
caller; `run` supplies observations from the native owner. Admission refusals are
not counted as accepted items.
