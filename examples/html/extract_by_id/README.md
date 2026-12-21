# Extract a saved page element by its literal ID

Run from the development checkout:

```sh
./bin/panack run --project examples/html/extract_by_id/panack.json tests/fixtures/html_identifiers/orders.html 'order:1042'
```

Output: `Notebook: dispatched`.

The ID is application data. `html.identifier` escapes it before interpolation,
so punctuation cannot introduce a different selector. Passing `order:1042,p`
looks for that exact ID; it does not select every paragraph. Missing IDs, invalid
input and resource limits produce explicit errors before output.

The same project works in a development native archive. Use its `bin/panack`
and pass your own HTML file. Published alpha.16 does not include this package.
