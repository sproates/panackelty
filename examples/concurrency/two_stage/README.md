# A pipeline with two transformations

`main.panack` streams 64 numbers through a squaring stage and then an incrementing
stage. An incremental collector prints `64 results; total 89504`. Three
capacity-one channels bound queued values; no intermediate results array is built.

Each stage closes its output after draining its input. All four tasks are spawned
before joins. The default fail-fast scope cancels and joins the remaining stages
if any one fails; the acceptance fixture injects a failure while the pipeline is
active. The success path releases all three drained channels.

See the [worker guide](../../../docs/guides/WORKERS.md) for execution commands and
how this differs from a finite array map or a nested cancellation boundary.
