# Comment tokenizer corpus subset

`comments.json` derives from html5lib-tests revision
[`c5495c53`](https://github.com/html5lib/html5lib-tests/tree/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer).
Its MIT [licence](LICENSE) is retained. Every case keeps its upstream fields,
one-based `filename#case` identity and the SHA-256 of its original fixture file.

Selection from the 14 inventoried `.test` files is deterministic: exclude the
XML-infoset suite; select non-double-escaped cases accepting `Data state` (the
default when omitted), beginning with `<!--`, whose expected output is exactly
one Comment token. This selects 198 cases from `pendingSpecChanges.test`,
`test1.test`, `test2.test` and `test3.test`. It isn't full tokenizer coverage.
The input strings and expected tokens are unchanged. Other input/state/output
combinations are outside this adapter. The
[current conformance register](../../../docs/roadmap/records/html-supported-conformance.md)
separates tokenizer selections from complete-tree and diagnostic evidence; the
foundation's 110 pending classifications are historical, not a current failure count.

The generator asserts all 198 token values and final offsets. It also checks
diagnostic codes and positions for the 183 cases containing an `errors` field;
absence of that field isn't silently treated as an assertion of zero errors.
The selected upstream columns use UTF-16 code units. The adapter converts them
to our Unicode-scalar columns after line-break normalisation, rejecting a
coordinate that splits a surrogate pair. Five supplementary-character EOF
positions differ numerically: `test3.test#140`, `#161`, `#229`, `#249`, `#269`.
Their original coordinates remain in the JSON. Local tests separately assert
original UTF-8 byte spans and scalar columns for CRLF and supplementary text.

`tests/html_tokenizer_generate.cjs` emits a temporary Panackelty program with
safe literal encoding, including control characters, quotes and interpolation
markers. The shell harness copies the exact scanner source alongside it, runs
through the CLI, compiles, verifies and executes v10, and compares results.
An intentionally wrong expected token must fail the source program. No network
access or Python test runner is required during validation.
