# Query a saved HTML page

This complete program uses the public `html/document` package through its project
manifest. It reads a local UTF-8 file of at most 64 KiB. Run from the repository
root using the native alpha.20 toolchain:

```sh
./bin/panack run --project examples/html/query_saved_page/panack.json tests/fixtures/html_document/query.html 'nav > a[href], .notice'
```

Selected element names, IDs and exact descendant text in tree order.

Expected output:

```text
a#intro: Start here
p#note: Read & enjoy.
```

Command: `query_saved_page FILE SELECTOR`. Argument/path-syntax errors exit 2; read, decoding,
parsing and query errors exit 1. An invalid selector is
reported rather than silently falling back. The program collects extraction
results before printing, so a query failure does not emit a partial success.

Parsing is inert: scripts and embedded resources are not executed or fetched.
Uninstantiated template contents are excluded from ordinary selection/text.
Link targets are decoded attribute values, not fetched or resolved URLs.

The example retains explicit parser limits: 64 KiB input/retained text, 4096 nodes,
depth 64, 1024 attributes, 16,777,216 work units and 16 retained diagnostics.
Public query defaults apply to selection/text; limits are per operation, not a
whole-process memory guarantee. Public preparation shares the parser work budget.
Parser diagnostics are available through the document handle; this query command\nprints selected elements only.

See the [public HTML reference](../../../docs/reference/html.md) and
[practical I/O guide](../../../docs/guides/PRACTICAL_IO_EXAMPLES.md). The focused
checks compare existing transcripts from source and saved bytecode and exercise
malformed input and failure cases. No internal parser import or bootstrap-root
environment setting is needed. Package publication remains separate from these
development-source examples.
