# Native v10 bytecode contracts

These fixed vectors exercise the production reader. They preserve the malformed
header, truncation, constant, function, operand and effect cases from the
historical reference-codec corpus. Valid fixtures carry explicit function and
value schemas. Typed records, variants and callable values replace their old
untyped representations. Listings are reviewed native v10 output.

The original reference-codec vectors remain under `tests/fixtures/bytecode`.
Only the isolated historical decoder consumes those vectors. The production
reader rejects v9, including during nested invocation.

Some diagnostics now arise at the typed-profile boundary. Wrong function order,
unknown callees and calls without the required typed contract are rejected
before ordinary call checks. The native runner checks the exact diagnostic for
each vector. Dedicated typed TCP and host tests separately verify operation
arity, effects and the accepted counterpart of each rejected contract.
