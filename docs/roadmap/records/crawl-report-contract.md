# Source-facing single-page report contract

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

Follow-up: [native terminal observations](crawl-terminal-observations.md) now
retain stop reasons and sink diagnostics and require `Result[Unit, Str]` handlers.
The account below records the earlier delivery boundary.

The source execution entry point needs a typed async runtime bridge which does
not yet exist. This batch establishes and tests the report that bridge will
return. It adds a local development `panackelty.crawl` package exporting
`crawl/report`; it does not add `crawl.run`, publish the package, or include it
in native distribution archives.

## Report semantics

The opaque `Report` keeps four facts separate:

- Handler outcome: successful completion, a returned error, a VM trap, or cancellation.
- Initial stop reason: no requested stop, a request, deadline, limit, handler failure or sink failure.
- Accepted item dispositions: acknowledgement, rejection before submission,
  definite failure without a write, or an externally uncertain effect.
- Sink outcome: finalised, finalisation failed with a diagnostic, or unfinished.

`terminal` checks that accepted items equal the sum of their terminal dispositions.
Missing and excess accounting fail with both counts in the error. Outstanding
items cannot be silently inferred as successful, failed or uncertain. The helper
validates arithmetic supplied by a caller; it does not authenticate runtime facts
or prove that individual item identities were accounted for correctly.

`complete` requires a successful handler, no stop, successful finalisation and no
rejected, failed or uncertain items. An empty successful invocation is complete.
Acknowledgements survive a later handler or sink failure; a requested stop remains
visible even when every accepted item was acknowledged. Completion concerns the
single-page invocation, not multi-page coverage or storage durability.

## Evidence

Twenty-two source assertions exercise the completion conditions, accounting
rejection and retained outcome fields. They run through the fixture's ordinary
source and saved-v10 entry points. The real HTTP native invocation cases also
construct source reports from actual handler results and delivery counts.
Expected observations check each outcome identity, both diagnostics and every
counter, not merely the aggregate completion boolean.

The driver supplies the stop reason from its controlled scenario and supplies
its own sink-finalisation diagnostic. The native invocation does not yet retain
an initial stop reason or a sink diagnostic. These checks establish report
projection, not a finished runtime reporting bridge. Returned handler errors and
VM trap details are passed through from the actual invocation.

Independent review found no blocking report-module defect. Its observation that
completion/count-only checks could hide wrong outcome mappings was addressed
with full outcome/diagnostic observations and explicit fixture-supplied stop
reasons. Existing ownership and cancellation tests remain unchanged.

This is pure library and fixture work. Focused source/saved execution, live HTTP
observations, fixture inventory, documentation/link checks and hosted integration
checks are appropriate. Production native execution, compiler and bytecode are
unchanged; repeating their full suites or sanitizer ownership checks adds no new
evidence for this report-only change. No performance superiority is claimed.

## Runtime bridge obligations

The next implementation must provide the typed async source entry point, check
route and sink contracts, preserve the initial stop reason, and build the report
from owner observations after producers and output settle. A handler's normal VM
termination must not erase its returned error. Later sink failure must not replace
an earlier stop reason. Terminal cancellation cannot promise a returned report.

The controlled single-page adapter still needs this source bridge. Full frontier
management, relative URLs, crawl policy, retries, practical applications and
comparative acceptance remain unfinished. The local report package is not a
substitute for those capabilities.

Final local acceptance passed: the source/saved fixture executes all twenty-two
report assertions, and the native HTTP cases check the full report projection,
including diagnostics. Existing source-context rejection, delivery and emission
assertions remain active. Fixture inventory, documentation links and whitespace
checks passed. Follow-up review accepted the strengthened projection evidence.
