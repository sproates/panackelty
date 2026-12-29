# Maintaining the VS Code extension

Build with Node.js 24.5 or newer:

```sh
cd editors/vscode
npm ci
npm test
npm run package
```

## Maintain and test

The core repository owns the grammar. Changes to the lexer or language syntax
should update `syntaxes/panackelty.tmLanguage.json`, its focused tests and these
compatibility notes together. User-defined capitalised names receive a type-like
scope by convention; highlighting is not evidence that a type exists. A string
left unfinished while typing can retain string colouring until it is closed.

`npm test` uses VS Code's TextMate and Oniguruma libraries. It asserts token scopes
for representative syntax and malformed input, and tokenizes the repository's
tracked `.panack` files as a coverage smoke test. That corpus check does not claim
that every token has been semantically classified.

After packaging, run the real editor acceptance suite:

```sh
npm run test:editor
```

The test caches VS Code 1.96.4 under the repository’s `build/vscode-test` directory
to check the declared minimum editor generation,
installs the built VSIX into a disposable profile, and exercises file recognition,
comments, pairing and indentation. It does not change your normal settings or
extensions. Linux needs a graphical session, or `xvfb-run -a npm run test:editor`.
Set `VSCODE_TEST_VERSION=stable` to test the current stable editor. Hosted checks
use the manual **Validation profile** workflow with only `editor_support=true`;
that route tests the minimum and current stable editors on Linux and macOS and
excludes compiler/runtime validation.

To test an existing VS Code executable, for example on macOS:

```sh
VSCODE_EXECUTABLE_PATH="/Applications/Visual Studio Code.app/Contents/MacOS/Code" npm run test:editor
```

The packaged extension contains its manifest, grammar, language configuration,
compiler-check adapter, documentation and licence. Node dependencies and test drivers are
build/test tooling and are excluded from the VSIX. The packaging tool and its
minimatch override are pinned in the manifest and lockfile; verify the packaged file inventory when updating them.

VS Code's [language configuration guide](https://code.visualstudio.com/api/language-extensions/language-configuration-guide)
and [syntax highlighting guide](https://code.visualstudio.com/api/language-extensions/syntax-highlight-guide)
describe the extension format. Richer compiler integration should use the
Language Server Protocol where practical, so the language intelligence can serve
other editors too. No language-server implementation is included in this slice.

Acceptance for this first version passed in VS Code 1.96.4 and 1.147.0 on
macOS arm64. The test profile disables startup pages and AI panes so they cannot
steal editor focus. Focused hosted acceptance also passes on Linux and macOS
with the minimum and current stable editors. Windows editor-host acceptance has
not yet run.

## Release checks

See [release preparation](RELEASE.md) for publication boundaries and acceptance.
`npm run test:release` checks fresh installation, an upgrade from a synthetic
older VSIX, reinstall, installed payloads, user preferences and uninstall using a
disposable profile. It accepts the same `VSCODE_TEST_VERSION` and
`VSCODE_EXECUTABLE_PATH` overrides as `test:editor`.

## Compiler diagnostics

See [the assessed contract and acceptance boundaries](DIAGNOSTICS.md). Run
`PANACK_EDITOR_COMPILER=/absolute/path/to/panack npm test` to exercise the
published compiler alongside the isolated editor tests. No compiler build is needed.

To verify an upgrade from the previously published release, without changing your
normal editor profile:

```sh
PANACKELTY_EDITOR_UPGRADE_FIXTURE=sproates.panackelty@0.2.0 \
PANACKELTY_EDITOR_UPGRADE_VERSION=0.2.0 npm run test:editor
```

This installs the published 0.2.0 as the old version and upgrades to the local
candidate VSIX before exercising it. After publication, add
`PANACKELTY_EDITOR_INSTALL_SOURCE=sproates.panackelty@0.3.0` to obtain the candidate
from Marketplace instead. Specify the candidate version because installing the
unversioned identifier can retain the explicitly pinned old version. The runner checks the installed version and exact
adapter/grammar bytes against the checkout; it does not treat a successful
installation command alone as acceptance.

## Runtime integration

[Runtime integration](RUNTIME_DIAGNOSTICS.md) records terminal ownership, supported
compiler output and link boundaries. `npm test` includes link/command contracts;
`test:editor` exercises real installed-terminal input and Ctrl+C. The tests use
an isolated fake process for editor wiring; the real candidate compiler's focused
source-map and runtime-coordinator checks establish the output contract separately.
No change to the user's normal editor profile or stable toolchain is needed.

For the real candidate output contract, set
`PANACK_EDITOR_RUNTIME_COMPILER=/absolute/path/to/candidate/bin/panack` when running
`npm test`. This exercises actual failure output, escaped filenames and Unicode
columns through the editor adapter. Keep the candidate separate from the stable
installation. Reuse the accepted compiler build; no bootstrap rebuild is needed.
