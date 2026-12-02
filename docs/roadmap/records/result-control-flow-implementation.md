# Result handling and control-flow implementation

This is the first implementation batch from the [agreed ergonomics design](https://github.com/sproates/panackelty/pull/779).
Release allocation and delivery weights remain unagreed.

Implemented on the development branch:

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
Integration is pending; this record does not claim release or hosted acceptance.

The remaining ergonomics batches cover records and calls, Option defaults,
destructuring, strings and local updates, then complete-example adoption and
cross-feature acceptance. Formatting APIs remain a separate design task.
