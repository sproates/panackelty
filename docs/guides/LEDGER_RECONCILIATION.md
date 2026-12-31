# Reconcile a ledger exactly

A closing balance can agree even when an earlier running balance was wrong. This
application checks both. It adds signed transactions to an opening balance,
compares any supplied checkpoints and reports the final difference. Every value
stays exact throughout parsing, calculation and reporting.

The [application source](../../examples/tools/ledger/src/main.panack) is a complete
installable command, organised into input, contract, model and report modules.
For the smaller language patterns, start with [exact prices and JSON
configuration](LANGUAGE_DATA_EXAMPLES.md).

## Try the supplied ledgers

Use native alpha.20 or a matching development toolchain and the current source
checkout. From `examples/tools/ledger`:

```sh
panack run reconcile balanced.json
```

The sample starts with 100 EUR, subtracts a purchase of 12.55 and adds a refund of
2.5. It produces:

```text
Ledger EUR
Transactions: 2
Opening: 100
Net movement: -10.05
Expected closing: 89.95
Calculated closing: 89.95
Difference (calculated - expected): 0
Checkpoints: 2; mismatches: 0
Result: reconciled
Entries:
purchase: amount=-12.55; balance=87.45; expected=87.45; difference=0
refund: amount=2.5; balance=89.95; expected=89.95; difference=0
```

Now try `panack run reconcile discrepancy.json --json`. Its opening and closing
balances are both zero. A receipt adds 10, but its recorded running balance is 8;
a reversal later subtracts 10. The tool reports the earlier difference of 2 and
exits 1 even though the final difference is zero. It never resets its calculated
balance to a checkpoint merely to make the next entry agree.

## Install and run it elsewhere

From the application directory:

```sh
panack install --path . --offline
panack ledger reconcile balanced.json
panack ledger reconcile discrepancy.json --json
```

The installed command works from any directory, with input paths resolved from
the caller's working directory. It owns a copy of its sources. The input file
still needs to exist at the path you supply; installing a program does not make
its sample filenames globally available.

`panack pack --output ledger.tar.gz` creates a self-contained application archive,
including both sample inputs and the README. There are no package dependencies.
The application has not been independently published.

Use `panack ledger reconcile - --json` to read from stdin until EOF. Use `./-` if
an actual input file is named `-`. `panack ledger --help` prints the command usage.

## Transaction format

```json
{
  "version": 1,
  "unit": "EUR",
  "opening": 100,
  "expected_closing": 89.95,
  "transactions": [
    {"id": "purchase", "amount": -12.55, "expected_balance": 87.45},
    {"id": "refund", "amount": 2.5, "expected_balance": 89.95}
  ]
}
```

All five top-level fields are required. Every transaction requires `id` and
`amount`; `expected_balance` is optional. Omitting it means unchecked. Supplying
null, a string or a boolean is an error, not another spelling for missing.
Unknown fields and duplicate JSON keys are rejected.

The unit is a 1–16 character ASCII label using letters, digits, underscore or
hyphen. It describes the common unit of all amounts. The program does not infer
currency precision, convert units or combine accounts.

IDs contain 1–64 ASCII letters, digits, period, underscore, colon or hyphen.
They must be unique and are case-sensitive. Transactions are processed in input
order; there are no implicit dates or sorting rules. Zero entries, negative
opening balances and empty transaction lists are valid. Positive amounts add to
the balance; negative amounts subtract. Whether a particular refund is positive
or negative depends on the ledger being supplied.

Each supplied amount or balance is bounded to ±1,000,000,000,000. Calculated totals
may exceed that input bound after many additions. The JSON decoder accepts up to
24 digits per number and exponent magnitude 12. Decimal and exponent notation
are decoded directly to exact `Rat` values.

## Exact means no rounding policy is hidden

`0.1 + 0.2` reconciles exactly to `0.3`. A difference of `0.000001` remains a
discrepancy. The application has no tolerance and does not round to two decimal
places before comparison.

Reports also preserve the exact value. They use the JSON encoder's finite decimal
representation, even in the text report. Consequently, `0.10` may be printed as
`0.1`; this removes a textual zero, not precision. The input is finite decimal,
and addition/subtraction cannot introduce a repeating decimal such as one third.
The report encoder's error path is nevertheless handled explicitly.

For an application that needs fixed-width rounded display, see
[exact_prices.panack](../../examples/exact_prices.panack). That is a different
presentation policy and must not silently alter reconciliation.

## Reports and exit status

The text report contains a summary followed by every entry in input order. An
entry without a checkpoint says `checkpoint=unchecked`. Every difference uses
**calculated minus expected**, so a positive difference means the calculated
balance is higher.

`--json` emits one schema-1 object with these fields:

| Field | Meaning |
| --- | --- |
| `version`, `unit` | Report version and the supplied unit label |
| `opening`, `expected_closing`, `calculated_closing` | Exact balances |
| `net_movement` | Calculated closing minus opening |
| `difference` | Calculated closing minus expected closing |
| `checkpoints`, `mismatches` | Supplied running-balance checks and failed checks |
| `reconciled` | True only when closing and every checkpoint agree |
| `entries` | Ordered objects containing `id`, `amount`, `balance`, `expected_balance`, `difference` |

Absent entry checkpoints produce null `expected_balance` and `difference`.
Numeric output is exact JSON; a downstream consumer must also use exact numeric
parsing if it needs to retain that guarantee. Whole-input validation and report
preparation finish before the first stdout write. Diagnostics go to stderr.

| Exit | Meaning |
| --- | --- |
| 0 | Reconciled, or help displayed |
| 1 | Valid input with a discrepancy; the report was written |
| 2 | Invalid command, UTF-8, JSON, schema or domain value |
| 3 | Input could not be read or exceeded the input byte bound |
| 4 | Report preparation or output failed, even if a discrepancy was found |

Check the status when redirecting output. A later write can fail after earlier
chunks have reached stdout; the program cannot retract them. It never rewrites
the ledger or publishes a report file itself.

## Design and limits

[contract.panack](../../examples/tools/ledger/src/contract.panack) validates all
entries and uses a `Set[Str]` for duplicate detection. [model.panack](../../examples/tools/ledger/src/model.panack)
is pure: it carries the exact running balance and records each comparison.
[report.panack](../../examples/tools/ledger/src/report.panack) chooses text or JSON
without changing the result. Input/output effects remain at the command boundary.

Input is bounded to 256 KiB and 1,024 transactions. JSON depth is limited to 8 and
its value count to 8,192. Reports are bounded to 1 MiB, then written in chunks
below the console API's per-write limit. stdin has no time limit. File reads use
ordinary filesystem paths and do not promise an atomic snapshot while another
process edits the file.

This reconciles the data supplied, including stated checkpoints. It does not
prove that every real transaction was supplied, match two independent sources,
understand arbitrary bank formats or provide a full accounting system.

Run `sh tests/ledger.sh` from the repository root for focused contract, arithmetic,
source/saved report, large-input, failure and installed-relocation acceptance.
The guide extends the language/data curriculum with:

| Unit | Composition lesson | Boundary |
| --- | --- | --- |
| B2-25 | Carry exact JSON values through a complete calculation | Tenths, exponents, negative values and tiny discrepancies |
| B2-26 | Separate missing checkpoints from invalid values | Optional field versus null; duplicate transaction identity |
| B2-27 | Accumulate state without replacing it with expected data | A wrong checkpoint followed by a matching close |
| B2-28 | Preserve meaning across reports and command status | Discrepancy report versus invalid input; exact downstream parsing |

These are extensions to the existing numeric and JSON lessons, not four new
language features or a claim that the full examples programme is complete.
