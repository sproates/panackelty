# Extract useful data from HTML

Start with saved HTML, turn it into a document and select the data your program
needs. The parser does not fetch pages or run JavaScript. The same extraction
functions can later be called from an HTTP handler or a
[crawler](CRAWLING.md).

## Setup

Use the installed native alpha.20 toolchain for this guide. It supports the opaque
HTML API and project commands below; no compiler source build is required. You
need only `panack` on PATH. The HTML package is a separate dependency, so choose
the same released version when acquiring it:

```sh
panack init page-links
cd page-links
panack deps add html --git https://github.com/sproates/panackelty.git --ref v0.1.0-alpha.20 --subdir packages/html
```

The first dependency acquisition needs Git and network access. Panack records the
resolved commit in `panack.lock.json`; ordinary subsequent runs keep that pin.
For a local package source, use `panack deps add html --path /path/to/packages/html`
instead. Choose one source, not both. `html` is the alias used in imports; it is
not a package-registry search. See [project commands](PROJECTS.md#add-a-dependency).

## A complete link extractor

Replace `src/main.panack` with this program. It reads one bounded UTF-8 file,
collects links before printing and reports missing/invalid input explicitly.

<!-- example:html-links -->
```panack
import html/document as html
import stdlib/host as host
import stdlib/path as paths
import stdlib/filesystem as files
import stdlib/encoding/utf8 as utf8

pure links(source: Str): Result[[Str],Str] {
  document <- html.parse(source) or problem { return Error(problem.detail) }
  anchors <- document.select("a[href]") or problem { return Error(problem.render()) }
  mut result: [Str] = []
  for anchor in anchors {
    Some(address) <- anchor.attribute("href") {
      label <- anchor.text() or problem { return Error(problem.render()) }
      result = result.append("${label}: ${address}")
    }
  }
  Ok(result)
}

main(): Unit {
  arguments = host.arguments()
  if arguments.len() != 1 { host.stderr("Usage: page-links FILE"); host.exit(2) }
  path <- paths.from_text(arguments[0]) or problem {
    host.stderr("Invalid input path"); host.exit(2)
  }
  data <- files.read(path,65536) or problem { host.stderr(problem.render()); host.exit(1) }
  source <- utf8.decode(data) or problem { host.stderr("Input must be UTF-8"); host.exit(1) }
  output <- links(source) or problem { host.stderr(problem); host.exit(1) }
  for line in output { print(line) }
  ()
}
```
<!-- end-example -->

Save this as `page.html`:

```html
<!doctype html>
<h1>Stationery</h1>
<a href="/notebook">Notebook</a>
<a href="/writing">Pen &amp; pencil</a>
```

Run it from the project directory:

```sh
panack run -- page.html
```

Expected stdout:

```text
Notebook: /notebook
Pen & pencil: /writing
```

The parser decodes `&amp;`. `href` remains a reference: it might be relative,
empty, an unsupported scheme or an absolute URL. If you need a fetch address,
resolve and validate it with [http/url](../reference/http-url.md). Do not assume
an HTML attribute is safe to pass to an HTTP client unchanged.

An empty selection is successful and prints nothing. Invalid UTF-8, unreadable
files, unsupported HTML behaviour and limits exit unsuccessfully. This example
collects all links before output, so extraction failure produces no partial list.
It does not make console writes transactional, and link labels can contain
newlines. Use structured JSON output when consumers need record boundaries.

## Missing fields and malformed queries are different

The following fragment belongs in a `Result[Str,Str]` extraction function:

```panack
found <- document.select_first("h1") or problem { return Error(problem.render()) }
Some(heading) <- found {
  text <- heading.text() or problem { return Error(problem.render()) }
  return Ok(text)
} or {
  return Error("The page has no heading")
}
```

`Error` means the query could not run. `Ok(None())` means a valid query found no
match. Decide whether a missing field is optional, a default or an application
error. Attribute lookup also preserves absence versus an empty string.

## Keep each record inside its own element

For product cards, first select the container and then use `element_children()`
to ignore whitespace and comments between cards. Query each card for `h2`,
`.price` and `a[href]`. Searching the entire document separately for names and
prices can pair unrelated fields when a card is missing one of them.

The complete [product extractor](../../examples/html/extract_products/src/main.panack)
uses a `required` helper to turn missing fields into useful errors and returns
ordinary `Product` records. If your domain permits a missing price, keep that
decision inside the same card. Within a function returning `Result[...,Str]`:

```panack
price_element <- card.select_first(".price") or problem { return Error(problem.render()) }
mut price: Option[Str] = None()
Some(element) <- price_element {
  amount <- element.text() or problem { return Error(problem.render()) }
  price = Some(amount)
}
```

Store `price` as an `Option[Str]` in your record. `None()` means no matching element;
`Some("")` means a present element with empty text. Selector or text-extraction
errors still propagate. Never fill a missing field by searching the next card
or the whole document. For nested records, use the scoped section walkthrough
below rather than assuming descendant queries stop at a nested card.

From a source checkout, run the required-price example's checked fixture:

```sh
./bin/panack run --project examples/html/extract_products/panack.json tests/fixtures/html_document/products.html
```

```text
Notebook|£12.50|/notebook
Pen & pencil|£4.25|/writing
```

Those paths identify example sources and their input fixture, not files hidden
inside an installation. To develop your own tool, copy the extraction function
into the project created above and use its manifest and dependency commands.

## Extract nested sections without copying child prose

A section's `.text()` includes descendant sections. That is useful for a label,
but wrong when exporting a handbook where every section owns its own paragraphs.
The [complete handbook exporter](../../examples/html/extract_sections/src/main.panack)
uses `children()`, `Node.as_element()` and `Node.value()` to stop at each nested
section and schedule it as a separate record. Wrappers such as `div` and `header`
do not change ownership; heading rank does not define the hierarchy.

From a source checkout:

```sh
./bin/panack run --project examples/html/extract_sections/panack.json tests/fixtures/html_sections/handbook.html
```

The first two JSON Lines records are:

```json
{"id":"getting-started","path":["Getting started"],"paragraphs":["Install & run.","Parent tail."]}
{"id":"café:setup","path":["Getting started","Café \"setup\" 🍪"],"paragraphs":["Keep this text.","After the child."]}
```

A missing ID becomes JSON `null`; an empty ID stays `""`. The program requires
one nonblank owned heading per section and preserves paragraphs after a child
section. It deliberately ignores scripts, styles, noscript, templates and foreign
subtrees. These are application choices, not a claim of browser visibility.

It reads at most 64 KiB, parses at most 4,096 nodes/depth 64 and exports at most
64 sections with 16 section levels. Fields, records and total output have separate
bounds. All records are encoded before writing: an ambiguous later section causes
no stdout. Write failures can still leave prior output. The
[example contract](../../examples/html/extract_sections/README.md) lists exact
bounds and failure messages.

## Templates, IDs and recovery

Ordinary queries and text extraction exclude template contents. Enter a template
explicitly with `template.template_content()`, then query the returned fragment.
Its navigation stays inside that fragment and does not lead back to the owner.

Use `html.identifier(value)` when interpolating a literal ID, class or name into
a selector. For example, `#${encoded}` can match the ID `café:setup` without
interpreting the colon as selector syntax. This helper is not HTML escaping and
does not accept a complete selector.

Default parsing repairs supported malformed input. Inspect
`document.diagnostics()` when recovery matters, or pass
`{ ..html.options(), strict: true }` to refuse syntax errors. `scripting: true`
changes HTML parsing rules; it does not execute scripts. Increasing a byte cap
alone does not remove node, depth or work limits.

## Retain data rather than trees

An element or node retains its whole immutable document. Convert results to
strings and application records when you want to release the tree. There is no
explicit close operation. For large inputs, parse/extract one response at a time
and bound both input and retained results; parser budgets are not a whole-process
memory limit. See the [HTML reference](../reference/html.md) for every method,
option, diagnostic and supported selector.

To share the resulting tool, use [pack and named installation](SHARE_A_TOOL.md).
Recipients run `panack page-links page.html`; they do not need to locate library
source files or create a manifest. The author owns dependency pins and packaging.
