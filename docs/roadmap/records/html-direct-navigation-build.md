# Direct construction of prepared navigation

RM#191 / GI#789, 18 December 2026. The larger extraction workload exposed a
substantial throughput gap. This batch removes one measured preparation cost;
it does not accept overall performance or claim that the gap is closed.

## Evidence and change

Separating raw parsing from navigation preparation on the unchanged 1,024-card
fixture placed about 1.5 seconds in parsing and 0.5 seconds in preparation. A
printable-ASCII diagnostic-scan experiment did not produce a clear improvement
and was removed. The parser and its diagnostic behaviour remain unchanged.

Preparation appended a detached navigation slot for each attached node, then immediately
rewrote that slot with its parent and previous sibling. It now reads the already
validated canonical parent and appends the complete child links directly. The
existing previous-sibling and parent updates remain. Document/fragment roots and
template-content roots still receive detached slots.

Canonical parent-before-child validation makes the earlier parent read safe.
The change removes one persistent slot rewrite and its redundant validation read
per attached node. All remaining reads, writes and appends retain their work and
storage checks; no configured limits are increased. Charged preparation work on
the diagnostic fixture falls from 13,757,152 to 10,008,786 units. Raw parse work
remains 1,541,584 units and the arena remains 7,176 nodes.

## Validation scope

The product diff is confined to preparation, so validation targets public handles,
recovered/reordered trees, template isolation, navigation and exact budgets.
An independent sibling oracle checks every parent/first/last/previous/next field
across 32-slot and 1,024-slot growth. Existing recovered-tree tests check exact and
one-short budgets, insufficient storage, large fostered pages, template fragments
and deep canonicalisation. Public extraction checks every ordered record on the
128–1,024-card workload; pinned real-site checks exercise four production pages.

No tokenizer, tree-construction, VM or compiler implementation changes are retained.
Their unrelated suites are not repeated. Source and verified saved-v10 execution
remain part of the affected checks. Independent review checks the implementation,
evidence and limitations before integration.

## Remaining work and publication

Raw parsing remains the larger cost. The next investigation should isolate its
major operations before proposing further changes; the rejected ASCII experiment
is a reason to measure rather than assume that a plausible fast path helps.
Larger concurrent crawl scaling, wider conformance and public release/reference
publication remain open. There is no released API or website change in this batch.

## Paired extraction method

The comparison uses the unchanged `tests/html_extraction_profile.panack` workload
and oracle from PR #900. The baseline HTML sources are a task-local snapshot of
`76cc561432ae428879da50d71ec9661ce0d05c62`; the candidate changes only navigation
construction. Both are compiled before measurement and use the same native VM.
For each size, run baseline/candidate/candidate/baseline serially after other
validation finishes. Each process checks one warm-up and three measured extractions,
giving six measured samples per implementation/size. Report medians, not the fastest
run. Capture whole-process peak RSS separately with macOS `time -l` (bytes).

Each timed extraction includes public parse/preparation, selectors and four-field
row construction. Fixture generation, expected-row construction, comparison and
final document release are outside the timed region. Every result is checked.
The external Python measurements from PR #900 are not rerun or treated as a new
comparison here; the implementation remains substantially slower on that workload.

Reproduction from the repository root, with the candidate checkout selected:

```sh
mkdir -p build/html-parse-cost/cache
cp -R packages/html/src build/html-parse-cost/baseline-html
git show 76cc561432ae428879da50d71ec9661ce0d05c62:packages/html/src/query.panack > build/html-parse-cost/baseline-html/query.panack
sed 's@import project/packages/html/src/html as html@import "baseline-html/html.panack" as html@' tests/html_extraction_profile.panack > build/html-parse-cost/baseline-extraction.panack
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
export PANACKELTY_COMPILE_CACHE_DIR="$PWD/build/html-parse-cost/cache"
./bin/panack compile build/html-parse-cost/baseline-extraction.panack -o build/html-parse-cost/baseline-extraction.bc
./bin/panack compile tests/html_extraction_profile.panack -o build/html-parse-cost/candidate-extraction.bc
for count in 128 512 1024; do
  for version in baseline candidate candidate baseline; do
    /usr/bin/time -l ./panack-vm run "build/html-parse-cost/$version-extraction.bc" check "$count"
  done
done
```

Use a fresh task directory. The snapshot procedure is valid for this revision,
where `query.panack` is the only changed HTML source. For later comparisons, obtain
all baseline HTML sources from the stated revision rather than copying newer files.

## Measured result

On the same Apple M5 Pro, arm64, macOS 26.5, the final paired measurements were:

| Cards | Baseline complete extraction median | Candidate median | Observed reduction |
| --- | ---: | ---: | ---: |
| 128 | 260.268 ms | 257.807 ms | 0.9% |
| 512 | 1,139.346 ms | 1,093.653 ms | 4.0% |
| 1,024 | 2,364.013 ms | 2,224.843 ms | 5.9% |

The [raw evidence](html-direct-navigation-results.txt) includes every sample,
process RSS, phase probes and hashes. The 128-card difference is too small to
claim a reliable practical gain from this short run. At 1,024 cards the separate
preparation probe falls from a roughly 0.50-second baseline to 0.37 seconds,
consistent with the removed operations. The complete extraction gain is much
smaller because raw parsing remains dominant. No confidence interval or universal
speedup is claimed from these six measured samples per version/size.

Peak process RSS at 1,024 cards was 47,185,920–47,415,296 bytes for baseline and
47,071,232–47,185,920 for candidate. These are effectively similar in this bounded
sample; there is no claimed memory improvement or leak acceptance. The baseline
and candidate snapshots differed only in `query.panack`. The common workload and
native VM are unchanged. Default-budget success and exact records are retained.

The phase probe used the same generated 1,024-card input, timed `parser.parse`
with `html.options()`, then `query.prepare` with its default query options except
`work: html.options().work`. It retained each result outside its phase timestamp
and reported node and work counts. This diagnostic uses a separate preparation
allowance; the complete public extraction acceptance above uses the original
shared budget. Phase probes locate costs and do not replace public API acceptance.

Validation completed: six recovered-preparation, 17 public-handle and 19 query
checks in source and verified saved v10; four pinned real sites and their negative
oracle in source/saved; all paired extraction records and the candidate wrong-oracle
control; documentation/local links, fixture inventory and coverage-manifest tests.
The coverage aggregate's expected count changes from 556 to 557 for the new case;
the complete aggregate was not rerun. Independent review found no implementation
or budget defect. This is an intermediate performance improvement, not completion
of RM#191 / GI#789.
