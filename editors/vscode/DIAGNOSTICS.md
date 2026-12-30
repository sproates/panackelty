# Check project diagnostic contract

## Assessment

The alpha.19 compiler exposes human-readable diagnostics, not a JSON diagnostic
protocol. `src/compiler/types.panack` defines one-based lines and columns in
Unicode code points. `diagnostic_text` renders `file:line:column: message`;
`diagnostic_with_source` may append source and caret lines. The driver prefixes
an entire diagnostic group with `error: `, so subsequent headers can be unprefixed.
These behaviours are verified against the published compiler with type, syntax,
imported-module and successful project checks.

This adapter consumes only complete `.panack:line:column: message` headers at the
start of a line, with an optional `error: ` prefix. It does not interpret source
excerpts, caret spacing, package prose or native errors as source positions.
Relative paths resolve against the selected manifest directory. Spaces and colons
in paths are retained. Locations must be positive safe integers and fit the
current document. VS Code positions are converted to zero-based UTF-16; tabs
remain one source character. Diagnostics have a point range because this output
contract supplies no end position, code or severity. Headers represent errors.

There is no new compiler-output guarantee or language-server protocol in this
change. Unsupported output and inaccessible files remain visible in Output, and
a nonzero exit without recognised locations is explicitly reported as failure.
Changing the compiler renderer requires updating the real-compiler contract test.
The terminal-colour policy preserves this captured plain-text contract: the native
compiler detects its actual redirected streams, and automatic mode emits no SGR
codes. The real-compiler test asserts this explicitly and obtains the manifest's
toolchain requirement from the tested compiler's version, rather than pinning an
older release. No extension parser or extension release is needed for this change.
A versioned structured protocol remains a separate follow-up if richer editor
features require it.

## Command and lifecycle

`Panackelty: Check project` selects the workspace folder containing the active
editor, or asks for a workspace folder when ambiguous. From the active file it
walks upwards to the nearest `panack.json`, never above that workspace folder.
With no active file in the chosen folder it uses the folder root. It executes
`panack check --project <absolute manifest>` with the manifest directory as cwd.
Arguments are passed directly without a shell. This checks the manifest entry and
its imported modules, rather than every unrelated file in a directory.

The command requires workspace trust, a local filesystem on the extension host,
and the supported Linux/macOS toolchain. Syntax support remains usable without
these prerequisites. It never runs automatically on open or save. Unsaved edits
must be saved explicitly first. The compiler path is a machine-level setting;
otherwise the installed `~/.local/bin/panack` is preferred, followed by PATH.
The normal project's dependency/preparation behaviour remains the CLI's own.

Only one invocation runs at a time. Cancellation, a two-minute deadline and a
2 MiB combined-output limit terminate its process group and report the failure.
The Output channel retains compiler output; the Problems collection replaces old
results after each check. Editor document edits/saves and file rename/delete operations clear diagnostics
and invalidate an in-flight result. Metadata-only document notifications do not. Diagnostics are
not a live type-checking service: changes made outside the editor to closed files
or external dependency trees require another explicit check.
A fresh successful check clears previous errors. No executable runs in Restricted
Mode, and virtual workspace files are not passed to a host process.

## Acceptance

`npm test` covers parsing, Unicode offsets, nested project selection, argument
boundaries, missing executables, timeouts, cancellation and output limits, plus
the existing grammar corpus. Set `PANACK_EDITOR_COMPILER` to an installed `panack`
to include the real compiler contract cases without rebuilding the language.

The installed VSIX test runs the contributed command with a controlled compiler
process, checks primary and imported locations in the real Problems collection,
navigates to the Unicode location, and verifies edit invalidation and successful
rechecking. The controlled process tests editor wiring; it is not evidence of
real compiler behaviour. The separate installed-compiler cases provide that.
