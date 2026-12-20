# Alpha.17 language and concurrency guides

20 December 2026. Repository delivery takes effect on validated integration into
`next`. No language, compiler, runtime or package behaviour changes in this batch.

## Delivered reader journeys

[Write clearer Panackelty](../../guides/LANGUAGE_ERGONOMICS.md) brings the accepted
syntax together rather than treating decimal formatting as the headline change.

| Accepted work | Guide coverage |
| --- | --- |
| ER01–ER02 | Checked Result binding, error conversion/recovery and standalone handling |
| ER03–ER05 | Conditional patterns, pattern loops, early exits and statement completion |
| ER06 | Lazy Option defaults, distinct from error recovery |
| ER07–ER09 | Contextual nominal records, shorthand, updates and destructuring |
| ER10 | Direct callable invocation, named arguments, defaults and evaluation order |
| ER11 | Local compound/postfix updates, fixed types and Nat underflow |
| ER12–ER13 | Multiline text and scalar expression interpolation |
| ER14 | Practical HTTP, developer-tool and crawler journeys; explicit temporary-file cleanup |

Decimal formatting appears as an ordinary library call in a complete program.
The guide preserves the owner's explicit decision: no finally block, defer or
implicit exception cleanup. Migration advice explains when to retain `match`.

[Async work, concurrency and ownership](../../guides/CONCURRENCY.md) explains
sequential await versus owned overlap, cooperative scheduling, HTTP listener and
crawler lifetimes, shared State versus snapshots, route captures, budgets,
acknowledgement, uncertain writes, cancellation and host grants. General public
worker construction and multicore execution are not claimed. The existing
complete HTTP/crawler guides supply the supported applications.

The guide index, language tour, API recipes, callable/State, async and crawler
guides now lead to these journeys. Old variable-only interpolation advice is
corrected while preserving the previous tour anchor. Release readiness records
repository completion separately from website integration and release acceptance.

## Focused evidence

`tests/language_guides.sh` extracts four complete ergonomics programs directly
from the guide and compares exact output in source and verified saved-bytecode
execution. It also builds the concurrency configuration in a real local crawl
package consumer and checks all selected scheduling values in both modes. The
existing async standard-library gate registers this check once.

These checks passed locally, along with documentation checks. Existing unchanged
HTTP/crawl lifecycle, State and temporary-note fault-injection evidence is reused;
this documentation batch does not rerun whole-project or release validation.
The integration PR records its exact-head hosted results.

## Remaining boundary

Website documentation is held until alpha.17 release. No live page or published
article is changed here. Exact-release toolchain/package acceptance, installation
startup disposition, signed package delivery, clean-Mac acceptance and published
version interoperability remain in the [release checklist](../../releases/ALPHA17_RELEASE_READINESS.md).
