# Bounded HTML performance diagnosis

RM#191 / GI#789. Started 18 December 2026 at 10:30:17 CET under the
[recovery plan](html-performance-plan.md). Production code stays unchanged.
The product baseline is `247bd77aea2e45dcefb66b2db2d2d017c5c75378`; subsequent
commits only record the plan and the agreed Beautiful Soup comparability goal.

## Findings and decision

All three experiments are complete. The leading cost is fine-grained text/token
processing with very high Value wrapper allocation volume. The same pattern appears on an
independent real page. This is sufficient to stop diagnosis; it is not evidence
that an allocator rewrite alone would solve the problem.

No production source changed. All measured extraction oracles passed, and the
deliberately wrong real-page oracle failed. No confirmation repeats were needed.
The [reproduction archive](html-performance-diagnosis-archive.md) contains the
diagnostic sources, allocation patch, build rules, identities and raw samples.

### Complete public extraction

Medians exclude each process's checked warm-up. Panackelty cohorts contain six
measured samples from two processes. These are local observations, not acceptance
thresholds or claims about every page.

| Workload / ordinary VM | Public parse, including preparation | Query/extract | Complete median | Complete range |
| --- | ---: | ---: | ---: | ---: |
| E1: 1,024 cards | 1,935.1 ms | 240.0 ms | 2,173.7 ms | 2,100.3–2,269.0 ms |
| E2: original 1,024 cards | 1,934.5 ms | 231.7 ms | 2,181.3 ms | 2,084.3–2,289.2 ms |
| E2: 128 longer-text cards, same bytes | 1,660.0 ms | 28.6 ms | 1,688.6 ms | 1,664.5–1,777.3 ms |
| E3: W3C URI page | 250.6 ms | 1.091 ms | 251.7 ms | 247.6–344.5 ms |

Column medians need not add to the complete median. E1's observer median was
2,113.0 ms, about 2.8% below its ordinary counterpart, with overlapping ranges.
Build layout and noise therefore prevent a precise overhead correction. The two
observer runs agreed on the leading regions; use their ranking, not instrumented
absolute times, for the decision. The allocation-counting build has additional
overhead and is also excluded from ordinary performance results.

### What consumes the time

E1 attributes about 72% of raw parsing to `scan_token`, including about 38% in
`text_part`. Input diagnostics account for about 8%; reference decoding about 9%.
These inclusive timings overlap and must not be added. On the fixed-byte E2
contrast, parser node-allocation calls fall from 7,175 to 903 per parse, while
`text_part` rises to about 84% of raw parsing. Successful Value wrapper
allocations during raw parsing increase from an average 7.37 million to 9.70 million per parse.
Navigation becomes much cheaper, but long ordinary text remains expensive.

The source explains a plausible mechanism: `text_part` processes ordinary text
one character at a time and repeatedly calls `append_text`, rebuilding piece-slot
state. Each operation can create scalar, string, array, record and Result values.
The `distance` helper also takes an exact-rational arithmetic detour. This is a
candidate for batching/removing work, not proof of that helper's individual CPU
cost. `name_part` already has run-oriented fast paths; applying generic advice
without checking existing code would duplicate work.

E3 confirms the pattern on 18,910 bytes of prose: token scanning is about 91% of
raw parsing and `text_part` about 76% in both counted runs. There are 404 parser
node-allocation calls and approximately 1.40 million Value wrapper allocations
during each raw parse. Input diagnostics are about 7%. Entity-table setup is negligible.

Counts include successful scalar and packed named-value allocation paths, gated
to the raw parser. They exclude fixture generation and public query preparation.
The counters do not distinguish transient wrappers from retained output. They
are not all allocator calls, allocated bytes, retained memory or CPU shares.
Whole-process native samples corroborate allocation/release activity, but include
setup and extraction and cannot partition raw parser CPU. The fixed-byte contrast
also changes markup, entity and non-ASCII density; it is not a one-variable proof
that allocations alone cause the slowdown. These limitations narrow the causal
claim without overturning the repeated text-processing signal.

### External comparison and attainable benefit

The W3C page's independently checked title, heading and link match for every
backend. Each external cohort contains six measured samples and one warm-up.

| E3 complete extraction | Median, rounded |
| --- | ---: |
| Panackelty | 251.7 ms |
| Beautiful Soup / html.parser | 1.19 ms |
| Beautiful Soup / lxml | 0.78 ms |
| Beautiful Soup / html5lib | 2.25 ms |
| Parsel / lxml | 0.12 ms |

This establishes a substantial gap on more than the synthetic catalogue. It is
not a strict lifecycle comparison: Python drops the local document before its
timestamp, lxml may reclaim immediately, Beautiful Soup cycles can survive until
the explicit collection before the next sample, and Panackelty stamps before
releasing its current document. Input loading/decoding is outside timing. The
later pipeline harness review also established that loop locals can survive into
the next sample and be released on overwrite. Historical figures therefore do not
guarantee exclusion of prior-document cleanup. The
snapshot has no CR bytes, so Python newline handling does not alter it. These
differences must be resolved in acceptance, not concealed by precise speed ratios.

Even eliminating all raw parsing would leave roughly 0.35 seconds of preparation
and 0.23 seconds of extraction on the catalogue, versus the earlier Beautiful Soup
complete results of 33–81 ms. On E3, measured preparation alone is roughly
14–16 ms per parse, before approximately 1 ms of query work, versus Beautiful Soup
complete results of 0.78–2.25 ms. These are optimistic thought-experiment floors
from separate/instrumented observations, not a prediction or an additive
decomposition of the final median. Using the catalogue phase estimates, raw parsing represents roughly 73% of the
complete pipeline: even perfect removal leaves about 27%, or 0.58 seconds.
`text_part` represents roughly 27% of that complete pipeline, so perfect removal
of this helper alone would still leave about 1.6 seconds. These rounded fractions
carry the same cross-observation and instrumentation caveats. A parser-helper-only batch cannot credibly deliver the goal.

### Ranked recommendation for Phase 2

1. Prefer a coherent library pipeline batch: batch ordinary text runs and value
   construction, remove avoidable arithmetic/conversion work, and include bulk
   navigation preparation and repeated selector compilation in the design scope.
   The diagnosis supports the text priority; preparation/query improvements still
   need specific source-level mechanisms before promising a numerical result.
   Preserve diagnostics, charged work, cancellation and isolation throughout.
2. If that design cannot plausibly reach the chosen complete-extraction target,
   propose a separately bounded shared-runtime investigation with another consumer
   as a control. The parser exposes expensive use of the existing value model;
   these experiments do not establish a general VM regression or justify a rewrite.
3. If neither route fits the effort allowance, choose a different architecture,
   narrower release scope or deferral explicitly. Do not continue isolated small
   fixes merely because each improves a local number.

This report does not authorise another diagnostic experiment or production batch.
The next deliverable is the Phase 2 decision: a concrete pipeline design and effort
estimate, numerical complete-extraction and memory targets, and frozen standalone
and crawler measurement contracts. Comparability with Beautiful Soup remains the
agreed goal; choosing only its slowest backend as the pass criterion would require
an explicit owner decision. All backends remain separately visible. The current
evidence cannot honestly promise a few local edits will close this gap.

## Experiment ledger

### E1: attribute parser cost and calibrate observation

Declared before execution. Maximum 45 active minutes, including instrumentation.
Use the existing test-only VM frame observer hook, selecting raw parse, token
scan, input diagnostics, tag/text/reference decoding, allocation and preparation
functions. Accumulate inclusive timings in memory and emit a summary at process
exit; no per-call I/O. Nested timings must not be added as independent totals.
Compare the same saved 1,024-card public extraction bytecode under ordinary and
observer VMs in ABBA order: four processes, each with the existing checked warm-up
and three checked samples. One smoke invocation at 128 cards is allowed to verify
instrumentation labels/output. One ABBA confirmation is allowed only if overhead
or phase ranking is unclear. Each execution has a 60-second process deadline;
compilation has a 180-second deadline. No new production profiler is introduced.

Prediction: measured token/input work versus tree/preparation work will identify
the dominant region. If observation changes timing or ranking too much to support
attribution, report that limit and consume this experiment rather than silently
switching to a different profiling project. No resource work counter is treated
as a CPU sample.

E2 and E3 are reserved for one controlled contrast and one independent-workload
cross-check, respectively. Their fixed variants and execution allowances will be
recorded after E1 selects the leading explanation, before those runs begin.

### E1 checkpoint

The two observer runs agree on the ranking: scan_token is about 72% of raw parse;
text_part about 38%, input_until about 8%, and reference scan about 9%. These are
nested inclusive observations, including warm-up, not additive CPU categories.
The observer timings overlap the ordinary-run range and show no positive overhead
large enough to reverse this ranking; absolute differences remain measurement/build
layout uncertainty. Final frame cleanup is excluded from a function's own timer
and included in its caller. Parser allocate is not a native allocator measurement.

### E2: fixed bytes, fewer nodes and longer ordinary text

Declared before execution. Maximum 35 active minutes. Compare the original 1,024-card
fixture with 128 cards whose headings have 861 extra ASCII x characters each, plus
one additional x for the first 72 cards. Both documents have 125,785 UTF-8 bytes;
the decoded rows have independent exact expectations, and the contrasting program
asserts the input byte count. This redistributes fixed input bytes from markup and
many nodes into long ordinary text runs. It does not isolate every syntax difference;
its purpose is to distinguish node volume from character reconstruction cost.

Prediction: if per-character text reconstruction is a dominant cost, the fewer-node
fixture will retain or increase raw-parse time despite much cheaper navigation.
Count successful native Value wrapper allocations by kind only while parse_input
is active, in a disposable diagnostic value.c/observer build. Counts are object
allocations, not all malloc calls, retained bytes or proof of their CPU share.
Production value.c remains untouched. Native call-stack sampling in the two counted
runs may corroborate allocation cost; sampling timings are not acceptance results.

Fixed runs: four ordinary processes in original/long-text/long-text/original order,
each with one checked warm-up and three measured samples; one counted observer
process per variant. At most one four-process confirmation if the decision is
unclear. 60-second execution and 180-second compile deadlines. No new optimisation
candidate is implemented or timed.

### E2 checkpoint

The two sources have exactly 125,785 bytes. Long text leaves raw parsing expensive
although its node allocation calls fall about 8x. The selected text_part region
rises to about 84% of raw parse in the long-text counted run. Counts include both
allocate_value and packed allocate_named wrappers, following review correction
before execution. The count is gated to parse_input, not fixture/oracle generation.
Native stack samples cover whole processes, including setup/extraction; they only
corroborate allocation/release activity and cannot assign its raw-parse CPU share.
Node, entity and non-ASCII densities change together in this coarse contrast.

### E3: independent pinned page and external context

Declared before execution. Maximum 30 active minutes. Use the unchanged W3C URI
snapshot, 18,910 bytes, with its previously hand-checked title, heading and link.
Time public parse plus extraction of those three fields, read/decode outside timing,
assert the complete row after timing. Four processes in ordinary/count/count/ordinary
order, one warm-up and three measured samples each. One ordinary wrong-oracle run
must fail. The counted observer is unchanged from E2. 60-second execution and
180-second compile deadlines; at most one four-process confirmation if unclear.

Prediction: text/value reconstruction and high transient Value volume will also
appear on this unrelated prose page. If not, narrow the conclusion to the synthetic
catalogue and do not recommend a general runtime change from it alone.

For interpretation and a Phase 2 target proposal, run one isolated external process
per Beautiful Soup backend (html.parser/lxml/html5lib) and Parsel on the same pinned
bytes and three-field oracle. Each has one warm-up and six measured samples, with
file I/O/oracle construction outside timing. Preserve/disclose existing Python
cyclic-GC handling; this is a matched extraction comparison, not sustained lifecycle
acceptance. No external-site requests, no broad matrix or new implementation trial.

## Review and validation

Independent review checked the sample arithmetic, both allocation paths, timer
boundaries, coarse-contrast confounders and lifecycle comparison limits. Corrections
clarify that allocation counts include retained output and preserve the exact build
and run procedure. No further experiments were requested. Informational docs and
local links pass; production parser/compiler/VM sources match the frozen baseline.

Diagnosis and report preparation used 20 minutes of the two-hour allowance,
including instrumentation, local checks and review. Three of three experiment slots
are consumed; no implementation batch has started. Integration waits are separate.
