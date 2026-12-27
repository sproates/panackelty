# Panackelty for Visual Studio Code

Recognises `.panack` files and provides syntax highlighting, line-comment
shortcuts, bracket and quote pairing, two-space indentation.
The grammar covers the alpha.19 language syntax: effects, types, pattern binding,
error propagation, expressions inside interpolation and triple-quoted strings.

This is a declarative extension. It does not execute your program, start a
language server or require Panackelty to be installed just to edit a file.
Highlighting is lexical: it does not validate types, resolve imports or diagnose
invalid programs. Compiler diagnostics, hover, navigation, completion and
formatting are separate follow-ups. No Marketplace listing is published yet.

## Install

From a checkout of the Panackelty repository, with Node.js 24.5 or newer:

```sh
cd editors/vscode
npm ci
npm test
npm run package
```

In VS Code, run **Extensions: Install from VSIX…** from the Command Palette and
choose `panackelty-0.1.0.vsix` from this directory. Alternatively, if VS Code's
`code` command is available:

```sh
code --install-extension panackelty-0.1.0.vsix
```

Open a `.panack` file. The status bar should show **Panackelty**; an already-open
file may need **Developer: Reload Window**. The VSIX is standalone: recipients
only need VS Code, not Node.js or this repository. Uninstall it from VS Code's
Extensions view. Installing a revised VSIX with the same version may require
`--force` or a window reload.

Use the normal **Toggle Line Comment** command, **Go to Bracket** and folding
controls. Panackelty has `//` comments; block-comment syntax is not offered.
Indentation follows delimiters. It does not reformat complete expressions or
attempt to infer continuation indentation for every incomplete statement.

To check or run a project, use `panack check` or `panack run` in the terminal,
following the project's normal installation instructions.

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

The packaged extension contains only its manifest, grammar, language
configuration, documentation and licence. Node dependencies and test drivers are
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
