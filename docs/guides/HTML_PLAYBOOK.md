# HTML extraction playbook

This guide uses the alpha.17 HTML API. Run the commands from a matching core
checkout. The [HTML reference](../reference/html.md) has every signature,
option and error contract.

## Start with a saved catalogue

From the core checkout, run the existing complete application:

```sh
./bin/panack run --project examples/html/extract_products/panack.json tests/fixtures/html_document/products.html
```

The project manifest declares a local `html` dependency and its lock is already
checked in. For your own project, follow the [package setup](../../packages/html/README.md)
and run `panack deps lock --project path/to/panack.json`. Dependencies are not
downloaded during ordinary execution. Paths inside the manifest are relative to
that file, not your shell's working directory.

The input contains a `#products` container with product cards. Each card supplies
an `h2`, `.price` and `a[href]`. The programme prints `name|price|address` for each
record. It validates all cards before writing any record, so a missing field in
a later card leaves stdout empty. Console write failures are not transactional.

## Complete programme

This is the source of `examples/html/extract_products/src/main.panack`. The command
above runs this exact application, with file input and application errors included.

```panack
// Run from the repository checkout using the local HTML package.
import html/document as html
import stdlib/host as host
import stdlib/path as paths
import stdlib/filesystem as files
import stdlib/encoding/utf8 as utf8

record Product { name: Str, price: Str, address: Str }

pure required(card: html.Element, selector: Str): Result[html.Element, Str] {
  selected <- card.select_first(selector) or problem { return Error(problem.render()) }
  match selected {
    Some(element) => Ok(element),
    None() => Error("Product card is missing field: "+ selector)
  }
}

pure products(source: Str): Result[[Product], Str] {
  document <- html.parse(source) or problem { return Error(problem.detail) }
  containers <- document.select("#products") or problem { return Error(problem.render()) }
  if containers.len() != 1 { return Error("Expected one products container") }
  cards <- containers[0].element_children() or problem { return Error(problem.render()) }
  mut result: [Product] = []
  for card in cards {
    title <- required(card, "h2")
    price <- required(card, ".price")
    link <- required(card, "a[href]")
    name <- title.text() or problem { return Error(problem.render()) }
    amount <- price.text() or problem { return Error(problem.render()) }
    Some(address) <- link.attribute("href") {
      result = result.append({ name, price: amount, address })
    } or { return Error("Product link is missing its address") }
  }
  Ok(result)
}

main(): Unit {
  arguments = host.arguments()
  if arguments.len() != 1 {
    host.stderr("Usage: extract_products FILE")
    host.exit(2)
  }
  path <- paths.from_text(arguments[0]) or problem {
    host.stderr("Invalid input path")
    host.exit(2)
  }
  data <- files.read(path, 1048576) or problem {
    host.stderr(problem.render())
    host.exit(1)
  }
  source <- utf8.decode(data) or problem {
    host.stderr("Input must be UTF-8")
    host.exit(1)
  }
  records <- products(source) or problem {
    host.stderr(problem)
    host.exit(1)
  }
  for product in records { print("${product.name}|${product.price}|${product.address}") }
  ()
}
```

## Follow the data

1. Read bounded bytes, then decode UTF-8. HTML parsing accepts `Str`, so an invalid
   byte sequence fails before the parser. The example reads at most 1 MiB.
2. Parse permissively. Recovery produces a tree; diagnostics can still be present.
   To reject syntax diagnostics, use `{ ..html.options(), strict: true }`. Strict
   mode is a validation choice, not a different import.
3. Select the unique container. `select` returns a list; an empty or duplicated
   container is an application error here. A malformed selector is a query error.
4. Walk `element_children()` so indentation and comments are not mistaken for
   product records. Scope each field query to its card, then use `text()` and
   `attribute()` to create ordinary values.
5. Return records before performing output. Those strings have no backlink to the
   document; retaining them does not retain the entire tree.

`required` makes the missing-value policy explicit. `select_first` returns
`Result[Option[Element], QueryError]`: unwrap the error, then decide what absence
means. Optional fields can use `None`; required fields can produce an application
error. An absent attribute and `Some("")` are different observations.

## Dynamic identifiers

Do not interpolate a raw ID into selector syntax. A literal `:` or `.` would
otherwise change its meaning. Inside a function returning `Result[...,Str]`:

```panack
id <- html.identifier("order:1042") or problem { return Error(problem.render()) }
found <- document.select_first("#${id}") or problem { return Error(problem.render()) }
```

`identifier` escapes one name. It does not escape a whole selector, HTML text or
quoted attribute values. The complete [dynamic-ID application](../../examples/html/extract_by_id/README.md)
also checks an absent identifier and reports errors explicitly.

## Nested sections need ownership rules

Calling `section.text()` includes descendant section text. That is useful for a
flat label but wrong when each section must own only its own paragraphs.

Run the complete handbook exporter instead:

```sh
./bin/panack run --project examples/html/extract_sections/panack.json tests/fixtures/html_sections/handbook.html
```

The first two JSON Lines are:

```json
{"id":"getting-started","path":["Getting started"],"paragraphs":["Install & run.","Parent tail."]}
{"id":"café:setup","path":["Getting started","Café \"setup\" 🍪"],"paragraphs":["Keep this text.","After the child."]}
```

The exporter walks `children()`, uses `Node.as_element()` to distinguish elements,
and reads individual text nodes with `Node.value()`. It starts a new owner at each
nested section rather than borrowing child prose. A parent's paragraphs after a
child remain owned by the parent. Section nesting, not heading rank, defines paths.

It explicitly ignores templates, scripts, styles, noscript and foreign subtrees,
and requires one nonblank owned heading per section. These are application rules,
not the parser's general text policy. Missing/ambiguous headings, nested fields,
invalid UTF-8 and limit failures produce a nonzero exit before output begins.
The [handbook contract](../../examples/html/extract_sections/README.md) gives its
byte/count/depth limits and full failure policy.

## Fragments, templates and diagnostic recovery

Use `parse_fragment` when input belongs inside an existing element, especially a
table or select. Supply its real namespace, name, attributes, document mode and
form-ancestor state; the context element itself is not returned. A separately
parsed fragment has its own diagnostics.

Document queries do not enter template contents. Select the template element,
call `template_content()`, then query the returned fragment deliberately. Its
root has no parent/sibling route back into the owner, and its `diagnostics()` is
`None` because it is a view into the document's parse rather than a separate parse.

Permissive parsing does not make all inputs valid. Read `document.diagnostics()`
for retained issues, total count and truncation; use a smaller diagnostic cap when
you need only a summary. Recoverable errors, unsupported behaviour and budget
exhaustion are different outcomes. The reference describes the supported grammar
and error variants.

## Keep extraction bounded

Choose input, tree and query limits for the application. A failed query leaves
the immutable document usable, so a caller may report the failure or deliberately
try another bounded query. Increasing limits is an explicit application decision.
A retained `Element` keeps the entire tree alive; store extracted records when
you no longer need navigation. Worker snapshots may copy a retained tree, so send
small application records between workers where practical.

The first version is functionally accepted with a known performance limitation.
The reference links the measured evidence; neither work budgets nor accepted
examples promise a universal latency or whole-process memory ceiling.

For fetching, request policy and concurrent discovery, continue with the
[crawler playbook](CRAWL_PLAYBOOK.md).
