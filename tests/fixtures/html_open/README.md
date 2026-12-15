# Pinned tag-opening cases

`test1.test` is unmodified from html5lib-tests revision
[`c5495c53`](https://github.com/html5lib/html5lib-tests/blob/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer/test1.test).
SHA-256: `524fcfa4d561a14f0c4e72e0573549abe6341fd4dfb8e16bc2dcf59a608a7219`.
The upstream MIT licence is retained in `LICENSE`.

The Panackelty adapter accounts for all 69 cases and selects the four tag-opening
recovery cases: indices 4 (`<!DOC>`), 7 (`</>`), 8 (`<>`) and 23 (`<!-`). The other
65 cases concern different states and are explicitly excluded from this adapter;
they are not counted as conformance passes. Existing comment and reference
adapters supply separate evidence for those components.

A canonical doctype/body prefix supplies a document context. Original output
tokens are compared with retained text/comment nodes; diagnostic code and original
byte/scalar coordinate are checked against the upstream error. Strict mode must
report the same first error with diagnostic retention disabled. Both source and
verified saved-v10 execution run the adapter; the `--wrong` control must fail
exactly one selected case. Focused document tests cover the broader opening
matrix, including EOF, unsupported processing instructions, malformed end openings, case-sensitive
CDATA, NUL/newline handling, insertion contexts and resource limits.
