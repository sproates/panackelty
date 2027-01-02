# Review the practical examples

This pack supports the human acceptance of the examples programme, GI#310. The
question is whether a reader can find a useful pattern, understand its contract
and adapt it without relying on knowledge outside the public documentation.
Passing implementation checks is necessary, but does not answer that question.\nThe owner accepted all three selected journeys through assisted walkthroughs on\n2 January 2027; the records below distinguish that from unaided discovery or execution.

Start with [examples by task](EXAMPLES.md). Review the three journeys below, then
record what was clear and where you had to guess. Reading the guides and source
is enough to begin. A later hands-on replay should record the actual toolchain,
inputs and result; none is claimed by this preparation pack.

## Version and evidence

Initially prepared against `next` at `91f55490`, after public-worker acceptance on
2 January 2027. The developer journey below now incorporates the owner's first
review feedback: a real project workflow and configurable timeouts, requiring
the matching post-alpha.20 development toolchain. Alpha.20 supports
the original configured tasks, ledger and site-audit APIs, but does not contain
every current example or the public worker API. Use a matching development
compiler, VM and standard library for current worker examples and concurrent
developer builds. An alpha.20 installation alone cannot run that mode.

The original pack reused retained contracts and evidence. The developer workflow
follow-up adds focused execution evidence in its linked record; the site and
ledger journeys still reuse their earlier acceptance. No human execution is
claimed. Review does not require installing a development toolchain as stable
or running a test suite.

## Run a repeatable developer task

Find “Run configured task sequences” in the catalogue, then read
[the task guide](DEVELOPER_TASKS.md) and its linked configuration and source.
From the repository root, run the real ledger project workflow with the matching
development toolchain:

```sh
./bin/panack run --project examples/tools/developer_tools/panack.json task examples/tools/ledger/tasks.json package
```

It prepares an output directory, checks the project, compiles saved bytecode,
runs the balanced sample (89.95 EUR) and packs an application archive. The guide
explains the repository-relative launcher, explicit environment, generated files
and refusal to overwrite an existing archive. For an adaptation, add your own
project check before packing. If that check exits 7, the runner exits 1, packaging
never starts and effects of completed steps remain.

Steps default to 60 seconds. A task-level `timeout_seconds` supplies a different
per-step default, and a step can override it; whole values 1–3600 are accepted.
The ledger allows 600 seconds for compiler/package work and 60 for the sample.
This is not a deadline for the entire sequence.

The initial message-task review exposed the need for a substantial workflow and
configurable timeouts. The follow-up is recorded in the
[project-workflow acceptance record](../roadmap/records/idiomatic-developer-workflow.md).
The owner accepted this revised journey on 2 January 2027, as recorded below. The preparation-only
statement above describes the original pack; this implementation follow-up has
its own focused execution evidence.

The [independent replay](../roadmap/records/idiomatic-b5-replay.md) exercised that
failure and its repair in source and saved bytecode. The
[installed-user replay](../roadmap/records/idiomatic-b5-installed.md) also exercised
named dispatch from another directory, updating and rollback. These are agent
results, not a human usability result.

Now follow [concurrent builds](DEVELOPER_TOOLS.md#concurrent-builds-in-the-development-version).
The [worker batch guide](LEDGER_BATCH.md) uses `build --jobs 4` to reconcile
independent account files through the compiled ledger application, producing exact
JSON reports. It sets a configurable 60-second per-child timeout. A discrepant
account counts as a failed file and preserves its old report; rerun the ledger
directly to inspect the discrepancy, and do not mistake old output for current
success. This follows the owner's second review request for a real worker workload
and configurable build deadlines. The owner's acceptance includes this worker workload.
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

The owner agreed the audit scope and requested configurable response and timeout
budgets. Defaults are now 1 MiB bodies, 64 KiB headers, 30-second fetches,
60-second page invocations and a five-minute scheduler budget. The application
guide explains the flags and supported maxima. See the
[budget follow-up](../roadmap/records/idiomatic-site-audit-budgets.md).
The owner accepted the revised site-audit example on 2 January 2027; see the acceptance record below.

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

## Developer-tool acceptance, 2 January 2027

The owner explicitly accepted the developer-tool example after the assisted
walkthrough of the real ledger packaging task and concurrent account-report
workload. This accepts the revised example, including configurable timeouts and
its explained failure/partial-publication behaviour. The reviewed integration
baseline is `5061f330`, containing #1059 and #1060.

This was a guided review in conversation, not an unaided catalogue-discovery
exercise, owner-run installation or new human execution trial. Retained execution
evidence comes from the [project workflow](../roadmap/records/idiomatic-developer-workflow.md)
and [worker workload](../roadmap/records/idiomatic-worker-workload.md), including
focused Linux/macOS runs [53310803848](https://github.com/sproates/panackelty/actions/runs/53310803848)
and [53316097450](https://github.com/sproates/panackelty/actions/runs/53316097450).
Recording acceptance uses documentation checks only; no application checks are
repeated. At that point the separate site-audit and exact-ledger review journeys remained pending. Site-audit acceptance is recorded below.
Using the ledger within the accepted developer example does not automatically
accept its separate domain/API walkthrough. Release handover remains separate.

## Site-auditor acceptance, 2 January 2027

The owner explicitly accepted the site-auditor example after an assisted
walkthrough of a representative report, partial results and adding a custom
heading check. The reviewed integration baseline is
`c0d9a74ca5b4c14a12b9e4cdfdc1daa586419a2c`, containing the configurable response
and timeout budgets in [PR #1062](https://github.com/sproates/panackelty/pull/1062).

The walkthrough explained findings versus incomplete coverage, robots exclusion,
fetch/page/scheduler deadlines, pending work and the page-inspection extension
point. The report and custom-check snippet were illustrative, checked against
the current source; no fresh crawl or execution of the adaptation was claimed.
This is guided acceptance, not unaided catalogue discovery or owner-run installation.

Execution evidence is reused from local application acceptance and the focused
Linux/macOS [run 53323590681](https://github.com/sproates/panackelty/actions/runs/53323590681)
at `35ef8906f2f72a071fad26f84adcd758877b30aa`. Recording this decision uses
documentation checks only. The subsequent exact-ledger acceptance is recorded below; release-specific handover remains.

## Exact-ledger acceptance, 2 January 2027

The owner explicitly accepted the ledger example after the assisted walkthrough
of its supplied balanced/discrepancy samples, exact arithmetic, checkpoint
semantics, command statuses and adaptation through the typed transaction model.
The reviewed integration baseline is `3d67ebe69b9ca8ed9a19027f34bc6ff3555573cf`.

The walkthrough showed why a matching close does not hide an earlier checkpoint
error and why expected values never replace the calculated running balance.
It covered omitted versus invalid checkpoints, strict input validation, exact
reporting, the input/transaction bounds and the distinction between checking a
supplied ledger and matching independent bank/accounting sources. The suggested
export importer was an adaptation explanation, not a newly implemented feature.

This is guided owner acceptance, not unaided discovery, owner execution or an
executed importer trial. Existing evidence comes from the
[A5 delivery](../roadmap/records/idiomatic-a5-ledger.md),
[installed-user replay](../roadmap/records/idiomatic-b5-installed.md) and the
checked-in `tests/ledger.sh` expected reports. No ledger or application tests
were rerun to record this decision; only documentation checks apply.

All three selected human review journeys are now accepted. Release-specific
installation/version guidance and website handover remain separate.

## Recorded decisions



Developer-tool, site-auditor and exact-ledger acceptance are complete:

| Journey | Found it through the catalogue? | Understood success and failure? | Adaptation attempted or reading only? | Friction and decision |
| --- | --- | --- | --- | --- |
| Developer tasks and concurrent build | Guided walkthrough; unaided discovery not claimed | Owner accepted the explained contract | Assisted review; no owner execution claimed | Accepted 2 January 2027 after real workflows and configurable timeouts |
| Site audit | Guided walkthrough; unaided discovery not claimed | Owner accepted findings and partial-result semantics | Assisted source review; no owner execution claimed | Accepted 2 January 2027 after configurable budgets and the report/adaptation walkthrough |
| Exact ledger | Guided walkthrough; unaided discovery not claimed | Owner accepted exact arithmetic, checkpoints and failure semantics | Assisted source/fixture review; no owner execution or importer trial claimed | Accepted 2 January 2027 with its stated scope and limits |

Include the reviewed revision, any toolchain actually used, the task attempted
and links to confusing passages or missing capabilities. A guided walkthrough
is useful evidence, but should be labelled assisted rather than unaided discovery.

Classify new gaps using the [programme rules](../roadmap/records/idiomatic-panackelty-programme.md#purpose-evidence-for-the-first-non-alpha-release):
required before first non-alpha, improvement after release, or intentional limitation.
Tie a proposed blocker to an agreed supported scenario and its evidence. Do not
turn every inconvenience into a language feature or silently accept a defect
by documenting it.

GI#310 remains open for release-specific handover. The selected human review journeys are accepted; this is not acceptance of the first non-alpha release. The
[coverage ledger](../roadmap/records/idiomatic-coverage-current.md) still counts
67 learning units and six applications; these review routes add no units.
Website changes, release allocation and publication need a separate decision.

The [release handover preparation](../roadmap/records/idiomatic-release-handover.md)
now links the unpublished website candidate and its version/installation guidance.
All three selected walkthroughs remain accepted. The owner also accepted website
preview #100 at `0a3ce83f` on 2 January 2027, without publication approval. The
[distribution checklist](../roadmap/records/idiomatic-distribution-readiness.md)
records the inspected app contents and remaining release-specific gates.
