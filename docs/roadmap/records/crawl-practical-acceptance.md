# Practical catalogue acceptance

The [functional-completion batch](html-functional-completion.md) adds JSON Lines
through a reusable stdlib encoder and detailed page/scheduler failure reports.
The gaps recorded below describe the earlier acceptance baseline.

RM#191 / GI#789, 18 December 2026. This bounded application batch adds pagination
and CSV export to the existing catalogue crawler. Delivery takes effect on
validated integration into `next`. It supplies practical evidence, not completion
of the broader conformance or comparative acceptance programme.

The catalogue route discovers both product and next-page links. The serial sink
submits each to its typed route, using the existing per-category identity and
128-request registry bound. The shared scheduler still uses four slots and the
existing robots, pacing, retry and redirect policies. Pagination cycles and
repeated links are deduplicated. Redirected starts retain their original request
identity: a later link to the final listing URL may therefore admit one additional
listing request, then normal deduplication terminates the cycle.

CSV export writes a header and quoted category/name/price fields to stdout;
summary and failures go to stderr. Quote doubling and multiline values are
checked. Earlier records remain written after failure, and exit status determines
whether the export completed. The default human-readable format is retained.

## Independent application fixture

The local Panackelty HTTP server serves checked-in HTML and records actual retry,
denied-path and concurrent-request observations. Hand-written expected CSV is
independent of all implementations. Four products exercise entities, nested text,
Unicode, omitted end tags, fostered content and inert template contents. Two
listing pages contain duplicates, a cycle and an excluded origin. A product
redirect and one transient 503 exercise existing transport policy. The fixture
requires concurrent requests to overlap and verifies that the robots-denied URL
is never fetched. Separate pages exercise missing fields and invalid UTF-8.

Focused source and verified saved-v10 execution compare exact product rows,
summary accounting, newline-preserving CSV, failures and usage. No compiler, VM,
parser or crawler-library implementation changes are needed. Existing native
scheduler and parser unit evidence is reused; this batch does not justify another
whole-project validation run.

## Comparison scope

The optional [comparison](../../../tests/comparisons/README.md) uses an isolated
Python environment solely for Beautiful Soup and Scrapy. Beautiful Soup performs
saved-page extraction with explicit html.parser, lxml and html5lib backends;
Scrapy and Panackelty perform the complete crawl. All compare against the same
expected records. Actual versions and results are recorded after execution.

Four slots, 100 ms pacing and retry counts are aligned. Different timeout,
backoff and resource-bound contracts remain explicit, so end-to-end wall time is
not treated as a fair throughput ranking. This small fixture cannot establish
broad superiority, real-site compatibility or large-workload memory/scaling
acceptance. Those remain follow-up work.

## Gaps exposed

`stdlib/json` currently parses but does not encode JSON. CSV provides useful
structured export for this application without adding a second JSON encoder or
expanding acceptance work into a standard-library project. JSON export remains
an explicit ergonomics opportunity, not a completed capability.

The review strengthened two checks. Template decoys now precede visible product
fields. A partial-export fixture withholds the failing discovery until the test
observes the exact valid row in stdout, proving preservation without inferring
sink acknowledgement from a response or a sleep.

An extraction difference is recorded explicitly: on the preceding-template
fixture, Beautiful Soup 4.15.0 selects the visible `h1` with all three tested
backends. Parsel's bare `h1` selection includes the hidden template descendant.
The Scrapy adapter therefore needs an explicit template-ancestor exclusion to
implement the same visible-product rule. Expected product records stay unchanged.
This observation is specific to the recorded versions and fixture.

## Recorded outcome

The [comparison transcript](crawl-practical-comparison.txt) records the versions
and observed results on macOS arm64 with Python 3.15.2. Panackelty source and
verified saved-v10 acceptance passed, including both review corrections.
Beautiful Soup/lxml and Beautiful Soup/html5lib returned all four exact records.
Beautiful Soup/html.parser returned three: its omitted-paragraph-end recovery
included `Delivery extra` in the milk price. The comparison keeps that mismatch
visible and verifies its exact observed shape; it is not counted as a pass.
Scrapy/lxml returned all four after its explicit template exclusion.

Panackelty and Scrapy both passed the fixture's retry, robots and request-overlap
observations. Single-run wall times were 1.142 and 1.108 seconds respectively.
Those observations include different startup, pacing and retry costs and do not
establish a speed advantage. No performance claim is made for the CSV/pagination
changes, and larger-workload memory and throughput acceptance remain open.

Independent review found no implementation blocker. Its two evidence gaps were
corrected and re-reviewed. Fixture inventory, source-coverage manifest and
informational documentation checks pass. Normal CI has no Python comparison
dependency; external comparisons run only when explicitly selected.

One application-level follow-up remains: the example's terminal error says the
crawl was incomplete without printing the individual page failure reasons already
available through the report API. The nonzero status and preserved partial output
are tested; richer user-facing diagnostics remain an ergonomics opportunity.
