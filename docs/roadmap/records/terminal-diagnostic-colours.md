# Terminal-aware compiler diagnostic colours

GI#555, selected first delivery, 30 December 2026. The scope is compiler-driver
errors and non-interactive explanations. Checking, diagnostic meaning, positions,
exit codes and stdout/stderr routing are unchanged. Other tool output remains
separate; no release is allocated or published.

## Contract and assessment

The existing compiler exposes human-readable diagnostics rather than a structured
editor protocol. Pure `diagnostic_with_source` and explanation renderers already
separate messages from host I/O. They remain plain and unchanged. The driver applies
`diagnostic_style.panack` only when emitting its final stderr error group or stdout
text explanation. Caches retain ordinary data, not styled transcripts.

The launcher accepts `--color=auto|always|never` immediately after a supported core
command, before other options. Repeated leading colour options use the last value;
invalid modes fail with status 2. Parsing stops before operands and program
arguments. Command-prefix placement also preserves the managed dispatcher's ability
to identify core commands. No application command-name or argument protocol changes.

Automatic mode requires a recognised ANSI-capable TERM, no NO_COLOR variable and
a terminal on the actual output stream. Empty NO_COLOR suppresses automatic colour.
`always` overrides environment/capability detection for these human reports;
`never` suppresses colour. See the [user contract](../../guides/TOOLCHAIN.md#diagnostic-colours).

There is no existing console terminal-query API. This slice uses private native
entry metadata rather than introducing a new language intrinsic or public stdlib
API: `src/vm/main.c` refreshes `PANACKELTY_STDOUT_TTY` and
`PANACKELTY_STDERR_TTY` from the process descriptors before the environment snapshot.
A redirected subprocess cannot inherit its parent's verdict. Failure to set a
metadata value removes it and therefore disables automatic colour. Embedded callers
without metadata default to plain automatic output. `PANACKELTY_COLOR_MODE` is a
private launcher-to-compiler setting; the public control is the command option.

Styling uses red/bold for error labels and carets, cyan/bold for diagnostic headers
and explanation labels, no background colours, and a reset after each styled
segment. Labels/carets carry meaning without colour. Source excerpt bytes, tabs,
Unicode, indentation and report values are preserved. Automatic colour never
filters arbitrary stdout/stderr: user programs, JSON, bytecode, source maps,
package messages, native VM errors and the interactive explorer are untouched.
Machine-output producers do not call the styling functions, even under `always`.

VS Code's Check project captures both output streams. Native detection therefore
keeps its existing plain-header parser contract. Its real-compiler fixture now
reads the tested toolchain version instead of hardcoding alpha.19, which previously
caused alpha.20 project preparation to fail before exercising compiler diagnostics.
The fixture explicitly rejects presentation escapes. No extension implementation,
version bump or Marketplace release is required.

## Focused validation

`sh tests/diagnostic_colours_check.sh` builds the native runner, candidate compiler
and package coordinator needed by the real installed project checks. It runs:

- 19 policy/format assertions, including forced and automatic modes, unsupported
  terminals, NO_COLOR, machine-mode suppression, Unicode, spacing and resets.
- Real public-command checks for identical plain diagnostics, styled/plain text
  equivalence after removing SGR, invalid options, last-option precedence,
  untouched source/saved program arguments, user stdout/stderr and JSON, and
  identical compiled bytecode across colour modes.
- Real PTY checks for terminal output, NO_COLOR (including empty), unsupported
  terminals, explicit overrides and independently redirected stdout/stderr.
- The existing six diagnostic-display and 123 explanation assertions through an
  installed candidate layout with spaces in its path, with exact expected output.
- Six VS Code Check project tests, including actual type/syntax/import failures,
  Unicode column conversion and success through manifest preparation, plus the
  existing runtime-command/parser unit tests. The separate opt-in real runtime
  contract remains skipped; unchanged runtime implementation evidence is reused.
- Workflow contracts for an exclusive Linux/macOS `diagnostic_colours` route.

No full verification, compiler inference change, bytecode format change, seed
refresh, browser publication or extension publication. Plain mode returns the
original text without scanning it for styling. Colour is applied once at output;
there is no additional compiler pass or process. No startup/performance gain is
claimed. Terminal rendering is verified through PTY transcripts and exact SGR
placement; colours use user-configured palettes, not an asserted visual contrast
ratio on every theme.

## Delivery boundary

The implementation is tested with `build/compiler/candidate.bc` in a real installed
layout. The checked-in bootstrap and stable installation remain alpha.20. A release
containing this feature must refresh the compiler seed and package it with the
native runner providing terminal metadata; mixed old/new installations are not a
publication claim. This follows the existing candidate-development/release route.

## Owner acceptance, 31 December 2026

The owner accepted the selected first scope: compiler-driver errors and
non-interactive text explanations. GI#555 is complete for that scope, implemented
on `next` through PR #1008 and not yet released.

The visual review used real candidate output for a Str-to-Nat binding mismatch,
an unknown local name and the existing booking explanation. The explanation
distinguishes the proved `seats - 2` from the unproved `credit - 50` under a
`credit >= 25` guard. Rendered dark/light examples preserved the emitted colour
codes, with long paths shortened only in the pictures. All four styled/plain
transcript pairs matched after removing ANSI codes.

Product source was unchanged from the accepted test revision `efd7c141`.
[Focused hosted acceptance](https://github.com/sproates/panackelty/actions/runs/52737648594)
passed on Linux and macOS; the installed-command, PTY, plain-output, bytecode and
VS Code evidence above is reused. This completion update needs documentation
checks only. No full verification ran.

Help, status, package messages, native VM failures and interactive-explorer
styling remain optional, unselected follow-ups, not outstanding acceptance gates.
Compiler-seed preparation and publication belong to a future release. The previous
individual alpha.18 allocation is superseded by the future-alpha grouping.
Existing website handover remains applicable at release; no live page or article
changes are needed for this acceptance record.
