# A long-lived request/reply worker

`main.panack` prints `40 replies; total 1560`. One server receives requests until
the request sender closes. For each request it dynamically spawns a child task,
joins it, sends the typed reply and closes that reply stream.

The client creates one reply channel at a time, checks temporary channel exhaustion,
receives the result and end-of-stream, then releases the drained channel. Forty
requests fit a budget of two channels and three active/task-record slots. There
is no deadline; termination is explicit closure followed by joins. Closed handles
are not reused: each request receives a new generation-checked channel.

See the [worker guide](../../../docs/guides/WORKERS.md) for execution commands,
capacity planning, failure policies and capability boundaries.
