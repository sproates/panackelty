# Typed producer and consumer

The producer sends four numbers through a channel with capacity one. The consumer
receives and totals them while the producer runs. Sending waits when the buffer is
full; receiving waits when it is empty. Neither wait blocks other scoped tasks.
The program prints `10`.

This example requires the development compiler seed; alpha.20 does not include
this API. From the repository root:

```sh
make native
./bin/panack run examples/concurrency/typed_channels/main.panack
./bin/panack compile examples/concurrency/typed_channels/main.panack -o build/typed-channels.bc
./panack-vm check build/typed-channels.bc
./panack-vm run build/typed-channels.bc
```

`channel[Nat](scope, capacity: 1)` creates a bounded typed channel. Its public
`sender` and `receiver` projections grant different operations. `send` and
`receive` are async; creation, `close` and `release_channel` are ordinary
operations. The control representation and constructors remain private.

The producer closes its sender only after sending every value. Closing affects
the whole channel: committed messages drain, then receive returns `None`.
With multiple producers, the coordinator should close after joining them all.
The coordinator here joins both tasks and releases the drained channel record.
A busy channel cannot be released. Aliases of a retired channel return
`ChannelReleased`, even if its storage slot is subsequently reused.

Cancellation removes uncommitted sends and pending receives. Once a receive has
committed, cancellation discards that delivery; it does not put the value back.
A successful send means queue commitment, not that the consumer processed it.
Use explicit reply messages when the application needs acknowledgement. Typed
endpoints can themselves travel through same-scope messages for request/reply.

All work remains cooperatively scheduled within one VM. Nested scopes and worker
host I/O are later programme batches. `sh tests/worker_foundation.sh` checks this
example from source and saved bytecode alongside limits, cancellation, retirement,
endpoint delegation, capability refusals and allocation failures.
