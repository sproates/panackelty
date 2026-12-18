# Larger public extraction workloads

RM#191 / GI#789, 18 December 2026. This bounded acceptance exercise measures
complete parse, selection and record extraction through the public HTML API.
It complements the pinned real-site cases; generated catalogues make scaling
and exact record expectations reproducible.

## Method

Use 128, 512 and 1,024 product cards, each with a unique identity and link,
a UTF-8 heading containing an entity, and a price. Keep all public parser and
query limits unchanged. Build the input before timing. Time parsing, selecting
cards, scoped queries, text extraction and construction of all four-field rows.
Compare every row, including order, against independently constructed expected
values after timing. A deliberately wrong oracle must fail.

Compile once and measure saved v10 execution. Each process performs one checked
warm-up and three measured extractions. Retain all timings, and report the median
of the three measured samples. Measure whole-process peak RSS separately using
macOS `/usr/bin/time -l`; it includes the VM, generated input, oracle and all four
extractions. It is not retained DOM size or an allocation count. Run sizes in
separate processes and keep compilation outside measurements.

The optional external comparison reads the exact HTML emitted by the Panackelty
fixture generator. Beautiful Soup backends and Parsel must produce identical
ordered records. Time the equivalent parse/query/extract operation with fixture
I/O and oracle construction outside timing. Process RSS includes each runtime's
imports and allocator behaviour. These measurements compare applications, not
identical parser contracts, and do not establish general HTML conformance or
Scrapy scheduling throughput.

## Decision boundary

A default-budget failure, incorrect record or pronounced scaling discontinuity
requires a concrete follow-up. No new arbitrary speed threshold constitutes owner
acceptance. Keep raw evidence and practical differences explicit. Large concurrent
crawl throughput and retention remain a separate measurement; the earlier four-item,
paced catalogue run is not evidence for them.

## Observed results

Measured on an Apple M5 Pro, arm64, macOS 26.5, using the existing native VM in the product checkout at
`da1ec670b2e1cb150763d92fb93d148f71e617d5`. The [raw evidence](html-extraction-scale-results.txt)
contains source/VM/bytecode hashes, dependency versions, every sample and process
RSS. All five implementations returned all expected ordered records at every size.
The deliberate wrong oracle failed for Panackelty and each external backend.

| Cards | Input bytes, excluding final newline | Panackelty total median | Public parse median | Query/extract median | Peak process RSS |
| --- | ---: | ---: | ---: | ---: | ---: |
| 128 | 15,505 | 275.332 ms | 246.309 ms | 29.023 ms | 19,677,184 bytes |
| 512 | 62,737 | 1,105.347 ms | 992.503 ms | 117.694 ms | 32,505,856 bytes |
| 1,024 | 125,785 | 2,279.227 ms | 2,050.111 ms | 229.121 ms | 47,710,208 bytes |

Phase medians are calculated independently, so their sum need not equal the median
total. Public parsing includes preparation of opaque query handles. Document and
row release occur after the final timestamp; the extra phase timestamp remains
inside the total. These are the final phase-timed samples only, not a mixture with
the preliminary harness that released its document inside the timed helper.

| External backend | 128-card median | 512-card median | 1,024-card median | 1,024-card peak process RSS |
| --- | ---: | ---: | ---: | ---: |
| Beautiful Soup / html.parser | 5.196 ms | 19.250 ms | 38.814 ms | 44,400,640 bytes |
| Beautiful Soup / lxml | 4.260 ms | 17.930 ms | 33.467 ms | 43,204,608 bytes |
| Beautiful Soup / html5lib | 10.183 ms | 40.444 ms | 81.342 ms | 44,384,256 bytes |
| Parsel / lxml | 2.150 ms | 7.021 ms | 13.691 ms | 36,601,856 bytes |

Python runs `gc.collect()` before each sample, outside timing, and leaves automatic
GC enabled during extraction. This excludes cyclic-tree reclamation between samples;
it is not a sustained end-to-end service throughput measurement. RSS includes
imports, allocator high-water marks and warm-up; it is not a retained-memory or
leak test. One process per size and three measured samples support a bounded
observation, not confidence intervals or a statistical regression claim.

The 8× increase in records costs about 8.28× in Panackelty's measured median.
There is no observed default-budget breach or sudden scaling discontinuity in this
range. However, the absolute throughput gap is substantial, including against
html5lib. Approximately 90% of the 1,024-card time is in public parsing/preparation.
That is the next bounded optimisation target, before extending concurrent crawl
scale acceptance. This batch does **not** accept performance or claim superiority
over Beautiful Soup or Scrapy. It does not change parser or crawler behaviour.

## Reproduce

From the repository root, `sh tests/html_extraction_scale.sh` compiles and verifies
saved v10, checks all three sizes and rejects a deliberately wrong oracle. It is
an opt-in acceptance profile, not a wall-clock gate in normal CI.

For the recorded comparison, use an ignored task directory and compile once:

```sh
mkdir -p build/html-scale-work/cache
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
export PANACKELTY_COMPILE_CACHE_DIR="$PWD/build/html-scale-work/cache"
./bin/panack compile tests/html_extraction_profile.panack -o build/html-scale-work/extract.bc
./panack-vm check build/html-scale-work/extract.bc
python3 -m venv build/html-scale-work/comparison-env
build/html-scale-work/comparison-env/bin/pip install -r tests/comparisons/crawl-requirements.txt
for count in 128 512 1024; do
  /usr/bin/time -l ./panack-vm run build/html-scale-work/extract.bc check "$count"
  ./panack-vm run build/html-scale-work/extract.bc html "$count" > "build/html-scale-work/$count.html"
  for backend in html.parser lxml html5lib parsel/lxml; do
    /usr/bin/time -l build/html-scale-work/comparison-env/bin/python \
      tests/comparisons/html_extraction_scale.py "$backend" "$count" "build/html-scale-work/$count.html"
  done
done
```

`time -l` is the macOS RSS command; its maximum resident set size is bytes.
The generator adds one trailing newline, removed by the Python adapter before
parsing so both receive identical text. For source execution use
`./bin/panack run tests/html_extraction_profile.panack check 128`.
Append `--wrong` to either implementation's check invocation to exercise the
negative oracle. External dependencies are optional comparison tools, never a
replacement for the Panackelty fixture generator or a normal CI dependency.

## Validation and publication

Validation is scoped to the new profile, exact records and negative controls;
unchanged parser/crawler semantics retain their existing acceptance evidence.
The record is an intermediate RM#191 / GI#789 result, not programme completion.
No website or released API changes are made. Public release/reference publication,
wider parser conformance and larger concurrent crawling acceptance remain open.

Focused checks passed: source execution at 128 cards; verified saved-v10 execution
at all three sizes; the saved wrong-oracle case; all three sizes and negative
controls for each external backend; the complete opt-in launcher; informational
documentation/local links and fixture inventory. Independent review approved the
measurement slice, with timing-boundary and GC qualifications incorporated.
No full compiler or crawler suite was repeated for this test/evidence-only change.
