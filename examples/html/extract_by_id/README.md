# Extract a saved page element by its literal ID

Run from the checkout:

```sh
PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack examples/html/extract_by_id/main.panack tests/fixtures/html_identifiers/orders.html 'order:1042'
```

Output: `Notebook: dispatched`.

The ID is application data. `html.identifier` escapes it before interpolation,
so punctuation cannot introduce a different selector. Passing `order:1042,p`
looks for that exact ID; it does not select every paragraph. Missing IDs, invalid
input and resource limits produce explicit errors before output.

The HTML facade is a development checkout API pending package publication.
