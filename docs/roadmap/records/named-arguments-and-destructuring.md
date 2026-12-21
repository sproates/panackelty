# Named arguments, defaults and destructuring

This development batch follows [values and calls](ergonomic-values-and-calls.md)
and the [agreed design](https://github.com/sproates/panackelty/pull/779).
Release allocation remains unagreed.

The batch adds declaration-based named arguments, pure parameter defaults and
record destructuring in local bindings, loop items and typed parameters.
Callable values retain their full positional arity. Destructured parameters are
positional-only; their field bindings do not become argument labels.

Calls save supplied arguments in written order, then evaluate omitted defaults
in declaration order. Declaration-owned pure helpers keep default lookup in the
original module and check defaults even when no call omits an argument. Argument
bindings preserve guard checks, and async lowering retains explicit await and
the requirement to use non-Unit results.

Declaration metadata and disposable cache formats change together. Cache checks
cover warm reuse, caller edits, renamed labels, changed defaults and positional-only
destructured parameters. There is no VM opcode or bytecode-version change.

Focused validation passes 279 checker, 242 parser and 4,013 module-binding
assertions. Source and saved-bytecode functional probes pass, including reordered
awaited arguments and a saved guarded value whose original variable is subsequently
mutated. Cache reuse and label/default invalidation pass. The refreshed compiler seed
`18ae042b9029e44acd91ef7c297c9381acc8bace2e7b15eba5db7baf4302db5a`
reaches a byte-identical fixed point across stages 2–4; the standard-library
conformance hash is unchanged. Full local `make check` passed in 866 seconds, including functional, packaging,
release-smoke and quick-start checks. Coverage collection ran concurrently for
part of this run, so its duration is not a standalone comparative benchmark.
Delivery to `next` takes effect when [PR #782](https://github.com/sproates/panackelty/pull/782)
merges after hosted acceptance. The PR records exact-head checks and merge evidence.
This finishes this batch; no separate issue is closed.

Source coverage preserves 112 measured files, 79 sessions and 122 executions.
The source and toolchain hashes match the candidate. Reviewed exclusion changes
cover imports, the new pattern declaration and the existing namespace qualifier
in the extended generated encoder; its executable call chain remains measured
and covered. The original policy gate and all 79 integrity tests pass. This local
working-tree report is validation evidence, not published coverage.

The final paired compilation of the same compiler source produced identical
bytecode: baseline 15.10s, candidate 15.19s. Two earlier development pairs measured
14.99s/15.10s baseline and 15.83s/15.07s candidate, with order reversed for the
second pair. These limited samples do not establish a consistent compilation
regression or speedup. Existing positional calls retain
their emitted code. Omitted defaults use one pure helper call per omitted
parameter; this preserves declaration scope but is not an inlining optimisation.

Strings, local updates and complete-example adoption remain subsequent work.
The live website continues to describe released syntax; adopting these features
in website references or published articles is release-gated.
