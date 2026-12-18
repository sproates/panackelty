# Optional catalogue comparison

This comparison is separate from Panackelty's implementation and ordinary test
dependencies. The fixture HTTP server and application are Panackelty programs.
Python is used here only to exercise Beautiful Soup and Scrapy against the same
hand-written expected product records.

From the checkout root, create an isolated environment and run:

```sh
make build/vm/http_client
python3 -m venv build/crawl-comparison-python
build/crawl-comparison-python/bin/pip install -r tests/comparisons/crawl-requirements.txt
PANACK_COMPARE_PYTHON="$PWD/build/crawl-comparison-python/bin/python" sh tests/crawl_acceptance.sh
```

The recorded dependency set comes from the comparison environment; install it
only in a disposable virtual environment. Python 3.15 was used for the initial
run. The driver prints the actual library versions for every run.

Beautiful Soup extracts the four saved product pages using each explicit backend:
`html.parser`, `lxml` and `html5lib`. Parser selection matters because these
backends can construct different trees from malformed markup; see the
[Beautiful Soup documentation](https://www.crummy.com/software/BeautifulSoup/bs4/doc/#specifying-the-parser-to-use).
It does not provide a crawler in this comparison.

Scrapy's ordinary `Spider` follows product and pagination links using callbacks,
as described in its [spider documentation](https://docs.scrapy.org/en/latest/topics/spiders.html).
It and saved-v10 Panackelty traverse the same local shop, comparing complete
records, robots exclusion, retry recovery and overlapping requests. Both use four
request slots, 100 ms pacing, three-second request timeouts and up to two retries.
Scrapy's timeout/retry defaults do not provide Panackelty's shared chain deadline
and explicit bounded registry; retry backoff differs. The script therefore reports
wall times as observations, not a throughput ranking or equivalent resource
contracts. It does not claim broad superiority from a four-product fixture.

The normal acceptance gate also checks redirected starts, pagination cycles,
multiline CSV, missing fields, invalid UTF-8 and command usage in source and saved
bytecode. It does not install or invoke Python unless `PANACK_COMPARE_PYTHON` is set.

The fixture deliberately puts hidden template fields before the real product.
In the recorded environment, Beautiful Soup 4.15.0 selects the visible heading
with all three backends; bare Parsel selection includes the hidden one. The
Scrapy adapter explicitly excludes nodes with a template ancestor to implement
the same extraction policy. This adapter difference is part of the comparison,
not a changed expected result.

The recorded html.parser result is a genuine mismatch: an omitted paragraph end
causes the price to include `Delivery extra`. The driver reports three of four
records matching and checks that exact known difference, while retaining the
same four-row oracle for the other implementations. A changed backend result
requires reviewing this classification, not silently updating expected products.
See the [recorded comparison](../../docs/roadmap/records/crawl-practical-comparison.txt).

## Preserved production pages

With the same isolated environment, run:

```sh
build/crawl-comparison-python/bin/python tests/comparisons/html_real_sites.py
```

This makes no network requests. It compares four preserved production responses
against the hand-written real-site TSV using all three Beautiful Soup backends
and Parsel/lxml. See the [acceptance record](../../docs/roadmap/records/html-real-site-acceptance.md)
for the separate native live crawl evidence and its limits.

The optional `html_pipeline.py` comparison uses generated catalogue/long-text
inputs from `tests/html_pipeline_profile.panack` and the four pinned real pages.
For example, compile that profile, run `128 --html` to save a catalogue input,
then run `html_pipeline.py html.parser 128 FILE`. Real-page cases need no FILE.
Each process checks one warm-up and three timed samples. Documents and rows stay
alive through the timestamp in all backends; cleanup is outside latency timing.
`--wrong` must fail the oracle. This is not lifecycle or crawler acceptance.
The frozen workload/decision rules are in the
[pipeline design](../../docs/roadmap/records/html-pipeline-design.md).

## Complete correctness and usability comparison

`sections_bs.py` implements the handbook's full ownership/inert-content policy
with Beautiful Soup, separately from simple field extraction. `sections_compare.py`
checks 30 independent application outcomes against three explicit backends and
Panackelty. Known backend differences are exact classifications, not replacement
oracles. `catalogue_scrapy.py` is a complete spider with an item pipeline and
explicit failure exit policy. `crawl_correctness.py` compares six actual crawl
scenarios, including output observed before a deliberately released failure.

Compile the current native applications once, then run the optional coordinator:

```sh
mkdir -p build/comparative-artifacts
./bin/panack compile --project examples/html/extract_sections/panack.json -o build/comparative-artifacts/sections.bc
./bin/panack compile --project examples/html/crawl_catalogue/panack.json -o build/comparative-artifacts/catalogue.bc
./bin/panack compile --project tests/fixtures/crawl_acceptance/panack.json -o build/comparative-artifacts/server.bc
PANACK_COMPARE_PYTHON="$PWD/build/crawl-comparison-python/bin/python" sh tests/comparisons/acceptance.sh build/comparative-artifacts/sections.bc build/comparative-artifacts/catalogue.bc build/comparative-artifacts/server.bc
```

Use the isolated requirements installation above. Artifacts are explicit inputs:
compile them from the revision under review, not from an unrelated saved build.
The coordinator verifies bytecode and records SHA-256 values, but cannot infer
source freshness from bytecode alone. Its result directory retains library
versions, exact results and wrong-oracle rejection evidence. Python is used only
for external counterparts and comparison; input generation and HTTP serving use
Panackelty. This opt-in comparison is not attached to ordinary CI.

The [assessment](../../docs/roadmap/records/html-comparative-acceptance.md) separates
correctness, authoring effort, matched application policies and unmatched parser
budgets. It does not turn code length into a usability score or rerun timings.
