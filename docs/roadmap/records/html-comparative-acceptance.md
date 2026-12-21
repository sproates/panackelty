# Comparative correctness and usability

RM#191 / GI#789, 18 December 2026. This batch compares complete extraction and
crawl tasks with Beautiful Soup and Scrapy. It closes a functional evidence gap;
it does not resume speed tuning or claim that Panackelty is generally better.

## Tasks and comparison rules

Use the existing independently specified handbook JSON Lines, catalogue product
records and preserved real-site TSV. Never replace these expected records with
another parser's output. Record exact, reviewed backend differences separately;
a new difference or a changed known difference fails the comparison.

1. **Nested handbook:** 30 application outcomes: 12 successful inputs and 18
   failures. These exercise parent/child ownership, preorder, whitespace, Unicode,
   inert/foreign exclusions, ignored root ancestry, missing/ambiguous fields,
   ruby annotation text, invalid UTF-8 and section/level/field/output bounds. Beautiful Soup runs with
   explicit `html.parser`, `lxml` and `html5lib` backends.
2. **Preserved real pages:** rerun the four existing saved-response extractions
   with all three Beautiful Soup backends and Parsel/lxml. Retain Panackelty's
   already validated exact-output evidence for the unchanged parser baseline.
   This is offline extraction, not live Scrapy crawling or whole-tree equivalence.
3. **Complete catalogue crawl:** run Panackelty and an actual Scrapy spider against
   the same local Panackelty HTTP fixture. Compare direct and redirected starts,
   newline output, missing product fields, invalid UTF-8 and a causally gated
   partial failure. Check records, exit status, diagnostic reason, retry/robots
   observations and Scrapy item/closure statistics.

The partial-failure controller waits for the expected first JSON record before
releasing the fixture's later failure. Both clients must keep that record, report
the failure and exit 1. A callback exception alone is not a passing outcome.
Wrong-record controls prove that changed expected records fail the comparison.
The optional external environment remains separate from ordinary test dependencies.

## Results

The independently specified expected records are unchanged.

| Task | Panackelty | Beautiful Soup/html.parser | Beautiful Soup/lxml | Beautiful Soup/html5lib | Scrapy or Parsel |
| --- | --- | --- | --- | --- | --- |
| Handbook application | 30 exact outcomes | 29 exact; one classified recovery difference | 30 exact | 30 exact | Not run |
| Four preserved responses | Existing four exact records retained | Four exact | Four exact | Four exact | Parsel/lxml: four exact; no crawler claim |
| Six catalogue scenarios | Six exact output/failure outcomes | Not a crawler in this comparison | Not a crawler in this comparison | Not a crawler in this comparison | Scrapy/lxml: six exact output/failure outcomes |

The handbook's recovered input omits paragraph end tags. `html.parser` nests the
second paragraph inside the first. Under the same application policy, that is a
nested field and is rejected. Panackelty, lxml and html5lib recover two paragraphs
and produce the expected record. The known difference is asserted as the exact
observed application error, while the independent two-paragraph oracle remains.
This is evidence for one recovery case, not a general parser ranking.

The earlier four-product extraction comparison also records an `html.parser`
omitted-end difference: the price includes following delivery text. That result
is historical evidence, not a new run or an extra pass in this matrix. Backend
choice matters, as the [Beautiful Soup parser guidance](https://www.crummy.com/software/BeautifulSoup/bs4/doc/#differences-between-parsers)
explains.

## What it is like to write the applications

For ordinary field extraction, Beautiful Soup is terser. `select_one()` followed
by `get_text()` expresses the successful path directly. In Panackelty, selection
can fail or return no match, and text extraction can fail its budget; the example
handles those cases explicitly. That makes failure visible in the types but
requires more code. This comparison is an engineering assessment of the supplied
programmes, not a user study or a line-count score.

For the full handbook policy, both implementations need explicit ownership-aware
traversal. Selecting every descendant paragraph would incorrectly assign child
prose to its parent. Both complete implementations use stacks, exclude inert and
foreign subtrees, check heading cardinality and preserve ancestor paths. Beautiful
Soup's tag/string objects make node inspection shorter; Panackelty needs typed
node/element distinctions and explicit fallible traversal. No missing public
Panackelty primitive prevented the task. The
[Beautiful Soup counterpart](../../../tests/comparisons/sections_bs.py) and
[Panackelty application](../../../examples/html/extract_sections/src/main.panack)
remain available for direct inspection.

Scrapy's callbacks yield requests and items, and its item pipeline writes JSON
Lines. This is a compact way to connect discovery, fetching and output, consistent
with its [spider model](https://docs.scrapy.org/en/latest/topics/spiders.html).
Panackelty's catalogue uses typed routes, explicit discovery/product events and a
shared acknowledged sink. Registry admission, duplicates and schedule reports
are more visible, but the author writes more coordination code. Its explicit
limits and delivery/finalisation outcomes are useful capabilities, not evidence
that the shorter Scrapy application is deficient.

Both applications need a deliberate policy for missing fields, UTF-8 and partial
output. The Scrapy counterpart adds strict UTF-8 checking, excludes template
ancestors from product fields and uses `CloseSpider(..., error=True)` plus an
explicit exit status in its embedded `CrawlerProcess` wrapper. Scrapy's command
line already supports the error flag; this wrapper should not be mistaken for a
limitation of its CLI. See the [exception contract](https://docs.scrapy.org/en/latest/topics/exceptions.html).
Panackelty decodes bytes explicitly, returns typed errors and reports incomplete
schedules. Both preserve a record already written before the later failure.

## Where the contracts differ

- Beautiful Soup's backend builds its tree before our application validates it.
  The counterpart matches the application byte/count/field/output limits, but
  does not reproduce Panackelty's parser node/depth/work budgets. Matching
  application results is not resource-safety equivalence.
- JSON is compared as ordered records and exact field values. Different legal
  escaping choices are not semantic differences; they can affect encoded-byte
  limits on inputs beyond the selected boundary fixtures.
- Both crawlers use four slots, 100 ms pacing, three-second request timeouts,
  up to two retries, robots handling and eight redirect hops. Scrapy does not
  thereby acquire Panackelty's shared redirect/retry deadline, processing identity
  or bounded registry. Backoff, deduplication and shutdown semantics differ.
  Its discovered-link origin filter does not constrain redirect middleware;
  Panackelty's `InScope` redirect policy does. The selected redirects are local,
  so these results do not establish equal redirect-origin enforcement.
- The Scrapy counterpart uses lxml/XPath to filter template ancestors. Panackelty
  supplies inert traversal and a deliberately smaller CSS selector grammar.
  Broader selectors, mutable trees and the mature Scrapy ecosystem remain reasons
  users might choose the Python tools. No new feature is selected by this record.
- No JavaScript execution, legacy-encoding comparison, production-scale soak or
  general website compatibility claim follows from these fixtures.

## Reproduction and evidence

Use the pinned external environment and the commands in the
[comparison guide](../../../tests/comparisons/README.md#complete-correctness-and-usability-comparison).
The optional coordinator takes three explicitly compiled native artifacts,
verifies their bytecode, records their hashes and runs the same existing
Panackelty input generator and HTTP fixture. It never installs dependencies or
uses Python as a replacement server or product tool.

Current Panackelty artifacts were freshly compiled from the PR #910 baseline
`c5b6260d`; no product sources changed in this batch. Native source/saved application
acceptance from PRs #907/#908/#910 is retained. The parser/preparation implementation
has not changed since `14b9f0dc` (PR #906), whose complete real-page exact-output
checks supply the retained native evidence. External results are rerun with the
recorded dependency versions rather than inferred from that earlier record.

## Functional checkpoint and performance decision

On reviewed, validated integration, all five functional-completion rows have
bounded evidence. The demonstrated tasks are usable and comparable in outputs
and failure behaviour. Panackelty is more explicit and often more verbose; this
record does not establish overall ergonomic superiority.

Performance is still unaccepted. The last validated 1,024-card complete-extraction
median was 1,599.238 ms, versus 34.919 ms for Beautiful Soup/lxml, about 45.8 times
slower, against the recorded target of at most twice. Those are historical
[matched-workload measurements](html-pipeline-batch.md), not timings from this
correctness batch. This gap prevents a broad claim of competitive performance.

Any renewed optimisation needs an owner-selected batch. A bounded next proposal
would allow one hour to inspect the dominant parse/preparation path on the fixed
1,024-card workload, stopping with one evidenced intervention or an explicit
no-go. It would not authorise another benchmark matrix, compiler rewrite or
production change. Implementation would need its own agreed hypothesis and
budget. Alternatively, prepare the release with the measured performance limits
clearly documented. Neither route nor release publication was selected by this
comparative batch. The owner subsequently authorised the one-hour
[feasibility pass](html-performance-feasibility.md); its findings supersede the
unselected proposal without authorising production implementation.

## Validation and independent review

[Saved results and artifact identities](html-comparative-results.txt) record the
final 30-outcome CLI matrix, four-page external comparisons and six crawl scenarios
per client. Every expected extraction failure exits 1 with no stdout. The changed
handbook oracle is rejected by all four implementations; the changed crawl oracle
is rejected by both clients. Both drivers exit 1 for those deliberate mutations.
The complete optional coordinator passes with the 53 pinned dependencies unchanged.

Independent review found that the Beautiful Soup counterpart's exact string-type
check omitted ruby annotation text subclasses. It now excludes explicit non-text
classes instead; an independently written ruby input/output fixture passes every
backend and is also registered in the ordinary Panackelty handbook gate. Review
also required the explicit redirect-origin caveat and corrected a documentation
link. All findings are addressed, and the reviewed final evidence is approved.

Documentation/local links, shell syntax and 15 coverage manifest/policy integrity
checks pass. No parser/crawler/compiler/runtime source changed. Fresh saved native
artifacts were used for this comparison; existing source/saved product evidence
was retained instead of repeating unrelated suites. No timings or new optimisation
experiments were run. Integration still requires the normal hosted checks.
