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

## Check a project

Install the Panackelty toolchain, open your project folder and save your edits.
Run **Panackelty: Check project** from the Command Palette. Errors appear in the
Problems panel: select one to jump to its source location. The Panackelty Output
channel retains the complete compiler output, including errors without a location.

The command uses the nearest `panack.json` above the active file, within its
workspace folder. With several workspace folders and no active project it asks
which folder to check. It checks the project's entry and imports. No check runs
automatically on open or save; editing clears stale results until you check again.

Check project requires a trusted workspace and a Linux or macOS Panackelty
installation on the extension host. Set **Panackelty: Compiler Path** to an
absolute executable path if needed; otherwise it uses `~/.local/bin/panack`
when available, then PATH. You can cancel a running check from its progress
notification. Checks stop after two minutes or 2 MiB of compiler output.

## Scope

This extension provides lexical highlighting, editing configuration and explicit
project checks with clickable compiler errors. It also offers explicit runtime execution with source diagnostics on supported
toolchains. It does not start a language server. Completion, hover, symbol navigation and formatting are
not included.

Capitalised user-defined names receive type-like colouring by convention;
highlighting does not establish that a type exists or that a program is valid.
Indentation follows delimiters and does not reformat complete expressions.

Syntax support works without a Panackelty installation, including in untrusted
and virtual workspaces. The Check project command launches the installed compiler
only when explicitly requested in a trusted filesystem workspace. There is no
telemetry. VS Code 1.96 or newer is required.

## Feedback

Report highlighting or editing issues in the
[Panackelty issue tracker](https://github.com/sproates/panackelty/issues).
Include a small source example, your VS Code version and the extension version.

Panackelty is an open-source language. Learn more at
[panackelty.com](https://panackelty.com/).

## Run with source diagnostics

With Panackelty alpha.20 or a later toolchain that supports `--source-errors`, use **Panackelty: Run with source
diagnostics**. It runs the nearest project, or the active saved `.panack` file
when there is no project. Save your edits first. The command requires a trusted
Linux/macOS filesystem workspace, just like Check project.

The integrated terminal accepts input normally. Use Ctrl+C to interrupt a program
or close its terminal to stop it. After exit, the output remains available until
you press Enter or close the terminal. Close that terminal before starting another
run. Set **Panackelty: Runtime Arguments** to supply arguments; each list entry is
one argument, including spaces or an empty string.

Click a `location: project/…:line:column` line to open the saved source at that
position. Links apply to existing files inside the selected workspace. Stdlib and
outside-workspace dependency locations remain plain text. Editing source or
changing a manifest/lockfile invalidates old links; run again for current locations.
Runtime messages stay in the terminal rather than being added to Problems.

Published alpha.19 does not support this command. Older toolchains are detected
before the program starts and produce an upgrade message. The extension does not
install an unpublished toolchain or fall back to running without diagnostics.
