# Syntax improvements programme

<a id="rm-181"></a>

**RM#181: Syntax improvements. Planned, 1 December 2026.**
The owner requested one programme covering the error-handling, optional-value
and other ergonomic examples discussed after the engineering-quality work.
This record is an earlier proposed delivery outline, not agreed scope. The
[latest discussion](https://github.com/sproates/panackelty/blob/docs/language-ergonomics-discussion/docs/design/LANGUAGE_ERGONOMICS_DISCUSSION.md)
supersedes its initial syntax assumptions. Detailed scope, weights, delivery
slices and implementation estimates remain unagreed; proposed spellings are not
implemented language syntax.
Release allocation is not yet agreed. Implementation has not started.
On 2 December 2026 the owner settled error propagation and recovery at design
level, as recorded in the linked latest discussion. General question-mark composition is excluded by the subsequent owner decision.
Option defaults remain a candidate; named constructor fields are next. This does not complete SX1 for the whole
programme or credit any implementation work.

## Outcome and boundaries

Make common programs read in execution order, without repeated success branches,
control flags, positional-field guessing or unnecessary type annotations. Preserve
explicit typed failures, purity, async boundaries, resource rules and predictable
execution. No exceptions, finally blocks, automatic cleanup, implicit error-to-text
conversion or silently widened return types are included.

`<-` is the working checked-binding direction, replacing the earlier `<=`
sketch. `or` handlers may recover with a compatible value or explicitly exit.
Use `operation() or return` for unused-success propagation. The earlier
underscore checked-binding alternative is withdrawn by the owner. `?.`, `??`, direct callable invocation and other spellings below are
proposals to assess together, not individually approved grammar changes.

The programme extends the assessment in RM#129/GI#274. Reuse that issue for error
propagation; do not create a duplicate. No new programme issue has been created.
GI#274's original assessment can finish independently of the whole programme;
its closure must follow its own scope. EQ5 remains open in its separate programme.

## Earlier proposed baseline (not agreed)

The table preserves the earlier assistant proposal for review, not an accepted
programme baseline. Weights cover design, implementation, tests, documentation
and integration.
Control flow carries the largest share because of compiler, effect and resource
interactions. End-to-end adoption includes bootstrap and supported execution
paths. Estimates are provisional until the design identifies actual dependencies;
any rebaseline must be explicit. The parent is not counted again.

| Stage | Outcome | State | Weight | Completion | Earned |
| --- | --- | --- | ---: | ---: | ---: |
| SX1 / RM#182 | Coherent syntax and semantics contract | Planned | 10 | 0% | 0 |
| SX2 / RM#183 | Flat checked bindings and explicit control flow | Planned | 25 | 0% | 0 |
| SX3 / RM#184 | Optional defaults and explicit absence handling | Planned | 10 | 0% | 0 |
| SX4 / RM#185 | Named construction and field shorthand | Planned | 10 | 0% | 0 |
| SX5 / RM#186 | Direct callable invocation | Planned | 10 | 0% | 0 |
| SX6 / RM#187 | Concise updates | Planned | 5 | 0% | 0 |
| SX7 / RM#188 | Matching multiple outcomes | Unselected | 10 | 0% | 0 |
| SX8 / RM#189 | Use existing callback inference | Planned | 5 | 0% | 0 |
| SX9 / RM#190 | Complete examples, documentation and acceptance | Planned | 15 | 0% | 0 |
| **Total** | | **Planned** | **100** | | **0** |

## SX1: Agree the complete design

<a id="rm-182"></a>

Produce before/after versions of the HTTP State closure service, temporary note,
console-input loop, gzip decoder, subprocess command, State counter and collection
examples. Review whole programs rather than isolated expressions. Agree grammar,
precedence, evaluation order, scope, typing and diagnostics before compiler work.

Resolve these points explicitly:

- Distinguish ordinary `=` binding of a Result from checked `<-` extraction.
  Specify grammar and precedence without changing existing comparison operators.
- Missing `or` propagates a compatible error unchanged. Incompatible errors need
  explicit conversion; a Unit/Void function cannot return an Error implicitly.
- `or problem { ... }` recovers with a compatible successful value or explicitly
  exits. Error conversion uses explicit `return Error(...)`. The earlier arrow
  form for implicit conversion/propagation is withdrawn; any arrow shorthand
  must mean the same thing as the block form.
- `operation() or return` evaluates once, discards success and propagates an
  unchanged error from the nearest function. Named `<-` bindings retain the
  successful payload and use the same error compatibility rules. Bare Result
  statements do not auto-propagate; no underscore binding form is introduced.
- An explicit return leaves the nearest function or callback, not its caller.
  Specify how non-returning operations such as host.exit satisfy control-flow
  checking without treating arbitrary Unit-returning calls as terminating.
- No early exit schedules cleanup. Resource validity and existing ownership rules
  must hold on every path. Cleanup remains ordinary code after a saved Result.
- Optional absence, malformed input, recoverable Result errors and runtime traps
  remain distinct until explicitly handled. Support separate, shared, missing-only,
  invalid-only and no-local handling. A chosen fallback may handle invalid input;
  the language must not silently make that choice for the programmer.

Acceptance: owner-reviewed complete examples and a testable semantic contract,
including rejected programs and compatible lowering to existing mechanisms.
Planning alone is not SX1 acceptance; the decisions and review must be complete.

## SX2: Checked bindings and explicit control flow

<a id="rm-183"></a>

Implement the agreed checked binding, unchanged-error propagation, explicit error
conversion and local failure handling. Include explicit return, break and continue
where needed, and assess pattern-based loop spelling against console input's
Result[Option[Bytes],Error] rather than assuming it returns only Option.

Remove artificial finished/failed flags where direct control flow expresses the
same behaviour. Keep real state, counters and cleanup decisions. This covers the
write/read/decode chain and HTTP startup, clock failure and listen failure.

Acceptance includes sync/async and pure/effectful functions, nested callbacks,
loop nesting, payload evaluation exactly once, skipped later effects, error-type
mismatches, return coverage and invalid exits. The HTTP service must still return
503 on clock failure, retain its request count and return Ok from the handled
request. Its startup/listen failures must still report and exit as before.

## SX3: Optional defaults and explicit absence handling

<a id="rm-184"></a>

The owner excluded general question-mark composition on 2 December 2026.
Keep Option and Result distinct; do not silently combine or translate failures.
Assess `??` only as lazy defaulting for None, not as suppression of Result errors.
Optional method/field access remains unselected pending a convincing real case.
The earlier chaining proposal is superseded, not an implementation commitment.

Use the owner's example: `parse_port(arguments.first() ?? "8082")`, with a
normal checked binding and or handler around the Result. The helper name is
illustrative. Cover separate, shared and selective handling using explicit
Option/Result operations and ordinary functions, preserving both failure causes.
Specify fallback typing, precedence and single evaluation; evaluate the fallback
only for None. Preserve existing parse semantics unless a separately documented
API change is selected. No special missing/invalid handler selectors are added.

## SX4: Named construction and field shorthand

<a id="rm-185"></a>

The owner accepted contextual record literals as the working design on
2 December 2026: an expected named record type identifies an inline literal,
whose fields must satisfy that type. Cover function arguments, annotated bindings
and nested record fields where the expected type is unambiguous. Without context,
require an annotation or explicit construction; do not infer structural identity
between independently named records. Preserve explicit construction.
Replace positional guessing in process.Command and other records with named
fields. The owner agreed optional same-name field shorthand, rejection of
missing/unknown/duplicate fields, and exactly-once evaluation in written order
on 2 December 2026. Field order may differ from declaration order. Shorthand
requires an ordinary in-scope binding with the correct type. Ordinary
named function arguments are a design option, not an automatic expansion of this
record-construction deliverable. Do not silently introduce field defaults.

Acceptance: the seven Command fields are readable at the call site; duplicate,
missing and unknown fields are diagnosed; generic/nominal typing is preserved.
Specify source-order evaluation, mixing with positional arguments and field-name
compatibility. Preserve existing constructors and behaviour.

## SX5: Direct callable invocation

<a id="rm-186"></a>

The owner agreed direct invocation of callable values, with unchanged type and
effect checks. String-based invocation was thinking aloud only and is excluded:
no reflection or dynamic name-resolution feature is selected. Implementation
has not started. Allow direct invocation for callable values, for example next()
instead of next.call(), and await callback(...) for async callables. Cover locals,
parameters, returned closures and callable record fields. Resolve collisions with
namespace calls, owned methods and existing field access before implementation.

Acceptance: identical arguments, effects, captures, return values and evaluation
counts; generic and invalid-call diagnostics remain useful. Retain .call unless
an explicit compatibility decision says otherwise.

## SX6: Concise updates

<a id="rm-187"></a>

Compound assignment is agreed at design level wherever existing operators and
assignment permit it: numeric +=, -=, *=, /= and string += are examples. Preserve
fixed types, guards and arithmetic semantics; add no coercion or rounding.
Only existing legal mutable targets are in scope, evaluated once.

Postfix statement-only ++ and -- are also agreed for Nat and Int, including
guarded forms where += 1 or -= 1 is valid. No expression value, prefix form,
wrapping or new mutation target is introduced. Test valid statements and rejected
expression/prefix uses, immutable targets and existing arithmetic boundaries.
Assess repeated collection updates such as ordered = ordered.append(name) and
seen = seen.add(name), choosing clear syntax or an API improvement only where it
beats the existing form. Do not disguise immutable value operations as shared
mutation or suggest they have a different complexity.

Acceptance: mutable-local restrictions, arithmetic/guard checks, alias semantics
and evaluation order remain correct. Limit initial assignment targets explicitly;
complex targets must not evaluate receivers or indexes twice. An explicit design
rejection can settle collection shorthand without removing the numeric deliverable.

## SX7: Match multiple outcomes

<a id="rm-188"></a>

The owner agreed to leave multi-value matching and the proposed cleanup-combining
helper unselected. The example did not justify new syntax or a shared API.
Neither is an implementation deliverable. Revisit only when real recurring code
demonstrates a need. Keep explicit cleanup and existing preservation of both
operation and cleanup failures; no finally or automatic cleanup is introduced.

The earlier table retains its unagreed historical weights for traceability.
This scope decision earns no implementation credit; a selected delivery baseline
must be agreed separately rather than silently recalculating that proposal.

## SX8: Use inference that already exists

<a id="rm-189"></a>

The owner agreed the principle: omit redundant annotations where context
unambiguously supplies the type; explicit annotations remain available and useful
ones may be retained. This is existing inference, not a broader inference redesign.
Example adoption and validation remain outstanding.

Simplify HTTP route and State-update callbacks where receiving signatures already
supply parameter/result types. Compile each reduced example; do not assume every
annotation is redundant. Keep annotations where they resolve ambiguity or improve
the example. No new inference algorithm is included unless separately justified.

Acceptance: equivalent diagnostics and behaviour for accepted reductions, with
examples explaining when annotations are required. Prefer example-only edits to
compiler changes. Reuse existing map/reduce and value_or APIs where they already
express the desired operation clearly.

## SX9: Adoption and programme acceptance

<a id="rm-190"></a>

Convert the complete example set after the relevant features settle. Keep the
originals as test baselines or comparison evidence where useful, without retaining
obsolete parallel user documentation. Cover source execution, compilation and
saved bytecode, async callbacks, adverse inputs and cleanup combinations.

Update SPEC, compiler architecture/explanations, reference, guides and example
transcripts. Refresh the bootstrap seed when required. Measure representative
compiler/build and runtime effects against fixed baselines; sugar should not
silently add repeated work. Run focused checks during development and one final
full local validation per settled product batch, with applicable hosted gates.
Do not repeat full validation solely for informational completion records.

Website follow-up includes the filesystem API example and HTTP State article.
Show the owner exactly which published articles would change before editing them;
provide preview review and follow normal publication permissions. Unreleased
syntax must not appear as supported by the live alpha.16 documentation. Record
release-gated publication explicitly if it cannot happen at implementation time.

Acceptance: all selected outcomes are integrated and validated, old programs
retain their contracts, documentation accurately states version availability, and
any remaining release/publication dependency is visible rather than called done.

## Delivery order and estimates

1. SX1: one design PR, with complete examples and explicit choices for owner review.
2. SX2: the main error/control-flow batch; split only when risk requires it.
   SX7 is unselected and excluded from implementation batching.
3. SX3 and SX5: default/call ergonomics, sharing expression-precedence review.
4. SX4 and SX6: construction and updates, sharing evaluation-order review.
5. SX8 and SX9: adopt proven features, remove redundant annotations and finish
   documentation/acceptance. Example reduction can proceed earlier independently.

Earlier unagreed estimate: a large programme, roughly 6–9 implementation/documentation PRs
including design, excluding this scope-record PR and later release publication.
This is a planning estimate, not a fixed batching rule. Keep proven compatible
changes together and avoid full validation for each tiny spelling change.

Next action: consolidate the selected design against complete examples and
identify remaining concrete decisions. The contextual callback-inference
principle is agreed; example adoption remains outstanding. Multi-value matching
and the cleanup helper are unselected. Compound assignment, statement-only increment and
decrement, direct callable invocation and record-literal rules are agreed at
design level. Collection-method update shorthand remains unselected.
Retain the recorded Option/Result separation and the optional-default candidate.
Retain the now-settled error binding/recovery design and explicit cleanup. No
compiler implementation or release scope change is authorised by this record alone.
