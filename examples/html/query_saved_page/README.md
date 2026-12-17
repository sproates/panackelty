# Query a saved HTML page

Run from the repository checkout:

```sh
PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack examples/html/query_saved_page/main.panack tests/fixtures/html_document/query.html 'nav > a[href], .notice'
```

The example reads a UTF-8 file, parses it, selects elements in document order
and prints their exact descendant text. Template contents stay excluded.
It uses the internal development API, not an installed standard-library package.
See the [query contract](../../../docs/roadmap/records/html-navigation-selectors.md)
for the selector subset, namespace/case rules and resource limits.
