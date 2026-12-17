# Crawl a linked site

Run from the checkout with the development compiler:

```sh
./bin/panack run --project examples/html/crawl_site/panack.json http://localhost:8080/ 128
```

The example prints titles and follows `a[href]` links in FIFO order within the
seed's origin. A link back to an already admitted page, including a different
fragment, is counted as a duplicate. Invalid links and policy skips have separate
counts. A request or retained-text capacity refusal stops further dispatch and
returns exit status 3, with queued work reported. Fetch, parse and sink failures
return status 1; already printed output is not rolled back.

The example uses one named extraction handler with an explicit page address.
Each invocation fetches and parses a page, then sends typed title/link events to
an acknowledged sink. The sink prints titles and admits discoveries into an
application-owned frontier. Its acknowledgement means that the event was handled,
not that the link was admitted or a discovered page fetched. The summary counts
printed titles separately from events acknowledged by the invocation report.

Page finalisation is a no-op because the console sink has no buffered output.
A real file/database sink would need application-level finalisation after the
whole traversal as well as handling each page's report.

Responses must be HTTP 200 and valid UTF-8. Redirects are refused; relative links
use the requested page URL. HTML `<base>` does not silently change resolution.
This intentionally small example has no robots policy, retry, rate limiting,
parallel scheduling or persistent resume. `drained=true` means the admitted queue
was processed without a capacity stop; check skipped/refused counts as well. It
is not a claim that the entire site was crawled or all its data extracted.

`tests/crawl_frontier.sh` checks a three-page cyclic site through source and saved
bytecode, a capacity stop with unstarted work, and redirect refusal.
