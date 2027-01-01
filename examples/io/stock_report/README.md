# Minibar stock report with numeric quantities

This adapts the B5 stock-report replay to ordinary JSON numeric quantities using
`stdlib/numeric.to_nat`. It requires the matching development toolchain after
alpha.20. From the repository root:

```sh
./bin/panack run examples/io/stock_report/main.panack < examples/io/stock_report/stock.json
./bin/panack compile examples/io/stock_report/main.panack -o /tmp/stock-report.bc
./bin/panack run /tmp/stock-report.bc < examples/io/stock_report/stock.json
```

Both print:

```text
Minibar stock: Harbour_House (GBP)
Water: 3 x 0.1 = 0.3
Juice: 2 x 0.2 = 0.4
Nuts: 3 x 0.0125 = 0.0375
Total value: 0.7375 GBP
```

Quantities are JSON numbers from 0 through 9999, with no fractional part.
`3`, `3.0` and `30e-1` all mean three. `1.5` and negative values produce checked
conversion errors; text `"3"`, null and booleans are schema errors. A large integer
converts exactly but is rejected by the separate 9999 domain limit. Unit prices
remain exact JSON numbers from 0 through 10000. No currency conversion or implicit
rounding takes place.

The report reads stdin until EOF, buffers at most 16 KiB, allows at most 100 items,
rejects duplicates/unknown fields, and validates the whole report before stdout.
Hotel, currency and item labels use 1–64 ASCII letters, digits, hyphen or underscore.
JSON parsing is bounded to depth 4, 1024 values, 64-byte strings, 24 numeric digits
and exponent magnitude 12. There is no stdin timeout or general money policy.

Exit 0 means a report was written; 2 means input/decoding/schema/conversion failure;
3 means output failure. Diagnostics go to stderr. Input failure produces no stdout.
Try changing one quantity to `1.5`, then to `3.0`, and compare outcomes.

The [numeric reference](../../../docs/reference/numeric.md) owns the API contract.
The historical replay snapshot remains evidence of the earlier text-schema
workaround; this is its numeric adaptation, not another counted curriculum unit.
Run `sh tests/checked_numeric.sh` for the focused source/saved replay and boundaries.
