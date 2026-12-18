# HTML and crawl functional completion

RM#191 / GI#789, 18 December 2026. Current priority: complete usable applications
and establish the supported contract. Dedicated performance optimisation is paused.

## Priority and acceptance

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
| Sustained functional crawl acceptance: current batch | [Repeated crawl and lifetime workload](crawl-lifetime-acceptance.md) | Eight 32-page runs, deterministic failure/cap outcomes and a recovery run in one process; exact records, retained/released checkpoints and independent HTTP counts; no speed target prerequisite |
| Comparative usability and correctness | Timing alone cannot establish comparability with Beautiful Soup/Scrapy | Compare complete extraction/crawl tasks, expected outputs, code/API burden and failure behaviour, stating each backend's differences |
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

## Current batch: sustained crawl and lifetime acceptance

The first three completion rows are integrated. Exercise repeated public-API
crawling in one process, retain and release extracted records, verify failure and
finalisation accounting and observe memory at acknowledged checkpoints. Obtain
independent review and address findings. After validated integration,
comparative correctness/usability remains the final functional row.
Release/publication remains separate, and dedicated performance tuning stays paused.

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
