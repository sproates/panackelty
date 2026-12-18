# HTML and crawl delivery milestones

RM#191 / GI#789, updated 18 December 2026. This is the current milestone view
for the HTML toolkit and crawler programme. It replaces the repeated provisional
percentage as the progress report. Historical weighted estimates remain in earlier
delivery records; they are not a current estimate of completion.

**First version accepted by the owner on 18 December 2026.** The
[acceptance decision](html-functional-completion.md#first-version-acceptance)
completes first-version implementation and functional acceptance with the known
performance limits retained. The comparative speed target remains unmet; further
optimisation is deferred until separately prioritised. RM#191 / GI#789 stays open
for [repository and website documentation](html-crawl-documentation.md), release
allocation, installed-consumer release acceptance and publication, not additional
first-version implementation. Five references and two playbooks now meet the
documented stdlib/HTTP quality bar on validated integration; matching website
content is prepared. Website integration and publication wait until alpha.17 is
released. No publication is authorised here.

[Sustained functional acceptance](crawl-lifetime-acceptance.md) now supplies
eight repeated concurrent crawls, exact failure/cap outcomes and a recovery crawl
in one process. Source/saved transcripts agree, each with 296 application fetches;
retained/released RSS observations and their limits are recorded. PR #910
delivered this bounded acceptance.

The [functional-completion record](html-functional-completion.md) preserves the
five completed evidence rows and the owner acceptance decision. JSON encoding,
catalogue JSON Lines and detailed failure reports are delivered
in PR #907. The [nested-section application](html-nested-sections.md) adds explicit
parent/child ownership, JSON Lines and bounded validation before output.

The [supported-conformance audit](html-supported-conformance.md) consolidates
all local pinned trees, tokenizer subsets and contract limits. It adds 174
previously unselected trees without parser changes: 925 of 928 unique tree cases
are selected, with three versioned instruction exclusions, on validated
integration. Wider upstream conformance is not implied.

Progress is a usable capability with evidence, not elapsed effort or a PR count.
A validated development capability does not imply performance acceptance or a
published release.

| Area | Delivered capability | Remaining work |
| --- | --- | --- |
| Architecture and foundations | Separate parser/crawler design, general concurrency, bounded tree representation and opaque handles; complete applications supply functional evidence | First version accepted; release follow-through remains |
| User documentation | Five API references, two complete playbooks, public-surface inventory, focused examples and independent review; matching website content prepared | Website production integration and release publication after alpha.17, with installed-consumer and live-page acceptance |
| Document parsing | Named/numeric references, attributes, text/script modes, doctypes/document modes, implied wrappers, scoped end recovery, formatting/adoption, tables/fostering, forms, selects, ruby, noscript, inert processing instructions, frameset documents, context-aware fragments and input-character recovery ; [document-tree audit](html-tree-conformance.md) selects 109 applicable trees, explaining three historical instruction exclusions; [wider coverage](html-wider-conformance.md) adds complete tests2/tests6 selection (115 cases, both scripting modes, including 13 fragments) on validated integration | Wider upstream coverage is outside the bounded checkpoint |
| Template contents | Separately owned fragments, nested/table recovery, form/formatting isolation and extraction exclusion; [parser evidence](html-template-content.md) and opaque fragment views in the [handles batch](html-public-handles.md) | No shadow-root instantiation or DOM mutation claim; those are outside current completion scope |
| Embedded SVG and MathML | Namespaces, integration points, foreign end/start recovery, adjusted names/attributes and CDATA; delivered on validated merge of [PR #863](https://github.com/sproates/panackelty/pull/863) | General conformance is not claimed; release publication remains separate |
| Queries and extraction | Saved-file title/link and product extraction; opaque handles, prepared navigation, bounded selectors, scoped text and explicit template access; [literal-name escaping and dynamic-ID extraction](html-identifier-implementation.md) on validated integration | First version accepted; release follow-through remains |
| Crawling | General concurrency primitives are available; the HTTP-worker gate proves typed handler fetching; bounded delivery and source emission add explicit sink acknowledgement; a single-page native owner composes typed context admission and invocation lifetime; the source report contract is delivered, with native stop and sink observations; [source invocation with async sinks](crawl-source-run.md) is delivered; [bounded same-origin linked-page traversal](crawl-frontier-links.md) adds URL resolution, FIFO admission and a sequential source example; [concurrent page groups](crawl-concurrent-groups.md) add overlapping requests, serial delivery and shared finalisation; [rolling scheduling](crawl-rolling-scheduling.md) adds dynamic slot replacement and whole-schedule reports; [typed routes and processing identity](crawl-routes-identity.md) add distinct context types, bounded run-owned registration and indexed deduplication; [redirect handling](crawl-redirect-handling.md) adds bounded same-origin following and final-URL discovery; [robots and pacing](crawl-robots-pacing.md) add prepared rules and shared per-origin request starts on validated integration; [bounded retries](crawl-retry-handling.md) add opt-in transient GET recovery, delivered in [PR #892](https://github.com/sproates/panackelty/pull/892); [origin scopes](crawl-scope-policy.md) add exact multi-origin allowlists and destination policy selection, reviewed and locally validated for integration; [direct route captures](crawl-route-captures.md) retain bounded immutable configuration on validated integration | First version accepted; release follow-through remains |
| Applications and acceptance | Saved-page examples and pinned reference corpora exercise parser subsets; the live extraction batch connects HTTP to public parsing/querying; a typed catalogue-to-product crawler extracts names and prices; [practical acceptance](crawl-practical-acceptance.md) adds pagination, CSV, exact records and an optional bounded comparison; [real-site acceptance](html-real-site-acceptance.md) checks four production responses from three origins and a discovered next-page fetch on validated integration | First version accepted; release follow-through remains |

[HTML packaging](html-package.md) is delivered on `next` through [PR #874](https://github.com/sproates/panackelty/pull/874).
The [opaque record implementation](opaque-record-implementation.md) supplies
the approved module-private representation prerequisite on validated integration.
The [public handles batch](html-public-handles.md) implements the
[public-value design](html-public-value-design.md), including a complete product
extraction example, on validated integration. The
[identifier batch](html-identifier-implementation.md) completes literal-name
interpolation. The package batch moves the canonical component into `packages/html`,
exports `html/document` and validates installed consumers. Single-page invocation is delivered and sequential linked-page traversal is added
on validated integration; checkout APIs do not imply public-package or complete
crawler acceptance.

[Recovered-page preparation](html-recovered-preparation.md) is delivered through PR #876,
closing the default-budget rejection of larger recovered table fragments.
[Live extraction](html-live-extraction.md) is delivered through PR #877. The [HTTP-worker gate](crawl-http-worker-gate.md) connects typed handlers
to real HTTP under an explicit native grant. The current
[linked-page batch](crawl-frontier-links.md) composes source invocation with a
bounded frontier. [Concurrent groups](crawl-concurrent-groups.md) add overlapping
page execution; [rolling scheduling](crawl-rolling-scheduling.md) adds dynamic
replacement, serial discovery and whole-schedule finalisation. [Typed routes](crawl-routes-identity.md) add distinct listing/detail contexts and
processing identities. Redirects, robots, pacing, retries and origin scopes are
implemented; direct route captures follow on validated integration.
Comparative application evidence is delivered in PR #911 and first-version acceptance is recorded above.
The [package record](html-package.md) retains installed-consumer evidence. Earlier implemented behaviour is documented in the
[component contract](../../../packages/html/src/README.md), including links to its delivery
records. [GI#789](https://github.com/sproates/panackelty/issues/789) remains open.
The [recorded large-foster work-budget breach](html-foster-budget.md) closes on
validated integration: 13,511,606 work units fit the unchanged 16,777,216 allowance.
[Larger public extraction workloads](html-extraction-scale.md) now check 128–1,024 cards with exact records and unchanged defaults. The measured throughput gap is concentrated in parsing/preparation; performance is not accepted. [Direct navigation construction](html-direct-navigation-build.md) removes redundant preparation writes on validated integration. The [performance recovery plan](html-performance-plan.md) now has a [completed three-experiment diagnosis](html-performance-diagnosis.md). It identifies expensive text/value processing and a gap across the complete pipeline; the [first two-hour pipeline batch](html-pipeline-batch.md) is complete with reviewed gains and an eight-workload comparison. The Beautiful Soup target remains missed, so another batch requires an explicit owner decision. Sustained functional crawl acceptance, the supported-conformance audit and comparative usability/correctness are complete through PRs #909–#911. PR #912 supplies the bounded feasibility findings. The owner has accepted this first version with the known performance limitation; further tuning is deferred. Release follow-through remains separate.
