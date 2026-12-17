# Pinned attribute-state matrix

`test3.test` is unmodified from html5lib-tests revision
[`c5495c53`](https://github.com/html5lib/html5lib-tests/blob/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer/test3.test).
SHA-256: `8353ddf5dcdf41586af14863904ff6c11082e63ff5c6d71e890deb6fdf795605`.
The upstream MIT licence is retained in `LICENSE`.

The adapter accounts for all 1,606 cases. It selects the 290 whose original input
starts with `<a `, covering the attribute-state matrix without renaming any input
or expected attribute. Of these, 290 are accepted, including four self-closing
non-void tags. The twenty input-stream control cases now retain characters and diagnose with
checked error codes, original positions, retention caps and strict precedence. The other 1,316
cases are outside this adapter, not conformance passes.

A canonical doctype/body prefix and closing `</a>` provide the document context.
Selected inputs each emit one original start-tag token. Expected attribute names
and values come from that token; the JSON object's member order is not treated as
an ordering oracle. Separate complete-tree checks assert retained source order.
The document must have the expected element, parent, depth, original offset and
explicit provenance, with no extra nodes. Every upstream diagnostic code and
original UTF-8/scalar position is checked, including CR/CRLF normalisation.
Strict mode must report the first diagnostic; zero/one/full retention caps are
exercised. Supported clean cases must produce the same strict/permissive result.
For self-closing starts, the document builder adds its trailing-solidus error
after the upstream tokenizer diagnostics and leaves the element open for `</a>`.

Source and verified saved-v10 runs must agree. The negative control changes one
expected attribute object and must fail exactly one comparison. A hash check
prevents accidental fixture changes. EOF, end-tag attributes, discarded-value
budgets, Unicode names and a complete recovered-link example supplement the matrix.

The separate `tests/html_doctype_corpus.panack` adapter selects all 824 DOCTYPE
inputs from the same unchanged file. It accepts all 824 selected cases, including the 52 formerly excluded
input-character cases. The other 782 cases are outside that
adapter. It checks names, optional literal identifiers, force-quirks flags and
ordered diagnostic positions, with capped details and strict first errors.
The corpus counts supplementary scalars as two UTF-16 columns; positions are
converted to original UTF-8 offsets and scalar columns. Its wrong-oracle control
changes one expected declaration and must fail exactly that case.
