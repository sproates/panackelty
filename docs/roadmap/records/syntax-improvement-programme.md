# Syntax improvements programme

Historical design/publication record from 3 December 2026, retained when main and
next were reconciled for alpha.17. The dated status and remaining-work statements
below describe that checkpoint. ER01–ER14 and decimal formatting are subsequently
implemented and allocated to alpha.17. Use the [release readiness record](../../releases/ALPHA17_RELEASE_READINESS.md)
for current status and the [ergonomics guide](../../guides/LANGUAGE_ERGONOMICS.md)
for supported syntax. This history does not reopen completed work.

<a id="rm-181"></a>

**RM#181: Syntax improvements. Selected syntax implemented on next, updated 3 December 2026.**
The owner requested one programme covering the error-handling, optional-value
and other ergonomic examples discussed after the engineering-quality work.
This programme links the
[current design decisions](../../design/LANGUAGE_ERGONOMICS_DISCUSSION.md),
[implementation design](../../design/LANGUAGE_ERGONOMICS_IMPLEMENTATION_SPEC.md) and
[complete examples and validation sketches](../../design/LANGUAGE_ERGONOMICS_EXAMPLES.md)
in one review package. The design record owns semantics; this record owns
programme scope. The accepted implementation register linked below owns current
implementation progress; the design discussion preserves decision history.

| Area | Current state | Evidence / remaining work |
| --- | --- | --- |
| Result handling, pattern blocks/loops and early exits | Accepted on next | PR #780; complete-example regression in #784 |
| Option defaults and contextual records/updates | Accepted on next | PR #781 |
| Direct calls, named arguments, defaults and destructuring | Accepted on next | PRs #781–#782 |
| Local updates, multiline strings and interpolation | Accepted on next | PR #783 |
| Callback inference adoption and complete examples | Accepted on next | PR #784; existing inference reused |
| Decimal formatting | Contract agreed | [Precision, rounding and acceptance](../../design/DECIMAL_FORMATTING_CONTRACT.md); implementation pending |
| Grouped imports | Existing capability | No new syntax selected |
| Multi-value matching, cleanup helper, optional access, collection-method updates | Unselected | No implementation commitment |
| General ? composition, finally and automatic cleanup | Excluded | Preserve exclusion |

Implementation and behavioural acceptance are complete on `next` through
PRs #780–#784, ending at `945989a1` on 3 December 2026. The
[implementation register](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/docs/roadmap/records/language-ergonomics-implementation.md)
records ER01–ER14, the provisional 100/100 accepted baseline and validation evidence.
These features are unreleased; alpha.16 does not support the new syntax.
Release allocation remains unagreed. The separate [decimal formatting contract](../../design/DECIMAL_FORMATTING_CONTRACT.md)
is agreed but unimplemented. No finally or automatic cleanup is introduced.

## Outcome and boundaries

Make common programs read in execution order, without repeated success branches,
control flags, positional-field guessing or unnecessary type annotations. Preserve
explicit typed failures, purity, async boundaries, resource rules and predictable
execution. No exceptions, finally blocks, automatic cleanup, implicit error-to-text
conversion or silently widened return types are included.

`<-` is the agreed checked-binding direction, replacing the earlier `<=`
sketch. `or` handlers may recover with a compatible value or explicitly exit.
Use `operation() or return` for unused-success propagation. The earlier
underscore checked-binding alternative is withdrawn. Lazy Option defaults are
agreed; optional access remains unselected. The design table above and linked
specification supersede the earlier proposal's scope assumptions.

The programme extends the assessment in RM#129/GI#274. Reuse that issue for error
propagation; do not create a duplicate. No new programme issue has been created.
GI#274's original assessment is complete: the agreed design selects checked
Result handling, documents its boundaries and has tested real-program evidence.
PR #779 closed that assessment; release and formatting work remain separate.
EQ5 remains open in its separate programme.

## Historical proposal (not an accepted progress baseline)

The table preserves the earlier assistant proposal for traceability only. Its
Planned/0% cells are historical proposal values, not current design status or an
accepted progress denominator. Use the design table above for current status.
Weights cover design, implementation, tests, documentation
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

## Historical delivery sketches

The SX sections below preserve the pre-implementation plan. Their future tense
and pending statements are historical, superseded by the acceptance register.

## SX1: Agree the complete design

<a id="rm-182"></a>

HTTP State closure and temporary-note sketches are recorded, alongside validate
examples. Extend comparison to other real examples only where they exercise a
selected feature; console loops, gzip and collections are candidate review cases,
not mandatory new syntax deliverables. Review whole programs rather than isolated
expressions. Agree grammar,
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
conversion and local failure handling, including the required function return.
Basic break/continue and conditional pattern loops are now agreed, including
optional mismatch handling and Result error-payload bindings. Use the actual
console-input Result[Option[Bytes],Error] contract; do not assume Option alone.
Specification sections 1–3 define the proposed lowering and completion rules.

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
The owner agreed `??` as lazy defaulting for None, not suppression of Result errors.
Right-associative grouping in specification R2 is also agreed.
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
named function arguments are now separately agreed; do not confuse individual
parameter labels with constructing a record value. Do not silently introduce field defaults.

Acceptance: the seven Command fields are readable at the call site; duplicate,
missing and unknown fields are diagnosed; generic/nominal typing is preserved.
Specify source-order evaluation, interaction with contextual calls and field-name
compatibility. Preserve existing constructors and behaviour.

Record updates and record destructuring are also agreed. Updates retain the base
value's named type and preserve invariants, following R4's agreed proof/explicit-validation
boundary. Destructuring selects fields in bindings, loops and typed parameters.
R5a keeps destructured parameters positional-only. Acceptance
includes evaluation once, field typing, source immutability and binding scope.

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

Named arguments and default parameters are now included in the call-design work.
Keep positional arguments before named ones; supplied expressions evaluate in
written order. Missing pure defaults evaluate lazily in declaration order and may
reference earlier parameters. R5b now agrees full positional callable-value
signatures while statically resolved declarations retain labels/defaults.
Implementation and behavioural acceptance remain outstanding.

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
Collection-method update shorthand remains unselected. Revisit repeated append/add
assignments only when real code demonstrates a worthwhile improvement. Do not
disguise immutable value operations as shared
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
operation and cleanup failures; the latest example uses the existing proposed
`or` handler with a saved Result. No finally or automatic cleanup is introduced.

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

## Additional selected string work

Multiline strings and expression interpolation are agreed additions after the
historical nine-stage proposal. They are explicit implementation scope, not hidden
inside documentation adoption or represented by invented progress weights. Triple
quotes remove common indentation; expressions interpolate once left to right with
existing scalar formatting and normal effect rules. Follow R6's agreed whitespace
contract. Acceptance is ER12–ER13, including nested parsing, escapes and source spans.

Ordinary formatting functions are a separate API design workstream. Names, numeric
rounding, precision limits and output contracts remain open. Existing grouped
selective imports need no implementation change. Neither workstream blocks the
selected syntax contract.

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

## Remaining work

The owner authorised publication of the syntax design in
[PR #779](https://github.com/sproates/panackelty/pull/779). It merged after full hosted
validation; post-merge validation passed and GI#274 is closed. The new syntax
remains unreleased.

The selected syntax implementation is accepted on next. PR #779 published its
design record to main and closed GI#274. Choosing a release and promoting website
examples remain separate. The decimal formatting contract is now agreed; its
implementation and DF01–DF09 acceptance remain outstanding. Recording the contract
does not claim implemented support or assign it to alpha.17.

The old SX weights remain historical. ER01–ER14 use the clearly provisional
implementation baseline in the linked register; it totals 100/100 accepted.
No release or formatting work is silently included in that completed denominator.
