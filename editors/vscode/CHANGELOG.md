# Changelog

## 0.3.0 (unpublished)

- Run with source diagnostics in an interactive terminal, with clickable workspace locations.
- Detect unsupported toolchains before execution; retain failure output and invalidate stale links.
- Requires Panackelty alpha.20 or another toolchain supporting `--source-errors`. Highlighting and Check project remain available with older supported toolchains.

## 0.2.0

- Add **Panackelty: Check project** with clickable compiler errors and full output.
- Convert Unicode source columns to editor positions and include imported errors.
- Require trusted, saved projects; support cancellation and clear stale results.

## 0.1.0

Initial release of basic Panackelty support for VS Code:

- Recognition of `.panack` files.
- Syntax highlighting for alpha.19, including error propagation, effects and nested string interpolation.
- Line-comment shortcuts, bracket and quote pairing, and two-space indentation.

This release does not include a language server, compiler diagnostics or formatting.
