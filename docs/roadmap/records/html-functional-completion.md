# HTML and crawl functional completion

RM#191 / GI#789, 18 December 2026. **First version accepted by the owner.**
The five-row functional checkpoint is complete through PR #911, followed by the
reviewed [performance feasibility pass](html-performance-feasibility.md) in PR #912.

## First-version acceptance

Owner decision, 18 December 2026: accept the first version of the HTML parser and
crawler on the completed functional evidence and recorded supported scope.
This completes first-version implementation and functional acceptance. Further
performance investigation or an architecture change is not a prerequisite for
that acceptance and is not automatically started.

The known performance limitation is retained: the latest fixed 1,024-card workload
takes about 1.55 seconds for complete extraction. The earlier matched comparison
was about 45.8 times Beautiful Soup/lxml, against the still-unmet target of at most
twice. The latest run did not refresh the external comparison. Accepting this
version with that limitation does not claim competitive speed, full HTML5/CSS
conformance, general superiority over Beautiful Soup/Scrapy or production-soak
evidence. Future optimisation is deferred until separately prioritised.

Owner clarification, 18 December 2026: [high-quality repository and website
documentation](html-crawl-documentation.md) remains a real delivery requirement.
Match the stdlib/HTTP reference standard, with full API entries and worked guides.
The audit, concrete deliverables and documentation acceptance gate are recorded
separately; the first-version implementation acceptance is unchanged.

Documentation delivery, release allocation, installed-consumer release acceptance
and publication remain separate from accepted implementation. This decision does
not publish a release or authorise website publication. Keep RM#191 / GI#789 open
for documentation and release follow-through. The evidence below remains
the acceptance record; no new product tests are needed to record this decision.

## Earlier functional-completion priority

The owner wants a complete working system without an indefinite optimisation
cycle. Preserve the reviewed pipeline gains and eight-workload baseline. Performance
remains unaccepted: pausing tuning does not make the Beautiful Soup target met.
Only a new regression or performance that prevents a completion workload from
running within its existing resource limits interrupts functional delivery.

This decision supersedes performance-plan sequencing that would defer functional
crawl/lifetime acceptance until the extraction speed target is met. At the
functional-completion checkpoint below, present the remaining measured gap and
a bounded proposal before any further dedicated optimisation. No automatic second
performance batch, repeated benchmark matrix or compiler side quest.

## Remaining work and completion evidence

| Work | Concrete gap or decision | Completion evidence |
| --- | --- | --- |
| Structured export and failure reporting — delivered in PR #907 | JSON Lines and actionable failures now complement CSV/text | Public bounded exact JSON encoding; JSON Lines application output; actionable failure reports; source/saved output, escaping, limit and partial-output checks |
| Nested-section extraction: delivered in PR #908 | [Complete handbook application](html-nested-sections.md), with explicit ownership and JSON Lines | Public API only; independent expected records, inert/root/field edge cases, byte/count/depth boundaries and no-output failures |
| Supported conformance audit: delivered in PR #909 | [Consolidated contract and inventory](html-supported-conformance.md); 174 previously unselected trees pass without parser changes | Maintained source/saved checks and wrong-oracle controls; 925 of 928 unique pinned tree cases selected, with three versioned expectation exclusions; explicit tokenizer and contract boundaries |
| Sustained functional crawl acceptance: delivered in PR #910 | [Repeated crawl and lifetime workload](crawl-lifetime-acceptance.md) | Eight 32-page runs, deterministic failure/cap outcomes and a recovery run in one process; exact records, retained/released checkpoints and independent HTTP counts; no speed target prerequisite |
| Comparative usability and correctness: delivered in PR #911 | [Task-level comparison and usability assessment](html-comparative-acceptance.md) | Thirty handbook outcomes, four preserved pages and six complete crawl scenarios; exact backend differences, failure exits/partial output and API/code burden are explicit |
| User documentation: delivered on validated integration | [Repository and website documentation delivery](html-crawl-documentation.md) | Five references, two playbooks, full API inventory, checked examples and independent review; matching website content prepared, publication held until alpha.17 release |
| Release and publication | Development integration is not a released package | Owner-selected release, installed consumer acceptance and public references; keep separate from implementation completion |

The functional-completion checkpoint is reached when the first five rows have
recorded evidence and any contract failures are fixed or explicitly excluded.
It does not claim full HTML5/CSS conformance, performance acceptance or a release.

## Scope boundaries

The parser and crawler remain separate. Existing selectors, opaque document views,
explicit template access, typed routes, concurrency, redirects, robots, pacing,
retries and origin scopes are the supported foundation. Broader CSS syntax,
browser DOM mutation and shadow-root instantiation are not implied requirements
for this completion batch. Record a demonstrated application need before adding
them. Do not expand a vague milestone label into an unlimited compatibility goal.

## Functional-completion checkpoint

All five functional rows are integrated; PR #911 supplies the final comparative
evidence. The selected applications work and
their output/failure policies are comparable, with an explicit html.parser
recovery difference and unmatched resource/redirect contracts. This is not broad
superiority, complete HTML conformance or performance acceptance.

The [comparative assessment](html-comparative-acceptance.md#functional-checkpoint-and-performance-decision)
records the still-unmet speed target and a bounded proposal for any owner-selected
follow-up. The owner subsequently selected the bounded feasibility pass linked
above. That pass does not authorise production changes or release/publication.
The subsequent first-version acceptance above resolves the implementation
decision; RM#191 / GI#789 remains open for documentation and release follow-through.

## Completed export batch (PR #907)

Implement reusable JSON encoding in the standard library, then use it for
catalogue JSON Lines. Preserve exact numeric values: reject nonterminating rational
numbers instead of rounding. Preserve object order and reject duplicate names.
Bound output, nesting, values and numeric output; describe allocation limits honestly.
Report individual page and scheduler failures on stderr, preserving successful
records and a nonzero exit status. Run focused library and complete application
checks, obtain independent review, address findings, then integrate through the
normal hosted gate. Do not run unrelated compiler/runtime suites.

## Export implementation and review

The batch adds `stdlib/json.encode` with explicit output/depth/value/numeric
limits, exact finite decimals and typed errors. It shares the existing ordered
value model and duplicate-key policy. The catalogue now accepts `--jsonl`, using
that encoder rather than an application-specific serializer. It reports requested
URLs and individual page, scheduler, delivery and finalisation outcomes on stderr.
Successful earlier output is preserved on a later failure.

Independent review found two issues: per-page sink failures needed their own
explanation, and repeated scalar indexing made Unicode string encoding quadratic.
Both are fixed. Encoding walks UTF-8 forwards and appends ordinary runs; report
fixtures cover failed and unfinished page sinks. The reviewed implementation has
no remaining blocking code or API finding.

Focused validation covers 120 JSON assertions (88 parser, 32 encoder), all 318
pinned parsing fixtures and file inspection in source and verified saved v10.
A temporary `make install` candidate was relocated and passed the 120 assertions
and file inspection in both modes. It was not activated as the stable toolchain.
Four direct report checks exercise handler, stop, delivery, page/shared sink and
scheduler outcomes in source and saved v10. Informational documentation checks
pass. Catalogue assertions cover both CSV and JSON Lines, pagination, redirects,
retries, robots, overlap, Unicode/newlines, malformed pages, actionable failures
and causally verified partial-output retention. All source and saved assertions
completed; an in-flight harness edit interrupted its final summary. The frozen
script passed syntax checks and its full saved-mode matrix was rerun successfully;
completed source evidence was retained rather than recompiling the same programme
for every unchanged case again. Delivery takes effect on validated integration.

The 81 source-coverage integrity tests pass after refreshing the policy hash
for the JSON explanation update. Independent review confirmed that measured
scope, exclusions and assertion sessions are unchanged.

No compiler, VM, bytecode or parser-recovery change is part of this batch. No
performance target is declared met, and no new timing comparison was run.
