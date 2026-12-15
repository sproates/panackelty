# Pinned script-data cases

`domjs.test` is unmodified from html5lib-tests revision
[`c5495c53`](https://github.com/html5lib/html5lib-tests/blob/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer/domjs.test).
SHA-256: `b8c18aed0ca2e9eb089c3f1b17edf0143f5379622d19b27500649c528723a48e`.
The upstream MIT licence is retained in `LICENSE`.

The Panackelty adapter accounts for all 40 cases. It selects the Script data
initial state where present and where the last start tag is absent or `script`.
Other initial states are not executed by this adapter. A canonical doctype and
script opening tag supply the document context; expected character output,
diagnostic codes and scalar columns come from the original upstream data.
Double-escaped Unicode strings are decoded through `stdlib/json`.

| Cases (zero-based) | Disposition |
| --- | --- |
| 0, 2–21, 39 | 22 accepted script executions |
| 24–28 | Five inapplicable script states whose last start tag is `xmp` |
| 1, 22, 23, 29–38 | Thirteen cases without a Script data initial state |

Cases 13, 15 and 16 now recover the second unmatched script end. The document
layer adds UnexpectedEndTag at the final nine-byte end tag; the upstream
character output remains unchanged.

For an unclosed script the document layer adds `EofInTextElement`, separately
from the upstream tokenizer diagnostics. This adapter compares all text in
creation order, diagnostic counts, codes and original scalar coordinates.
It does not claim full tokenizer or tree-construction conformance. The source
and verified saved-v10 runs must agree; `--wrong` changes one expected output
and must fail exactly once. Focused document tests additionally cover real
script parents, strict/capped diagnostics, byte offsets, end tags and budgets.
