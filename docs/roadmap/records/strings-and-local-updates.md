# Strings and local updates

This batch follows [named arguments and destructuring](named-arguments-and-destructuring.md)
and the [agreed ergonomics design](https://github.com/sproates/panackelty/pull/779).
Release allocation remains unagreed.

Expression interpolation accepts scalar fields, indexes, arithmetic and calls,
including named/defaulted calls and nested quoted expressions. Placeholders run
once in written order, under existing purity and async rules. Simple local
interpolation retains its prior representation. Complex placeholders use local
bindings and the existing scalar formatting instruction, with no new opcode.

Multiline text removes delimiter lines and common spaces/tabs, preserves extra
indentation and intentional blank lines, and normalises source CRLF. Interpolated
values keep their whitespace. Expressions retain their raw source text and original
coordinates through outer dedenting; both diagnostics and instruction source maps
cover this boundary. Existing string escapes and literal-placeholder concatenation
remain available.

Compound assignments and statement-only postfix updates reuse binary-operation
and mutable-assignment checks. Types and guards remain fixed. Integer division
does not round, Nat decrement requires an underflow proof, and prefix/expression
increments or field/index mutation are rejected. Prefix double negation now needs
`-(-value)`, because `--` is reserved for the postfix statement.

Focused validation passed 313 checker, 4,033 module-binding/cache, 56 source-map,
242 parser and 15 lexer assertions. Functional candidate probes cover written-order
effects, a right-hand side that mutates the original assignment target, nested
strings, tabs, CRLF, blank lines and escaped delimiters. The final compiler seed is
`55c3204a9af28deaf5a7a9b5e698ac887cefa7165ef529bfdae67d1a50b2fe30`;
stages 2–4 are byte-identical and the standard-library conformance hash is
unchanged. Native oracle artifact checks passed. Full local `make check` passed
in 882 seconds, including public-CLI source/bytecode fixtures, positioned failure
cases, release smoke and quick start. Coverage collection ran concurrently for
part of the run, so this is not a standalone timing comparison. Delivery to `next`
takes effect when [PR #783](https://github.com/sproates/panackelty/pull/783) merges
after hosted acceptance. The PR records exact-head checks and merge evidence.
This finishes this batch; no separate issue is closed.

Coverage retains all 112 measured files, 79 sessions and 122 executions. All source
and toolchain hashes match the candidate. Reviewed exclusion changes are limited
to parser imports, the PreparedString declaration and moved declaration positions.
No executable exclusion is introduced. The original policy gate and all 79
integrity tests pass; the local working-tree report is not published coverage.

Final paired self-compilation produced identical bytecode in 15.39s using the
baseline compiler and 16.08s using the candidate, an observed 0.69s increase. An
earlier development pair measured 15.37s and 15.51s. These limited samples do not
isolate timing variability from parser cost. The delivery recommendation is to
retain the semantic changes and monitor representative compilation under the
standing performance programme. No new threshold or completed performance
milestone is claimed. Plain strings and simple local interpolation use a fast path;
complex placeholders add temporary bindings and concatenation as needed.

Complete-example adoption remains subsequent work. Website references and published
articles continue to describe released syntax; adoption is release-gated and
article changes require their own review. No publication occurs in this batch.
