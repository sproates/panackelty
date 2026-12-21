# Pinned text-mode cases

`contentModelFlags.test` is unmodified from html5lib-tests revision
[`c5495c53`](https://github.com/html5lib/html5lib-tests/blob/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer/contentModelFlags.test).
SHA-256: `77784a505a528950761cfb3c76617afade28b27c3be2a8c37dce3c3d8988391d`.
The upstream MIT licence is retained in `LICENSE`.

The file contains 14 cases and 24 initial-state executions. The Panackelty adapter
uses `stdlib/json`, verifies the pinned bytes and all classification counts, and
wraps each applicable input in a canonical doctype plus its original start tag.
Expected character data comes from the upstream output tokens. The wrapper adds
an EOF-in-text-element diagnostic when no end tag closes a temporary text mode;
plaintext instead retains the ordinary open-element EOF diagnostic. This is
document-tree behaviour, separate from the tokenizer fixture's expectations.

| Case indices (zero-based) / state | Disposition |
| --- | --- |
| 2, 3, 5, 7, 8, 9, 10, 12 / RAWTEXT with `xmp` | Eight accepted character/end-tag cases |
| 13 / RCDATA with `textarea` | One accepted reference case |
| 4, 6 / RAWTEXT with `xmp` | Two accepted incomplete-end-tag cases; assert EofInTag then EofInTextElement at EOF |
| 11 / RAWTEXT with `xmp` | Accept text and diagnose the unmatched ordinary `baz` end after leaving raw text |
| 2–11 / RCDATA with `xmp` | Ten inapplicable document initial states: HTML `xmp` selects RAWTEXT |
| 0, 1 / PLAINTEXT | Two accepted cases; apparent markup and closing tags remain literal |

Thus fourteen cases are accepted, none remains explicitly unsupported, and
ten states are classified without execution. None is reported as a conformance
pass by omission. The same corpus runs from source and verified saved v10;
`--wrong` corrupts one expected text and must produce exactly one failure.
Local document tests separately cover title/style/textarea/xmp contexts, newline
handling, NUL and EOF diagnostics, strict mode, source positions and limits.
