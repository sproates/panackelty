# Composition lessons

Run these native alpha.20-API examples from the repository root:

```sh
./bin/panack run examples/io/composition/deadlines.panack
./bin/panack run examples/io/composition/gzip_boundaries.panack
./bin/panack run examples/io/composition/diagnostic_repaired.panack
```

`http_stream_bytes.panack PORT [WIRE_BYTE_LIMIT]` needs an intended loopback HTTP
peer. It counts raw response bytes, including headers. For decoded HTTP framing,
use the [body-fold project](../../network/http_body_fold/README.md).

`diagnostic_failure.panack` is deliberately unsafe and must exit nonzero. Run it
with `--source-errors`, then compare the repaired version. Read the
[worked guide](../../../docs/guides/COMPOSITION_EXAMPLES.md) for expected results,
resource ownership, adaptation exercises and source/saved execution.

These sources are new in the development checkout, not bundled in alpha.20.
