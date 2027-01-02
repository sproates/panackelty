# Exact ledger reconciler

Reconcile signed transactions against an expected closing balance, optionally
checking running balances along the way. Calculations and reports are exact.

For a complete repository project workflow, use [tasks.json](tasks.json) through
the [developer task guide](../../../docs/guides/DEVELOPER_TASKS.md). It checks,
compiles, runs the balanced sample and packs this application, with configurable
per-step deadlines. The runner needs the matching development toolchain; the
ledger itself retains its alpha.20 API baseline.

The [worker batch guide](../../../docs/guides/LEDGER_BATCH.md) processes the
repository's [account inputs](batch) concurrently through this same application.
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

The [complete guide](https://github.com/sproates/panackelty/blob/next/docs/guides/LEDGER_RECONCILIATION.md)
defines the schema, bounds, exact-value policy, report and exit statuses.
