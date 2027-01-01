# Extract a nested handbook

Export a saved HTML handbook as JSON Lines, using the public `html/document`
package and `stdlib/json`. Use the matching native alpha.20 toolchain. This is
source you can run, not an installed named command or a general browser outline algorithm.

```sh
./bin/panack run --project examples/html/extract_sections/panack.json tests/fixtures/html_sections/handbook.html
```

For each HTML `section` inside the unique HTML `main#handbook` container, the
programme emits its optional `id`, a `path` of ancestor titles including its own,
and its own `paragraphs`. Records follow section preorder. Paragraphs retain
source tree order within their owning section, including paragraphs after a child
section. Text from child sections never gets copied into a parent's record.

```json
{"id":"getting-started","path":["Getting started"],"paragraphs":["Install & run.","Parent tail."]}
{"id":"café:setup","path":["Getting started","Café \"setup\" 🍪"],"paragraphs":["Keep this text.","After the child."]}
```

The complete fixture also includes a third level, repeated sibling titles, missing
and empty IDs, inline markup, Unicode, comments, inert content and a wrapped child
section. Missing IDs become JSON `null`; empty IDs remain `""`. Titles and IDs are
not deduplication keys. Heading rank does not determine hierarchy: section nesting
does. The container itself and content outside sections are not emitted.

## Application rules

Each section must own exactly one nonblank `h1`–`h6` heading. Wrappers such as
`header` and `div` are allowed. A parent cannot borrow its child's heading.
Paragraphs may be empty; a section may have no paragraphs. HTML ASCII whitespace
alone is a blank heading. Extracted text otherwise retains whitespace, including
embedded newlines, and concatenates inline text without inserting separators.
JSON escaping keeps each output record on one physical line.

The traversal ignores comments, processing instructions, templates, scripts,
styles, noscript content and foreign-namespace subtrees, including HTML content
inside an SVG integration point. The same exclusions apply to root candidates:
a candidate inside an ignored ancestor cannot become or duplicate the root.
These are explicit application choices. The programme does not evaluate CSS, hidden attributes, accessibility names, JavaScript or rendered
visibility. The parser is permissive: recoverable HTML is read as its repaired
tree. A section, heading or paragraph nested inside a field is an application error;
its content is not silently flattened into that field. List/table structure and
standalone list-item/cell text are not exported. Supported
headings, paragraphs and sections inside those containers still follow the same
ownership rules.

## Bounds and failures

The example reads at most 65,536 UTF-8 bytes and parses at most 4,096 nodes at
DOM depth 64, retaining the other default parser budgets. It accepts at most 64
sections and 16 section levels. Each heading/paragraph is limited to 4,096 UTF-8
bytes; each JSON record to 16,384 bytes; total output, including line terminators,
to 65,536 bytes. Query limits remain enabled. These are application limits, not
whole-process memory or latency promises.

All sections are extracted and all JSON records encoded before writing starts.
Missing/duplicate containers, missing/ambiguous/blank headings, invalid UTF-8 and
limit failures therefore produce no stdout and a nonzero exit status. Write errors
can still leave output already written; the console is not a transactional sink.
Usage errors exit 2; input, extraction, encoding and writing errors exit 1.

## What the example exercises

A selector chooses the container. `children()`, `Node.as_element()`, `name()` and
`namespace()` make section boundaries and inert-content policy explicit. Text-node
`value()` preserves inline text while omitting unwanted subtrees. The traversal
uses explicit stacks rather than recursive calls proportional to document depth.
Returned `Section` records contain strings and arrays only, so they retain no
backlink to the parsed document.

`sh tests/html_sections.sh` checks the complete command against independently
specified records, malformed inputs, boundary limits and source/saved execution.
