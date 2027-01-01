# Extract a saved page element by its literal ID

Run from the repository or extracted archive with the matching native alpha.20 toolchain:

```sh
./bin/panack run --project examples/html/extract_by_id/panack.json tests/fixtures/html_identifiers/orders.html 'order:1042'
```

Output: `Notebook: dispatched`.

The ID is application data. `html.identifier` escapes it before interpolation,
so punctuation cannot introduce a different selector. Passing `order:1042,p`
looks for that exact ID; it does not select every paragraph. Missing IDs, invalid
input and resource limits produce explicit errors before output.

Use your own HTML file with the alpha.20 project and its matching package.
The example is source, not an automatically installed named command.
