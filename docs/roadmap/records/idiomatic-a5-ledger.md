# A5: exact ledger reconciliation

GI#310 A5 delivery. The transaction and command contract was recorded before
implementation.

## Input and reconciliation rules

Schema 1 is one JSON object with exactly `version`, `unit`, `opening`,
`expected_closing` and `transactions`. The version is numeric 1. The unit is a
1–16 byte ASCII label using letters, digits, underscore or hyphen; it describes
one common unit, not an exchange-rate or currency-precision rule.

Each transaction has `id` and `amount`, and may have `expected_balance`. IDs use
1–64 ASCII letters, digits, period, underscore, colon or hyphen and are unique,
case-sensitively. Numeric fields are JSON numbers, decoded as exact Rat values;
strings, null and booleans are invalid. Each supplied amount or balance must lie
between -1,000,000,000,000 and +1,000,000,000,000 inclusive. Fractional values and
exponent notation are supported. Unknown fields and duplicate JSON keys fail.

Start at opening, then add each signed amount in input order. Positive amounts
increase the balance; negative amounts decrease it. Zero entries and an empty
transaction list are valid. Record each calculated running balance. An optional
checkpoint is compared with that balance, never substituted for it. Compare the
final calculated balance with expected_closing. Every difference is calculated
minus expected. Reconciliation succeeds only when the final difference and every
supplied checkpoint difference are exactly zero. Equal closing balances do not
hide earlier checkpoint discrepancies. The tool does not pair separate sources,
sort by dates, infer missing entries or certify that a transaction is genuine.

No rounding, tolerance, floating point or fixed currency precision is applied.
Reports use exact finite decimal JSON encoding for values; 0.10 may display as
0.1 without changing its value. All arithmetic is addition/subtraction of finite
decimals, so no non-terminating decimal is introduced.

## Commands, reports and bounds

```
ledger reconcile FILE [--json]
ledger reconcile - [--json]
ledger --help
```

Installed usage is `panack ledger ...`. `-` reads stdin until EOF; `./-` names an
actual file. Default output is a deterministic text summary followed by entries
in input order. `--json` emits one versioned document with unit, opening, expected
and calculated closing, net movement, closing difference, checkpoint counts,
reconciled boolean and entries. Each entry contains ID, amount, calculated balance,
expected_balance and difference; absent checkpoints use null for the last two.
stdout contains only the complete prepared report plus newline. Errors use stderr.
Output writes can fail part-way through; consumers must check exit status.

Exit 0: reconciled/help. Exit 1: valid input with discrepancies (report still
written). Exit 2: usage, malformed UTF-8/JSON or invalid schema/domain. Exit 3:
input read failure or input byte bound exceeded. Exit 4: report/output failure,
taking precedence over a discrepancy result. No file is modified or published.

Input limit: 256 KiB, 1024 transactions, JSON depth 8, 8192 values, 24 number
digits and exponent magnitude 12. Titles/descriptions, accounts, conversions,
imports from arbitrary bank formats and report publication are outside this first
schema. Reports are bounded to 1 MiB and written in console-sized chunks. stdin
is byte-bounded but has no deadline. Explicit file paths follow normal filesystem
semantics; this is not a confined file-access API or an atomic snapshot of a live
file being changed by another process.

## Acceptance and handover

Focused pure contract/model cases; source/saved independently expected reports;
exact fractional/exponent and negative cases; checkpoint divergence despite a
matching close; duplicate/missing/wrong-kind/unknown input; bounds and output
failure; a 1024-entry workload; packed installed use after source relocation.
Update the guide, catalogue and programme records. Reuse unchanged compiler,
JSON and filesystem evidence. No full verification or publication.

Website follow-up: the repository guide can be linked when a release containing
this application is selected. No release assignment or website deployment here.

## Delivery and evidence

The dependency-free application separates bounded input, strict domain decoding,
pure reconciliation and reporting. Two packed sample ledgers show ordinary
reconciliation and an earlier checkpoint discrepancy despite a matching close.
The [guide](../../guides/LEDGER_RECONCILIATION.md) adds B2-25–B2-28, with canonical
source links and installation instructions. A2/A6 and broader B3/B5 work remain.

Local focused acceptance passed in 10.61 seconds on the development Mac. It
covers strict root/transaction validation, duplicate keys and IDs, optional versus
null checkpoints, input numeric/identifier limits, exact tenths and exponents,
24-digit numeric preservation, negative/refund/zero entries, calculated totals
above the individual-input bound, independent expected text/JSON reports in source
and saved bytecode, stdin and file paths, 1024-entry reports, a late duplicate
without partial output, excess input/transaction refusal and installed named use
after packing and source relocation. Linux additionally checks `/dev/full` and
output-failure precedence over discrepancy status. This is focused application
acceptance, not whole-language or independent newcomer acceptance.

Self-review checked that expected values never replace accumulated balances,
that absent checkpoints are not counted as successes, and that comparisons and
both report formats retain exact values. JSON output uses the public encoder;
ordinary finite-decimal input and addition/subtraction cannot introduce a
non-terminating decimal. No new compiler, VM, library or installer change was
needed. The only rejected authoring attempt was a nonexistent Str.contains method
in a test, replaced with a stronger complete expected-text assertion.

Performance scope is the bounded 1024-entry workload in both report formats and
installed use. Compiled application and fixture artifacts are reused across the
negative cases. The application retains bounded arrays, uses a Set for duplicate
identity and prepares a bounded report before output; it creates no workers or
background tasks. The local gate timing is not a general throughput claim.

Documentation, workflow/routing, layout and inventory checks accompany the
exclusive manual `ledger` profile on Linux/macOS. Exact-head hosted results and
the merge are recorded on the delivery PR and GI#310. No full verification,
release assignment or publication is part of this delivery.
