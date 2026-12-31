# Parse an HTML fragment

This complete program uses the public `html/document` package through its project
manifest. It reads a local UTF-8 file of at most 64 KiB. Run from the repository
root using the native alpha.20 toolchain:

```sh
./bin/panack run --project examples/html/extract_fragment/panack.json tests/fixtures/html_document/fragment.html tr
```

A table-row context interprets cell markup as a snippet, without inventing a complete document.

Expected output:

```text
Title: (none)
First link -> [/first]
Second -> [/second]
Diagnostics: 0
```

Command: `extract_fragment FILE HTML_CONTEXT`. Argument/path-syntax errors exit 2; read, decoding,
parsing and query errors exit 1. An invalid fragment context is
reported rather than silently falling back. The program collects extraction
results before printing, so a query failure does not emit a partial success.

Parsing is inert: scripts and embedded resources are not executed or fetched.
Uninstantiated template contents are excluded from ordinary selection/text.
Link targets are decoded attribute values, not fetched or resolved URLs.
A fragment context is a canonical lower-case local name such as `tr` or `div`;
parsing a fragment is different from wrapping it in a complete document.

The example retains explicit parser limits: 64 KiB input/retained text, 4096 nodes,
depth 64, 1024 attributes, 16,777,216 work units and 16 retained diagnostics.
Public query defaults apply to selection/text; limits are per operation, not a
whole-process memory guarantee. Public preparation shares the parser work budget.
The reported diagnostic count can exceed the retained diagnostic list.

See the [public HTML reference](../../../docs/reference/html.md) and
[practical I/O guide](../../../docs/guides/PRACTICAL_IO_EXAMPLES.md). The focused
checks compare existing transcripts from source and saved bytecode and exercise
malformed input and failure cases. No internal parser import or bootstrap-root
environment setting is needed. Package publication remains separate from these
development-source examples.
