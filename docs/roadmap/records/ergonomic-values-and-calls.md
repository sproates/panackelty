# Ergonomic values and calls

This development batch follows the [agreed ergonomics design](https://github.com/sproates/panackelty/pull/779)
and [Result/control-flow delivery](result-control-flow-implementation.md).
Release allocation remains unagreed.

Scope:

- Lazy Option defaults with `??`, preserving payload types, guards and explicit effects.
- Direct callable invocation, including returned closures, explicitly parenthesised
  callable fields and async calls. Ordinary dot calls retain method lookup.
- Contextual nominal record literals, nested literals and same-name field shorthand.
- Record updates that evaluate the base and replacements once, preserve the source
  and require proof of any guard on the complete updated value.

These lower to existing matching, call, binding and constructor mechanisms without
a VM opcode change. Record-field evaluation follows source order; the final
constructor reads saved values in declaration order. Guard proof uses evidence
from those saved values without repeating their runtime evaluation.

Named/default arguments and destructuring remain a subsequent batch because
they also change declaration metadata and its cached representation. Strings,
local updates and complete-example adoption remain outstanding. This record
does not claim the whole ergonomics programme is complete.

Focused validation passes 231 checker, 242 parser and 3,993 module-binding
assertions. Both new functional cases pass source execution, compilation and
saved-bytecode checks. Cache tests cover cold/warm parity, caller edits and
invalidation after an imported record layout or function body changes.

The refreshed seed reproduces identically through stages 2–4. Source coverage
acceptance passes all 79 sessions and 122 executions across the existing 112-file
manifest. Reviewed exclusion changes only move declaration positions and
identifiers; excluded source text and reasons are unchanged. All 79 coverage
integrity tests pass. This is local development evidence, not a published report.

The representative concise/explicit comparison produces equivalent instructions
after renaming three generated local labels. This bounds runtime overhead for
that fixture; it is not a general compiler performance benchmark. No VM opcode
or bytecode-version change is required.

Self-review checked evaluation order, expected-type propagation, guarded updates,
method/field precedence, cache behaviour and the specification against regression
cases. README installation and architecture contracts remain accurate because the
CLI, installation layout and component boundaries are unchanged.

Full local `make check` passed on 3 December 2026 in 853 seconds: unit 462s,
bootstrap 111s and functional 274s, followed by quick-start acceptance. Coverage
collection ran concurrently, so this is not a standalone performance comparison.
The historical timing warnings are not current acceptance thresholds.
Hosted integration acceptance is tracked in [PR #781](https://github.com/sproates/panackelty/pull/781).
This batch is delivered to `next` when that PR merges after its current-head checks pass.

The live website describes released syntax. Reference and article adoption is
release-gated; published articles require the owner's explicit review before editing.
