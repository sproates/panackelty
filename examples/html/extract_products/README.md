# Extract product records

This checkout example uses the public HTML value facade. The `html` package has
not yet been published.

```sh
PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack examples/html/extract_products/main.panack tests/fixtures/html_document/products.html
```

`element_children()` skips indentation text and comments between cards. Each
card scopes its own selectors, and extracted strings become ordinary `Product`
records with no backlink to the document. Missing fields and invalid selectors
remain explicit errors. All records are collected before output, so a malformed
later card does not leave partial output.

Mixed-node traversal remains available through `children()` and
`Node.as_element()` when the application needs comments and text nodes too.
