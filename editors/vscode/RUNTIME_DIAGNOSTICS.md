# Runtime integration assessment and contract

## Choice of integration

Use a native integrated terminal, not an Output-channel subprocess. Programs
need a real terminal for interactive stdin and Ctrl+C, and their output must
remain streaming. The supported VS Code 1.96 TerminalOptions and TerminalLinkProvider
APIs supply those behaviours without a language server or proposed API.

A fixed `/bin/sh` wrapper executes `"$@"` with the executable and arguments passed
as separate array entries. No file path or argument is interpolated into shell
source. It retains output after exit until Enter closes the terminal and prints
the original exit status. Its INT trap lets the foreground application receive
Ctrl+C while retaining the completed output. Closing the terminal uses VS Code's
normal terminal process cleanup. There is no runtime timeout: servers and other
long-running programs are legitimate. Only one command-created terminal may be
active; close the old terminal before starting another.

The command chooses the active file's nearest project within its workspace,
otherwise the saved `.panack` file. With no active file, choose a workspace and
use its root project. Execution needs a trusted Linux/macOS filesystem workspace
and saved edits. `panackelty.runtimeArguments` is an array; empty strings, spaces
and flag-looking arguments remain distinct after the CLI's `--` separator.
The existing machine-level compiler path setting is reused.

Before launch, a bounded `--help` probe checks for advertised `--source-errors`
support (10 seconds, 128 KiB). Older toolchains are refused, never silently run
without diagnostics. The first runtime-diagnostics implementation can execute but
only versions containing the added single-line location render clickable links.
Alpha.19 lacks the feature. Publication of this extension is separate from this
implementation, and its compiler requirement must be explained at publication.
The stable local installation is not replaced with a development compiler.

## Locations and trust

The renderer adds `location: project/relative.panack:LINE:COLUMN` alongside its
existing multi-line source detail. It reuses escaped identifiers and one-based
Unicode code-point coordinates. No map format, artifact identity, source-map
validation or executable byte changes. This human-readable line is a narrowly
specified navigation adapter, not a new general diagnostic protocol.

The link provider applies only to terminals created by this command. It decodes
backslash/Unicode escapes, resolves paths against the standalone file directory
or manifest source directory, and requires both lexical and real filesystem
containment in the selected workspace. Existing regular files only. Relative
imports outside the source directory can link if they remain inside that
workspace; external dependencies and stdlib identifiers stay plain output.
Control characters, invalid positions and malformed escapes are rejected.
At click time it rechecks the file, rejects dirty/out-of-range documents and
converts code-point columns to UTF-16 for VS Code navigation.

Application output can imitate a location line. Therefore a link is only a
user-activated navigation convenience, never an authenticated error or a Problems
entry. It cannot open an outside-workspace file, run a command or obtain elevated
trust. Native bytecode/sidecar validation remains the CLI's responsibility.

Editor changes and filesystem notifications for sources, manifests and lockfiles
invalidate all retained runtime links. Opening a document does not. The command
rereads the source-root configuration and rechecks trust and dirty state after
asynchronous capability detection.
A dependency preparation that changes a lockfile may conservatively disable
links for that invocation; run again once the project is prepared. Watcher events
are not an atomic filesystem snapshot, so this is not a substitute for source
identity validation in the runtime. Retained terminal text is historical output.

## Focused acceptance

Unit tests exercise the command gates and link activation, Unicode/path decoding,
realpath confinement, invalidation, capability probes and an actual wrapper child
with interactive input, literal arguments and retained exit status. Installed VSIX
acceptance exercises terminal creation, exact arguments, stdin, retained failure
output and Ctrl+C, alongside the existing Check project and editing tests.

The candidate compiler's map assertions and complete focused runtime-coordinator
scenarios verify the additive location rendering against real source/saved/project
execution. Existing #994 native transport, signal and sanitizer evidence is reused:
none of that implementation changes here. No full verification or Marketplace
publication is part of this batch.
