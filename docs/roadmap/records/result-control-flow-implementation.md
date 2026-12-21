# Result handling and control-flow implementation

This is the first implementation batch from the [agreed ergonomics design](https://github.com/sproates/panackelty/pull/779).
Release allocation and delivery weights remain unagreed.

Implemented in [PR #780](https://github.com/sproates/panackelty/pull/780), with
delivery to `next` effective on merge after its current-head hosted checks pass:

- Checked Result binding, unchanged-error propagation, recovery and standalone
  handling that discards success.
- Conditional variant blocks and loops, including Result error-payload handlers.
- Explicit function returns and loop exits, scoped to the nearest function and
  active loop, with pending operand cleanup before loop jumps.
- Conservative process-termination proof through resolved wrappers, preserved
  across cached imports and invalidated when a wrapper changes.
- Explicit-cleanup acceptance covering successful work and cleanup, each failure
  independently, and both failures together. No automatic cleanup is introduced.

The specification and compiler notes describe the conservative limits of wrapper
analysis. Local bindings, loops, recursion and unknown callable values do not
establish that a wrapper never returns.

Focused validation passed: 237 parser assertions, 188 checker assertions,
execution fixtures, cached-wrapper invalidation and HTTP closure source/bytecode
acceptance. The refreshed compiler reaches a byte-identical fixed point. Full
`make check` passed in 807 seconds on tree
`57dee594a1602b6ad243355aaa0c74fb33f7d5ad`, including bootstrap, functional,
release-smoke and quick-start acceptance. Three additional expression-stack
regression cases and informational records are the only subsequent changes;
their named functional case and documentation checks are validated separately.
The first hosted run identified a missing source-coverage inventory entry for
the new completion-analysis module. Integration includes that module in measured
scope and reviews the resulting exclusion inventory without changing the corpus
or weakening the integrity checks. All 79 coverage sessions and 122 executions
passed with the reviewed 112-file scope, as did the 79 fast integrity tests.
The local coverage report is development evidence, not a published report.
Hosted acceptance is recorded on PR #780;
this batch does not constitute a release.

The remaining ergonomics batches cover records and calls, Option defaults,
destructuring, strings and local updates, then complete-example adoption and
cross-feature acceptance. Formatting APIs remain a separate design task.
