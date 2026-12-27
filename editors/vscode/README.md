# Panackelty for Visual Studio Code

Write Panackelty with syntax highlighting and familiar editing shortcuts.
Open a `.panack` file and VS Code recognises the language automatically.

## Features

- Highlighting for types, functions, effects, pattern matching and error propagation.
- Strings with `${…}` expressions, including nested expressions and triple-quoted strings.
- Toggle line comments with VS Code’s normal comment command.
- Bracket and quote pairing that respects strings and comments.
- Two-space indentation, with your own editor settings taking precedence.

The grammar follows Panackelty alpha.19 syntax. It also handles incomplete code
while you type.

```panack
pure greeting(name: Str): Str {
  "Hello, ${name}!"
}
```

## Install and use

In VS Code’s Extensions view, search for **Panackelty** by **sproates** and choose
**Install**. The extension identifier is `sproates.panackelty`.

If you have downloaded a VSIX instead, use **Extensions: Install from VSIX…** in
the Command Palette. You do not need Node.js or the Panackelty compiler to use
the extension. An already-open file may need **Developer: Reload Window**.

Use **Toggle Line Comment** for `//` comments, **Go to Bracket** to move between
matching delimiters, and your usual editing commands. Block comments are not
part of Panackelty’s syntax.

To check or run a program, install the [Panackelty toolchain](https://panackelty.com/)
and use `panack check` or `panack run` in the terminal.

## Scope

This extension provides lexical highlighting and editing configuration. It does
not run your program or start a language server. Compiler diagnostics, completion,
hover, navigation and formatting are not included.

Capitalised user-defined names receive type-like colouring by convention;
highlighting does not establish that a type exists or that a program is valid.
Indentation follows delimiters and does not reformat complete expressions.

The extension contains no runtime JavaScript, telemetry or network client.
It works without a Panackelty installation and supports untrusted and virtual
workspaces. VS Code 1.96 or newer is required.

## Feedback

Report highlighting or editing issues in the
[Panackelty issue tracker](https://github.com/sproates/panackelty/issues).
Include a small source example, your VS Code version and the extension version.

Panackelty is an open-source language. Learn more at
[panackelty.com](https://panackelty.com/).
