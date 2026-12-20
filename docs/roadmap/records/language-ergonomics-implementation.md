# Language ergonomics implementation

Updated 3 December 2026. This register consolidates implementation acceptance for
the [agreed design, PR #779](https://github.com/sproates/panackelty/pull/779).
PR #779 is published on `main`; its publication is separate from development
integration. The owner allocated the accepted changes to alpha.17; see the
[current release checklist](../../releases/ALPHA17_RELEASE_READINESS.md). Nothing here claims released
alpha.16 support or authorises website or article publication.

## Acceptance register

No implementation weight baseline was previously agreed. These provisional
weights sum to 100 and estimate relative compiler, testing and adoption scope.
Control flow/completion and calls carry more weight than bounded syntax lowering.
They are a new reporting baseline, not a retrospective claim about an earlier
percentage. PR #784 merged as `945989a1` after its hosted checks passed.
ER14 is accepted and the provisional accepted total is 100/100. ER10 spans both the values/calls and named-call batches.

| Design ID | Outcome | Weight | Accepted | Earned | Evidence |
| --- | --- | ---: | ---: | ---: | --- |
| ER01 | Checked Result binding | 12 | 100% | 12 | PR #780 |
| ER02 | Statement Result handling | 5 | 100% | 5 | PR #780 |
| ER03 | Conditional pattern blocks | 7 | 100% | 7 | PR #780 |
| ER04 | Loops and early exits | 10 | 100% | 10 | PR #780 |
| ER05 | Completion analysis | 8 | 100% | 8 | PR #780; adoption regression below |
| ER06 | Lazy Option default | 5 | 100% | 5 | PR #781 |
| ER07 | Contextual record construction | 6 | 100% | 6 | PR #781 |
| ER08 | Record updates | 5 | 100% | 5 | PR #781 |
| ER09 | Record destructuring | 6 | 100% | 6 | PR #782 |
| ER10 | Direct/named calls and defaults | 12 | 100% | 12 | PRs #781–#782 |
| ER11 | Local compound and postfix updates | 5 | 100% | 5 | PR #783 |
| ER12 | Multiline text | 4 | 100% | 4 | PR #783 |
| ER13 | Expression interpolation | 7 | 100% | 7 | PR #783 |
| ER14 | Complete-example adoption | 8 | 100% | 8 | PR #784, merged after hosted checks |
| **Total** | | **100** | | **100** | **All fourteen items accepted on `next`** |

Merged implementation evidence:
[Result/control flow](result-control-flow-implementation.md),
[values and calls](ergonomic-values-and-calls.md),
[named arguments and destructuring](named-arguments-and-destructuring.md), and
[strings and local updates](strings-and-local-updates.md).
PRs [#780](https://github.com/sproates/panackelty/pull/780),
[#781](https://github.com/sproates/panackelty/pull/781),
[#782](https://github.com/sproates/panackelty/pull/782) and
[#783](https://github.com/sproates/panackelty/pull/783) are merged.
Their dated batch records preserve validation evidence; this register supersedes
their conditional delivery and remaining-work wording.

## Final example adoption

The temporary-note example saves its work Result with ordinary `=`, attempts
cleanup explicitly, then returns the saved outcome or combined error. Checked
extraction is used only where early exit is intended. There is no finally block,
defer, exception or implicit cleanup. Cancellation, traps and process exit do not
acquire any new cleanup guarantee.

Both HTTP State examples default absent arguments with `??`, retain the existing
invalid-port trap, count requests before attempting the clock read and return a
handled 503 on clock failure. Startup/listen errors still report then exit;
reporting failures remain ignored. State updates remain atomic. The contextual
example provides `AppContext` explicitly as the generic context for its record
literal. The standalone counter directly calls its returned closure.

Validated dispatch retains its exact output and demonstrates checked extraction
and destructuring. `validation_policies.panack` demonstrates conversion to Str,
a valid fallback, and unchanged typed validation errors. Guarded Label rendering
retains concatenation where interpolation support remains deliberately deferred.

Adoption exposed a compiler defect: a recovery arm that returns from its enclosing
function was still required to prove a guarded success value. The checker now
skips that value proof only for an arm already known not to complete. Four
regressions cover Result return, Void exit, an all-returning Option fallback and
continued rejection of an invalid value-producing recovery arm. This corrects
the agreed contract; it adds no syntax or new completion inference.

## Validation and performance

Focused checks passed 317 checker and 4,033 module-binding/cache assertions,
native oracle artifacts and the fixture inventory with its mutation tests.
The HTTP acceptance script passed both handler styles in source and bytecode,
including port input, clock failure, concurrency and occupied-port failure.
Nine temporary-note scenarios passed in both execution forms, checking every
work stage, all four work/cleanup outcomes, output failure and reporting failure.
The functional inventory also retains the real filesystem success case.

The refreshed seed is
`3db56a883278ea0d2dbd7975d4c9bf18fcc07cfeefb865cad884dd591ccec7e0`;
stages 2–4 are byte-identical and standard-library conformance retains hash
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
All 84 source-coverage integrity tests pass.

Measured coverage passed with all 112 files, 79 sessions and 122 executions.
Source, compiler and VM hashes match the collected candidate; the exclusion
inventory and manifest are unchanged. The original policy gate passed without
modification. This local working-tree report is not published coverage.

Full local `make check` passed in 891 seconds, including all 643 functional
transcript assertions, release smoke and quick start. Coverage ran concurrently
for part of the run, so this is not a standalone timing comparison. Hosted
acceptance is authorised for [PR #784](https://github.com/sproates/panackelty/pull/784).
Its merge after green checks completes ER14 and the implementation programme
at 100/100 on the provisional baseline. The PR records exact-head hosted and
merge evidence. No separate issue is closed by this batch.

Paired compilation of the same compiler sources took 15.46 seconds with the
baseline seed and 16.06 seconds with the candidate, producing identical bytecode.
These single observations overlap other local validation and do not establish a
regression or performance improvement. The compiler change adds one completion
type check; the examples preserve work ordering, IO calls and atomic State updates.
The standing performance programme remains open.

## Website follow-up

After a matching native release is agreed and published, update the filesystem
temporary-note reference, validation guidance, HTTP/State examples and ergonomics
syntax references. The owner must review any proposed changes to the published
HTTP article separately. The core maintainer owns that release-gated follow-up;
no website or article content changes in this batch. Keep alpha.16 examples valid
for their stated released version until that coordinated update.
