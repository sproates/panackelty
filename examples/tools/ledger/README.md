# Exact ledger reconciler

Reconcile signed transactions against an expected closing balance, optionally
checking running balances along the way. Calculations and reports are exact.

For a complete repository project workflow, use [tasks.json](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/examples/tools/ledger/tasks.json) through
the [developer task guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/DEVELOPER_TASKS.md). It checks,
compiles, runs the balanced sample and packs this application, with configurable
per-step deadlines. The runner needs the matching development toolchain; the
ledger itself retains its alpha.20 API baseline.

The [worker batch guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/LEDGER_BATCH.md) processes the
repository's [account inputs](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/examples/tools/ledger/batch) concurrently through this same application.
It compiles once and publishes a JSON report for each reconciled account.

From this directory with native alpha.20 or a matching development toolchain:

```sh
panack run reconcile balanced.json
panack run reconcile discrepancy.json --json
```

The second example deliberately exits 1: its closing balance matches, but an
earlier checkpoint does not. Exit 1 is a discrepancy report, not a failed parse.

Install the project with `panack install --path . --offline`, then use
`panack ledger reconcile FILE [--json]` from any directory. `FILE` may be `-` for
stdin. The packed project includes both sample inputs and has no package dependencies.

The [complete guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/LEDGER_RECONCILIATION.md)
defines the schema, bounds, exact-value policy, report and exit statuses.

## Get the complete source workspace

The [source workspace ZIP](https://github.com/sproates/panackelty/archive/d2c2eb809434371eb8d28162c98902c92806191b.zip)
contains the examples, task files, sample data, public packages and full guides
used by these links. Extract it into a directory you own and work from its root.
Installing this application only installs its named command and selected files;
it does not create that authoring workspace. In particular, the ledger task
workflow and worker-batch inputs belong to the full workspace.

This snapshot is development source, not a native toolchain download. For the
post-alpha.20 examples, follow its [contributor setup](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/CONTRIBUTING.md)
and use the compiler, VM and library from that same snapshot. The current
manifest spelling of alpha.20 does not establish compatibility with the published
alpha.20 toolchain. Release-specific downloads and pins will be selected separately.
