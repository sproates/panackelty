# Real worker workload and build deadlines

GI#310 human review follow-up, 2 January 2027. The owner requested a real project
workload for the worker build and configurable timeouts. This extends the
[configured project workflow](idiomatic-developer-workflow.md). The owner accepted
the developer example, including this worker workload, on 2 January 2027; see the
[assisted-review record](../../guides/EXAMPLES_REVIEW.md#developer-tool-acceptance-2-january-2027).
Curriculum counts do not change.

## Delivered behaviour

The [batch ledger guide](../../guides/LEDGER_BATCH.md) compiles the existing
ledger application once, then uses the developer tool's worker build to send
independent account files to its stdin and publish successful JSON reports.
Repository data covers retail sales/refunds, subscription fees and an account
with no movements. Expected balances are independently recorded as 1105.25 EUR,
269.4 GBP and 200 EUR. There is no aggregation across currencies.

`build --timeout-seconds N` accepts one to four decimal digits representing
1–3600 seconds. Builds now default to 60 seconds per child, both serial and
concurrent, replacing the previous five-second build default. `--jobs` and timeout
options may appear in either order before operands, once each. `--` ends options;
arguments after the executable remain literal child arguments. Invalid options
return usage status 2 before discovery. The separate `run` command retains its
five-second default, and configured task settings are unchanged.

The selected timeout travels in the immutable worker context and reaches the
existing process Command. A timeout is a per-file failure: it stops/reaps the
child group, retains previous output and allows other files to finish. Discovery
or pipeline failure still cancels the scope. There is no batch-wide deadline or
rollback. The native scheduler and process implementation are unchanged.

For the ledger workload, nonzero reconciliation status does not publish the
child's stdout. The guide explains how to obtain the detailed discrepancy report
by running the ledger directly, and why retained old output must not be treated
as evidence of current reconciliation. Reports publish atomically per file;
there is no transaction across all accounts or deletion of obsolete reports.

## Focused acceptance

`tests/developer_workers.sh` retains source/saved overlap at one, two and four
workers, streaming discovery, admission bounds, partial failures and producer
cancellation. The added cases cover:

- Real ledger accounts producing the full independently expected JSON reports
  through source and saved developer-tool execution.
- A discrepant account preserving its old report while two others succeed.
- A one-second timeout preserving old output, completing an unaffected file and
  leaving no child process alive, in source and saved execution.
- Default and explicit longer budgets permitting a six-second child beyond the
  former five-second ceiling, plus serial timeout cleanup.
- Invalid/missing/duplicate option values, the upper bound, option order,
  `--` and literal option-looking child arguments.

`tests/developer_worker_lifecycle.cjs` retains cancellation, ancestor deadlines,
collector failure, payload limits and child reaping. Its deliberate timeout case
now supplies one second explicitly. `tests/developer_tools.sh` retains serial
discovery, publication and process boundaries. The documented launcher-based
ledger recipe also succeeds locally with all three account reports.

The focused profile `application=worker-build` runs worker build/lifecycle,
retained serial and documentation/workflow checks on Linux/macOS. It reuses the
accepted configured-task and worker performance evidence. The original broader
developer profile remains available; its benchmarks are not part of this slice.
Routing checks verify that both focused selections remain exclusive.

No full verification, new performance claim, compiler/runtime changes, stable
installation change or publication. The future release-specific examples website
handover should use the real worker workload and new build timeout contract;
the live site and published toolchain remain unchanged.
