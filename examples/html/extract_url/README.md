# Extract text from a live page

Fetch one HTTP or HTTPS URL, parse its HTML and print the text of elements that
match a CSS selector. This example uses the public `http/client/async` and
`html/document` packages with the matching native alpha.20 toolchain.

```sh
./bin/panack run --project examples/html/extract_url/panack.json 'https://example.com/' 'h1, p'
```

The URL is fetched once. Only 2xx responses are accepted; redirects and error
responses produce an error instead of being parsed. The HTTP client retains its
normal TLS certificate checks. Network waiting is limited to five seconds.
Accepted headers are limited to 16 KiB and the accepted body to 64 KiB. The
existing HTTP client receives under a separate 16 MiB transport ceiling before
applying these smaller limits; 64 KiB is not a download or peak-memory cap.

This example explicitly interprets the body as UTF-8 HTML, regardless of response
media-type or charset declarations. Use it for known UTF-8 HTML pages. It does
not implement browser encoding detection, decompression or content negotiation.
Invalid UTF-8 is an error. HTML recovery uses the parser's default permissive
mode and resource limits; recovery diagnostics are available through the public
API but are not printed by this small command.

Up to 256 matching elements are returned in document order. Their text, including
any embedded line breaks, is printed with a newline after each element. No match
is a successful empty result. This is plain text output, not a record format.
All extraction finishes before output; the combined text and added newlines are
limited to 64 KiB. Long values are written in Unicode-safe chunks within the
console's 16-KiB message limit. Output failure may still leave already written
bytes.

Exit status is 0 for success, 1 for fetch/extraction/output failure and 2 for wrong
argument count. The example does not follow links, resolve relative addresses,
retry requests or run a crawler. Those remain separate `crawl` responsibilities.

`sh tests/html_live.sh` tests the complete flow against a local Panackelty HTTP
server, comparing a source workflow with saved bytecode and exercising all
fourteen scenarios on verified saved bytecode. These include recovery, Unicode,
empty results, exact boundaries and failure paths. It does not depend on a public site's content.
