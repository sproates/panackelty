# A nested processing stage

Run this development example with a toolchain containing public nested workers:

```sh
./panack-vm run bootstrap/compiler-v10.bc run examples/concurrency/nested_workers/main.panack
```

It prints `6 results; total 91`. The outer scope owns two capacity-one channels,
a producer and a collector. A child scope runs two transforms, borrowing the
outer channels' receiver and sender. Values flow while all three stages are
running. No stage builds an intermediate result array.

The producer closes its sender after the final input. Once the child scope has
joined its transforms, the outer body closes the output sender, joins the
collector and releases both drained channels. This makes protocol completion
explicit; a scope does not guess when a producer has finished sending.

Nested work shares the ancestor limits. The waiting outer body and the child
body both occupy task slots, so this pipeline needs six active slots in total.
Exhaustion returns `ScopeError.AtCapacity(limit)` promptly. Increasing nesting
does not create a fresh resource allowance.

Cancelling the task awaiting a child scope cancels that child's work and waits
for cleanup. It leaves unrelated outer tasks and queued outer messages intact.
Borrowing a sender also permits closing it, so application code must agree who
closes shared channels. Scope, Task and whole Channel control handles remain
local to their owner. A child-owned endpoint cannot be sent into an outer queue.

The named `stage` closure lets the compiler infer its result types. For an inline
async callback, use explicit type arguments, for example
`workers.scope[Unit,Str](async (child: workers.Scope): Result[Unit,Str] => { ... })`.
Workers are cooperative. Native process/timer integration is illustrated by the
[process workers example](../process_workers/README.md). Native filesystem and
console operations now have task-owned cleanup too. Browser and broader performance acceptance are separate gates.
