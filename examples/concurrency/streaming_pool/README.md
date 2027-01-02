# A bounded streaming worker pool

This development example uses the public `stdlib/workers` API. It needs the
matching development toolchain on `next`; alpha.20 does not provide these operations.
From the repository root, run:

```sh
./panack-vm run bootstrap/compiler-v10.bc run examples/concurrency/streaming_pool/main.panack
```

The output is `6 results; total 91`. The producer sends six integers, two workers
square them, and a collector checks and totals their results while they run.
`pool.panack` contains the reusable pipeline; `main.panack` owns the scope and
prints its summary after the scope finishes. For supported worker-side host I/O,
see the [worker guide](../../../docs/guides/WORKERS.md).

## Why the collector runs concurrently

Both channels have bounded capacity. A send waits when its channel is full, so
joining all transforms before starting the collector could leave every transform
waiting for space. Here the collector starts first and consumes results throughout.

The coordinator joins the producer, closes the input sender, then joins the
transforms. Receivers drain buffered messages before returning `None()`. Once all
transforms finish, the coordinator closes the result sender, joins the collector
and releases both channel records. Closure is explicit; dropping a local variable
does not close a channel.

`Config` accepts 0–1024 inputs, 1–16 workers and capacity 1–16 per channel. These
are example limits, not language limits. A custom scope needs at least `jobs + 3`
active/task slots (body, producer, collector and transforms), two channel records
and `2 * capacity` queued-message capacity, plus sufficient snapshot budgets.

Use the default `CancelOnError` scope policy: a failed task stops blocked peers.
The example propagates admission and operation errors to the scope body, whose
failure also tears down its children. Substituting `Isolate` requires an explicit
supervisor; otherwise an unexpected failed producer or consumer can leave peers
waiting. There is no implicit exception or finally mechanism here.

The collector deliberately keeps a set of received IDs to reject duplicate,
missing or corrupt results. That validation uses memory proportional to the input
count even though the queues stay bounded. A production consumer can instead
publish each result incrementally if it does not need this retained validation.

Workers execute cooperatively within one VM. This example demonstrates streaming
and backpressure, not multicore speedup for squaring integers. The
[acceptance record](../../../docs/roadmap/records/public-worker-pool-acceptance.md)
contains the source/saved checks and measured overhead.
