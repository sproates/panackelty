# File discovery, processes and a tiny build tool

RM#88 / GI#167, RM#89 / GI#168 and RM#90 / GI#169. Completion takes effect on
validated integration of this batch into `next`. This delivers the three retained
demonstrations, not a general glob library, incremental build system or new host API.

The [developer-tools project](../../../examples/tools/developer_tools/README.md)
declares one installable command, `dev-tools`, with `find`, `run` and `build`
operations. Its [guide](../../guides/DEVELOPER_TOOLS.md) contains complete commands,
expected output, matching rules, limits and failure behaviour. Existing simple
file/process recipes remain useful and unchanged.

## Acceptance

| Demonstration | Delivered behaviour | Focused evidence |
| --- | --- | --- |
| Configurable discovery | Relative case-sensitive `*`, `?`, whole-component `**`; include/exclude and directory pruning; sorted regular-file results; explicit symlink/error/limit policy | Exact results include root/nested/hidden/Unicode names, skip generated trees and link cycles; empty result, missing/symlink root, malformed pattern and file/entry/depth boundaries |
| Subprocess execution | Explicit executable/argv/environment/stdin/cwd; separate stdout/stderr; exit versus signal/launch failure; bounded runtime/capture | Input round trip, literal shell-looking argument, status 7, stderr, missing executable, invalid UTF-8, signal, output overflow and timed-out child no longer alive |
| Tiny build tool | Compose discovery and subprocesses; deterministic relative output mapping; serial full rebuild; atomic replacement of each successful output | Clean/repeat/changed input, exact bytes/reports, failed command preserving old output, input/output overlap, unsafe destination/parent, warnings and exact input-byte boundary |

`tests/developer_tools.sh` runs complete source and verified saved-bytecode
journeys, a pure pattern fixture, and package/relocation acceptance. Additional
limit/error cases use the same verified saved artifact. Registered once through
`tests/async_stdlib.sh`; it can be run independently after the ordinary CLI/package
prerequisites are built. No compiler/runtime implementation changes are needed.

The first build deliberately rebuilds all selected files, as permitted by GI#169's
acceptance. A repeat succeeds with the same deterministic report. No timestamps
or incomplete dependency fingerprints masquerade as an incremental cache.
Output directories must be separate from the input root; unmatched older outputs
are retained. Per-file publication preserves earlier successes on a later failure.
The example assumes a stable local tree, not adversarial concurrent filesystem
mutation. It uses existing process cleanup contracts rather than adding background
workers or cancellation machinery.

## Review and validation scope

Primary review covers wildcard state progression, whole-component matching,
exclusion-before-traversal, deterministic output, limits, argument boundaries,
process termination and preservation of existing outputs. Library interfaces were
checked against source; compilation and focused tests exercise the resulting code.
This is an example-only batch with mechanical functional registration and docs;
it does not justify the full compiler/bootstrap suite. Hosted checks remain the
integration gate. No cross-platform release-artifact acceptance is claimed from
the local run.

## Release and remaining work

The example manifest follows the current development VERSION. Alpha.17 release
preparation must update its exact toolchain pin/lock with the other development
examples. The pack/relocation test proves portable project contents; official
published-runtime installation is still a release gate. No stable local toolchain
or live website changes in this batch.

GI#166's independent typed HTTP exchange remains separate. The
[release-readiness checklist](../../releases/ALPHA17_RELEASE_READINESS.md) retains
ergonomics/concurrency guide work, startup acceptance and package/publication gates.
Website follow-up: at alpha.17 promotion, include this guide and the application
entry in practical-tool navigation using the matching release pin. The website
maintainer owns rendering, preview review and publication; no article changes are
part of this delivery.
