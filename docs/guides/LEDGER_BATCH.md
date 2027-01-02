# Reconcile account files with workers

A month-end reporting job may need to reconcile many independent accounts.
This workflow runs the real [ledger application](LEDGER_RECONCILIATION.md) for
each input file and publishes a JSON report for each successful reconciliation.
The [developer tool](DEVELOPER_TOOLS.md) discovers the files, limits concurrency
and manages process failures. Neither application knows the other's internals.

Use the current checkout with its matching development compiler, VM and library.
Public workers and the build timeout option are not available in alpha.20.

## Build the application once, then process the accounts

From the repository root:

```sh
mkdir -p build/ledger-batch/reports
./bin/panack compile --project examples/tools/ledger/panack.json -o build/ledger-batch/ledger.bc
./bin/panack run --project examples/tools/developer_tools/panack.json build \
  --jobs 4 --timeout-seconds 60 \
  examples/tools/ledger/batch build/ledger-batch/reports \
  '**/*.json' none \
  ./bin/panack run build/ledger-batch/ledger.bc reconcile - --json
```

The last part is the child command. Each worker sends one file's bytes to its
stdin, so the ledger's `-` input reads that account. The ledger runs from already
compiled bytecode; it is not recompiled for every file. Each child receives the
same literal argument list and the caller's working directory.

The [supplied accounts](../../examples/tools/ledger/batch) exercise sales/refunds,
subscription fees and an account with no movements:

| Account | Reconciled balance | Report under `build/ledger-batch/reports` |
| --- | --- | --- |
| Retail | 1105.25 EUR | `retail/eur.json.out` |
| Subscriptions | 269.4 GBP | `subscriptions/gbp.json.out` |
| Reserve | 200 EUR | `reserve/eur.json.out` |

Reports are JSON despite the `.out` suffix. The build tool preserves each
relative input path and appends that suffix. It does not combine currencies,
aggregate accounts or apply rounding. Each ledger independently checks its
closing balance and any running checkpoints using exact arithmetic.

Progress order can vary. The final summary is:

```text
built 3 file(s); failed 0 file(s)
```

Once the development tool is installed, `panack dev-tools build ...` replaces
the long project-run prefix. The input files and compiled ledger still belong
to your project; installation does not make those paths globally available.

## Follow one file through the pipeline

The producer discovers a matching file and puts its source and destination paths
into a typed channel. One of the workers reads it and launches the ledger. On
exit zero, that worker atomically replaces the file's report with the child's
stdout. The collector receives a typed success/failure result and updates the
summary. Both queues are bounded by the requested worker count.

Discovery, execution and collection overlap. A full queue suspends its sender,
so the producer cannot queue the entire directory without a bound. Scope exit
waits for owned work and cleanup. The Panackelty coordinator is cooperative;
the separate ledger processes can run on different CPU cores. This example
establishes useful composition, not a performance or speedup claim.

The source is [pool.panack](../../examples/tools/developer_tools/src/pool.panack).
For the public API and smaller patterns, see [scoped workers](WORKERS.md).

## Choose a deadline for each child

`--timeout-seconds N` sets a **per-file child-process deadline**, with a default
of 60 seconds and a range of 1–3600. Use one to four decimal digits; fractions,
signs, exponent notation and zero are rejected. `--jobs` and this option may
appear in either order before the input directory, once each. Use `--` before
a directory name that starts with `--`. Arguments after the executable belong
to the child, even if they look like developer-tool options.

The option also works on serial builds without `--jobs`. It does not bound the
entire batch, discovery or report publication. The developer tool's separate
`run` command retains its five-second limit; configured task steps have their
own `timeout_seconds` settings.

The existing bounds still apply: 256 matching files, 64 KiB input per file and
64 KiB combined child stdout/stderr. A larger timeout does not remove them.
Split larger workloads or choose a different application policy deliberately.

## Treat a failed account as a failed report

A discrepancy makes the ledger exit 1. The worker records that file as failed,
publishes none of that child's stdout and leaves any previous report untouched.
Other accounts continue. A timeout likewise stops and reaps the child process
group before reporting failure. Any failed file makes the build exit 1.

For example, replacing the retail input with the existing discrepancy fixture
produces `built 2 file(s); failed 1 file(s)`. Its previous reconciled report
remains. That report is **not evidence about the newly failed input**. Check the
exit status and per-file diagnostics; do not infer current success merely from
files being present. Use a new output directory for each reporting period when
you want to keep periods separate.

To inspect a discrepancy, run the ledger directly on that account with `--json`.
It emits its detailed discrepancy report even though its exit status is nonzero.
The batch tool intentionally publishes only successful transformations. Invalid
input, launch failure and output exhaustion also count as failed files.

A discovery or pipeline failure cancels outstanding work and omits the normal
final summary. Already published reports remain. Publication is atomic per file,
not a transaction across the whole batch; there is no global rollback or removal
of reports whose input files disappeared.
