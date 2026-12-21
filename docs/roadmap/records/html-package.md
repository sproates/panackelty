# HTML package and installed consumers

17 December 2026. RM#191 / GI#789. Delivered on `next` through [PR #874](https://github.com/sproates/panackelty/pull/874).

Applications consume `panackelty.html` through a local manifest dependency named
`html` and `import html/document as html`. The only export is the public facade;
parser, query and storage modules stay internal. Opaque values keep the same
representation and lifecycle contracts.

The canonical source tree moves from `src/html` to `packages/html/src`. Relative
imports stay unchanged. Native installations include the package, licence,
README and a copy of the canonical API reference. Development archives also
contain the product-extraction and dynamic-ID example projects with local locks.
Published alpha.16 lacks this implementation; use a matching development
compiler. This batch does not publish a release or activate a development build
as the stable local installation.

## Acceptance

The archive smoke suite runs the installed examples from an unrelated working
directory after relocation. It compares complete source and verified saved-v10
output, checks reproducible locks and installed contents, and rejects imports
of hidden modules and access to opaque fields/constructors. Existing component
suites retain complete outputs and error-path assertions. Coverage inventory
moves the same unmeasured modules without altering the measured corpus.

The distribution harness quick-start timeout grows from 90 to 480 seconds to
include these additional HTML compiler traversals. No assertions are removed;
the standalone `check` traversal is omitted because compilation already checks
the same source. The hosted TLS job allowance grows from 10 to 15 minutes: its
first Linux run passed the archive step (8m42s) but reached the old whole-job
limit during subsequent Git checks. macOS passed. All steps and assertions stay
in place; the final hosted run must complete them on both platforms.

Acceptance is established by the affected installed inventory, relocation,
source/saved examples, privacy/error cases and complete HTML suites, plus
81 coverage-integrity checks, fixture inventory and documentation checks.
Unit/bootstrap phases also passed. The broad aggregate was deliberately stopped
after the relevant checks; no full `make check` pass is claimed.

Independent review corrected the installed inventory and tightened hidden-module
diagnostic assertions. Archive testing exposed doubled separators in a macOS
temporary path used by the test manifest; canonicalising the test paths fixed
that defect. The explicit doubled-separator regression and distribution harness
passed. All hosted checks passed on `220597a93d5f7dbda4e4fc1290aa79faeb3211db`,
including Linux and macOS package/TLS acceptance. The merge tree matches that
validated head.

## Performance and remaining work

Parser and query source bodies are unchanged. This is a layout/import migration,
so it adds no parsing or extraction algorithm and makes no performance-gain claim.
The larger recovered-page preparation limit and comparative acceptance remain
open. Crawling, broader selector features and practical scraping applications
remain programme work. No Beautiful Soup/Scrapy superiority claim is made.

Website guidance waits for the release that publishes this API. The existing
website follow-up covers HTML package/API documentation; no live website or
published article changes are included.
