# Review the practical examples

This pack supports the human acceptance of the examples programme, GI#310. The
question is whether a reader can find a useful pattern, understand its contract
and adapt it without relying on knowledge outside the public documentation.
Passing implementation checks is necessary, but does not answer that question.

Start with [examples by task](EXAMPLES.md). Review the three journeys below, then
record what was clear and where you had to guess. Reading the guides and source
is enough to begin. A later hands-on replay should record the actual toolchain,
inputs and result; none is claimed by this preparation pack.

## Version and evidence

Prepared against `next` at `91f55490`, after public-worker acceptance on 2 January
2027. The current application sources are in the repository. Alpha.20 supports
the original configured tasks, ledger and site-audit APIs, but does not contain
every current example or the public worker API. Use a matching development
compiler, VM and standard library for current worker examples and concurrent
developer builds. An alpha.20 installation alone cannot run that mode.

The commands and outcomes below are retained contracts and evidence, not results
of a new execution. This batch changes documentation only. It neither installs
a development toolchain as stable nor asks the reviewer to run a test suite.

## Run a repeatable developer task

Find “Run configured task sequences” in the catalogue, then read
[the task guide](DEVELOPER_TASKS.md) and its linked configuration and source.
From the repository root, the supplied message task is:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json task examples/tools/developer_tools/tasks.example.json message
```

It prints `HELLO FROM A CONFIGURED TASK` on stdout, with progress on stderr.
The guide explains literal arguments, explicit environment and directories
relative to the configuration file. For an adaptation, describe a three-step
prepare/check/package sequence. What happens if check exits 7? The runner exits
1, package never starts, and effects of completed steps remain.

The [independent replay](../roadmap/records/idiomatic-b5-replay.md) exercised that
failure and its repair in source and saved bytecode. The
[installed-user replay](../roadmap/records/idiomatic-b5-installed.md) also exercised
named dispatch from another directory, updating and rollback. These are agent
results, not a human usability result.

Now follow [concurrent builds](DEVELOPER_TOOLS.md#concurrent-builds-in-the-development-version).
The guide uses `build --jobs 4` to transform discovered files through subprocesses.
This is a separate operation from ordered configured tasks. Its producer,
workers and collector use the ordinary public API. File failures are collected
while other files continue; a pipeline failure cancels outstanding work.
Already published output remains. Omitting `--jobs` selects the serial contract.

Review question: can you choose between a sequential task file, a worker map
and a streaming build, and explain the different failure policies?

## Audit a bounded website

Find “Audit a website” and read the
[application guide](../../examples/html/site_audit/README.md). It gives the command,
report schema, distribution recipe and source modules. For a site you control,
the invocation has this shape:

```text
panack run --project examples/html/site_audit/panack.json URL --max-pages 64 --concurrency 4 --json
```

Replace `URL` with that site's address; this is a template, not a request to crawl
a public site during review. Reports sort pages by URL. A completed audit with
findings exits 1; an incomplete audit exits 3 and retains available results.
`complete=true` describes the observed permitted frontier, not every page that
might exist on the website. The page limit is not a transport-request limit.

For an adaptation, locate where you would add a metadata check and its report
field. Explain how a missing description differs from robots denial or failure
to prepare the audit. The source separates command validation, page work and
report policy. The crawler manages concurrent page invocations; an application
author need not recreate that scheduler with raw workers.

The [A1 evidence](../roadmap/records/idiomatic-a1-site-audit.md) covers a controlled
twelve-address fixture, serial/concurrent report agreement, source/saved execution,
limits and relocated installed dispatch. This is application acceptance, not an
independent human installation trial or an audit of real internet content.

Review question: does the guide let you interpret partial results honestly and
find the right place to extend the application?

## Reconcile exact balances

Find “Reconcile exact transaction balances”, then read the
[ledger guide](LEDGER_RECONCILIATION.md). From `examples/tools/ledger`:

```sh
panack run reconcile balanced.json
panack run reconcile discrepancy.json --json
```

The balanced fixture calculates **89.95 EUR** and exits 0. The discrepancy
fixture ends at the correct closing balance but has an earlier checkpoint of
8 where the calculated value is 10. It reports the difference and exits 1.
For an adaptation, correct only that checkpoint to 10 and explain why the
transactions themselves must stay unchanged.

The guide separates exact calculation from display formatting and specifies
strict JSON inputs. Review what happens with a string where an amount is needed,
or an omitted checkpoint versus explicit null. An invalid ledger is different
from a valid ledger that does not reconcile.

The [installed-user replay](../roadmap/records/idiomatic-b5-installed.md) retained
these balanced/discrepancy/repair outcomes and named use after moving author
sources. It also exercised update and rollback. This replay used alpha.20 on a
configured Mac; it was not clean-machine onboarding.

Review question: could you adapt this to your own transaction format while
preserving exact values and distinguishing input errors from discrepancies?

## Follow the worker patterns

The [concurrent-task catalogue](EXAMPLES.md#run-concurrent-tasks) connects the
small scoped worker, file map, streaming pool, staged pipeline, request/reply
service and nested lifetime examples to their guides. Start with the simple
worker, then choose the shape that fits the application. These are cooperative
tasks in one VM, with supported I/O and process waits; they are not multicore
Panackelty computation.

[PW6 acceptance](../roadmap/records/public-worker-pw6-acceptance.md) retains
source/saved, backend and relocated candidate-installation evidence. Its
[owner acceptance](../roadmap/records/public-worker-pw6-acceptance.md#owner-acceptance-2-january-2027)
also records the accepted performance scope. That acceptance closes GI#1013;
it does not stand in for this human review or a published installer test.

## Record the decision

Human acceptance is **pending**. Record each journey separately:

| Journey | Found it through the catalogue? | Understood success and failure? | Adaptation attempted or reading only? | Friction and decision |
| --- | --- | --- | --- | --- |
| Developer tasks and concurrent build | Pending | Pending | Pending | Pending |
| Site audit | Pending | Pending | Pending | Pending |
| Exact ledger | Pending | Pending | Pending | Pending |

Include the reviewed revision, any toolchain actually used, the task attempted
and links to confusing passages or missing capabilities. A guided walkthrough
is useful evidence, but should be labelled assisted rather than unaided discovery.

Classify new gaps using the [programme rules](../roadmap/records/idiomatic-panackelty-programme.md#purpose-evidence-for-the-first-non-alpha-release):
required before first non-alpha, improvement after release, or intentional limitation.
Tie a proposed blocker to an agreed supported scenario and its evidence. Do not
turn every inconvenience into a language feature or silently accept a defect
by documenting it.

GI#310 remains open for human acceptance and release-specific handover. The
[coverage ledger](../roadmap/records/idiomatic-coverage-current.md) still counts
67 learning units and six applications; these review routes add no units.
Website changes, release allocation and publication need a separate decision.
