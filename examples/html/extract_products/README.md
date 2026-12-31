# Extract product records

This example consumes the local `panackelty.html` package through its public
`html/document` export. Use the matching native alpha.20 toolchain.

```sh
./bin/panack run --project examples/html/extract_products/panack.json tests/fixtures/html_document/products.html
```

`element_children()` skips indentation text and comments between cards. Each
card scopes its own selectors, and extracted strings become ordinary `Product`
records with no backlink to the document. Missing fields and invalid selectors
remain explicit errors. All records are collected before output, so a malformed
later card does not leave partial output.

Mixed-node traversal remains available through `children()` and
`Node.as_element()` when the application needs comments and text nodes too.
