# Crawl a linked site

Run from the repository or extracted archive with the matching native alpha.20 toolchain:

```sh
./bin/panack run --project examples/html/crawl_site/panack.json http://localhost:8080/ 128 4
```

The example prints titles and follows `a[href]` links in FIFO order within the
seed's origin. It keeps up to four pages active by default, replacing completed pages as work becomes available; the optional
third argument sets concurrency from 1 to 16. Page output order is unspecified. A link back to an already admitted page, including a different
fragment, is counted as a duplicate. Invalid links and policy skips have separate
counts. A request or retained-text capacity refusal stops further dispatch and
returns exit status 3, with queued work reported. Fetch, parse and sink failures
return status 1; already printed output is not rolled back.

The example uses one named extraction handler with explicit page address and depth.
Each page fetches and parses its HTML, then sends typed title/link events to
an acknowledged sink. The sink prints titles and admits discoveries into an
application-owned frontier. Its acknowledgement means that the event was handled,
not that the link was admitted or a discovered page fetched. The summary counts
printed titles separately from events acknowledged by the invocation report.

Finalisation runs once after the whole schedule and is a no-op because the console
sink has no buffered output. A file/database sink can flush in this callback; its
outcome is retained alongside admission-ordered page reports.

Responses must be HTTP 200 and valid UTF-8. Redirects are refused; relative links
use the requested page URL. HTML `<base>` does not silently change resolution.
This intentionally small example has no robots policy, retry, rate limiting,
or persistent resume. `drained=true` means the admitted queue
was processed without a capacity stop; check skipped/refused counts as well. It
is not a claim that the entire site was crawled or all its data extracted.

`tests/crawl_frontier.sh` checks a three-page cyclic site through source and saved
bytecode, a capacity stop with unstarted work, and redirect refusal.
`tests/crawl_batch.sh` proves overlapping requests with a server rendezvous, serial
sink callbacks, one finalisation per schedule, failure cancellation and typed bounds.
