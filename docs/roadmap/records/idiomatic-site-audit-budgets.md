# Site-audit response and timeout budgets

GI#310 human-review follow-up, 2 January 2027. The owner agreed the application's
scope but requested practical configurable limits before accepting this journey.

The [application guide](../../../examples/html/site_audit/README.md) is the command
contract. Bodies default to 1 MiB and headers to 64 KiB, matching current HTTP API
ceilings. Fetches default to 30 seconds, page invocations to 60 seconds and the
scheduler to 300 seconds. All five budgets are configurable; fetch/page maxima
are 60 seconds and scheduler maximum is one hour. Options reject invalid values
before network work. Robots preparation uses its own fetch-timeout allowance,
while retaining the crawler's fixed control-response size limits.

The scheduler deadline starts after robots preparation. Fetch failures remain
page findings; page/scheduler deadlines retain completed results and report an
incomplete audit. Parser and frontier limits remain unchanged. No library,
compiler, runtime, report-schema or retry-policy changes are included.

## Evidence

`tests/site_audit.sh` extends the existing local fixture acceptance with response
boundaries, larger HTML/headers, slow requests, robots preparation and partial
results under both page and scheduler deadlines. It also checks invalid options
before any network request and relocated installed dispatch. Existing serial and
concurrent report comparisons, source/saved execution and failure cases remain.
Focused local and Linux/macOS hosted results are recorded in the delivery PR.
Documentation uses `make docs`; full verification is not run.

## Remaining acceptance and website impact

The owner subsequently accepted the revised site auditor after its assisted walkthrough on 2 January 2027. See the [review record](../../guides/EXAMPLES_REVIEW.md#site-auditor-acceptance-2-january-2027); this reuses the existing execution evidence.
The exact-ledger journey was subsequently accepted too; release-specific handover remains. There is no
live website change: the development application is not yet published. Its eventual
release documentation should use the updated command guide and defaults.
