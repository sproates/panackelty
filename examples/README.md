# Examples

For timing, HTTP stream/body ownership, bounded gzip and diagnostic repair, see the
[composition lessons](../docs/guides/COMPOSITION_EXAMPLES.md).

Start with the [task-oriented catalogue](../docs/guides/EXAMPLES.md) to find a
pattern by the job you want to do, including prerequisites and known teaching gaps.

The [language/data learning path](../docs/guides/LANGUAGE_DATA_EXAMPLES.md) covers
24 checked units, including small JSON, error-recovery, exact-price and collection
programs. It links the canonical source and explains what to try next.

This directory is the single home for user-facing Panackelty example programs.
Run any example from a repository checkout with:

```sh
./bin/panack run examples/fizzbuzz.panack
```

The same directory is included in release archives. From the extracted
`panackelty/` directory, run it with:

```sh
./bin/panack run examples/fizzbuzz.panack
```

Standalone and namespace examples are exercised by the functional runners from
source and compiled bytecode. Namespace support modules are compiled and run
through their example entry. Their expected output is kept separately under
`tests/functional/expected/examples`. Project examples use their documented
focused source/saved suites; developer-tools acceptance is registered below.

## Complete tool and service projects

The [typed HTTP services](network/typed_http/README.md) provide a separate
two-process example with explicit request/response contracts, error handling and
source/saved/relocated acceptance in `tests/typed_http.sh`.

[Developer tools](tools/developer_tools/README.md) combines configurable recursive
file discovery, explicit subprocesses and a tiny build loop. It declares the
installable `dev-tools` command and has focused source/saved, packing/relocation
and failure acceptance in `tests/developer_tools.sh`, registered in the functional
suite. See the [guide](../docs/guides/DEVELOPER_TOOLS.md) for complete usage.

## Practical API recipes

The [API recipes guide](../docs/guides/API_RECIPES.md) explains complete, tested
programs for strings/bytes, persistent collections, test reporting and native
filesystem/process failures. Start with `strings.panack`,
`collections_and_bytes.panack`, `testing_report.panack` and `host_failures.panack`.
The guide also links ten standalone worked tasks, including infinite streams, vote counting, UTF-8 decoding,
boundary tests, recursive file searches, temporary-file cleanup and piping text to a process. The native
recipes require a writable directory or the named POSIX executable.
`testing_report.panack` deliberately reports one failure to demonstrate the
returned failure count; its process succeeds when that expected count is observed.

The [validated dispatch example](validated_dispatch.panack) checks retry
configuration and request labels. Its [walkthrough and migration guide](../docs/guides/VALIDATED_DOMAIN_TYPES.md)
shows how to handle successful values and report every failed rule.

## Async standard library

Use the matching native alpha.20 toolchain and library for this catalogue baseline.
These APIs were introduced before alpha.20; they are no longer development-only.
Each has a source/compiled-bytecode transcript check.

| Program | Demonstrates |
| --- | --- |
| [async_console_input.panack](async_console_input.panack) | Bounded input until EOF and checked UTF-8 |
| [async_publish_note.panack](async_publish_note.panack) | Create-only stage publication, confined reads and cleanup |
| [async_digest.panack](async_digest.panack) | Chunked SHA-256 and consuming a context safely |
| [async_gzip.panack](async_gzip.panack) | Bounded decompression, chunk consumption and explicit cleanup |
| [async_timing.panack](async_timing.panack) | Monotonic clock reads and a suspending timer through one time import |
| [async_temporary_note.panack](async_temporary_note.panack) | Bounded file reads, checked UTF-8 and cleanup after success or failure |
| [async_pipe_input.panack](async_pipe_input.panack) | Explicit subprocess input/environment/limits and termination handling |

Run with `./bin/panack run examples/async_timing.panack`, substituting another
filename as needed. The temporary-note example needs a writable current directory;
the subprocess example needs `/bin/cat`. The console example waits for EOF;
its default test has empty input, with separate fixtures for non-empty input,
invalid UTF-8 and the total byte limit. See the
[stdlib reference](../docs/reference/STANDARD_LIBRARY.md) and
[migration guide](../docs/guides/STDLIB_MIGRATION.md).

## VM walkthroughs

The [VM execution guide](../docs/guides/VM_GUIDE.md) includes disassembly and recorded
execution states for these small programs:

| Program | Demonstrates |
| --- | --- |
| `vm_arithmetic.panack` | Operand order, intermediate stack values, and local storage |
| `vm_branch_call.panack` | An isolated call frame, comparison, conditional jump, and return |
| `vm_loop.panack` | A half-open range, iterator state, accumulator, and backward jump |

## Algorithms

| Program | Demonstrates |
| --- | --- |
| `palindrome.panack` | Two-pointer string comparison without reversing the string |
| `fizzbuzz.panack` | Conditional logic and a half-open range |
| `fibonacci.panack` | Recursive Fibonacci with a persistent memo map and an iterative solution |

The palindrome test compares Unicode code points exactly. It does not remove
spaces, punctuation, or differences in letter case before comparing.

## Project Euler

| Program | Problem and approach |
| --- | --- |
| `euler001.panack` | Multiples of 3 or 5, recursively |
| `euler001_iterative.panack` | Multiples of 3 or 5, with a loop |
| `euler002.panack` | Sum even Fibonacci terms below four million |
| `euler003.panack` | Largest prime factor by trial division |
| `euler004.panack` | Largest palindromic product of two 3-digit numbers |
| `euler005.panack` | Smallest multiple using greatest and least common divisors |

## Language features

The other programs focus on individual language features:

- `generic_functions.panack` — generic calls, library helpers, explicit empty-array
  types, receiver-first syntax, and recursion
- `decimal.panack` — exact decimal arithmetic
- `guards.panack` — guarded domain types
- `callables.panack` — named pure function values and array `map`/`reduce`
- `collections_and_bytes.panack` — persistent arrays, maps, sets, byte buffers, stable sorting and suffix filtering
- `lexer_foundation.panack` — records, enums, strings, and lexer-style scanning
- `option_result.panack` — generic tagged unions and exhaustive matching
- `strings.panack` — Unicode indexing and interpolation

## Type-owned methods

These `impl` examples are included in the alpha.20 baseline. See the migration guide for historical syntax changes.

| Program | Demonstrates |
| --- | --- |
| [owned_methods.panack](owned_methods.panack) | An Inventory with its own `get`, `put` and `add` methods, Map operations inside those methods, chaining and preservation of previous values |
| [generic_methods.panack](generic_methods.panack) | A generic Box, receiver and method type inference, pure callbacks through `.call()`, and mapping from a number to text |

```sh
./bin/panack run examples/owned_methods.panack
./bin/panack run examples/generic_methods.panack
```

`Inventory.put` and `Map.put` share a spelling but select different declarations
from their receiver types. `self` is the current receiver. Generic methods use
the same dot syntax; `Box.map` infers its result type from the callback.
See the [migration guide](../docs/guides/METHOD_MIGRATION.md) for the final syntax
and removed compatibility APIs.

## Namespaces

These examples use the currently checked namespace subset and are exercised
from source and saved bytecode by the functional suite:

| Program | Demonstrates |
| --- | --- |
| `namespaces/trip_planner/main.panack` | A multi-file itinerary that combines route, weather, and budget modules through aliases and selected imports; only the entry module starts the program |
| `namespaces/twin_sensors/main.panack` | Two modules with distinct, same-named `Reading` record types and qualified type references |
| `namespaces/public_api/main.panack` | A consumer using a public API facade that re-exports a declaration backed by a private helper |

Each namespace example is self-contained in its directory. Run the trip planner
from the repository root with `./bin/panack run examples/namespaces/trip_planner/main.panack`;
use the corresponding `main.panack` path for the other examples.

## Networking

See the [network examples guide](network/README.md) for TCP exchanges and finite
HTTP applications, including ordinary and contextual routed servers. For serving a directory, use the [static HTTP server](../tools/http-server/README.md).
The one-client HTTP example is a regression fixture, not a long-running application template.

## Site audit

The [site-audit application](html/site_audit/README.md) reports failed pages,
redirects and missing metadata using public HTML/crawl APIs. It supports bounded
concurrent work, text/JSON reports and installation as `panack site-audit`.
It is available in the development source tree; see its guide for the
self-contained distribution and focused checks.

## Adding an example

Add a matching `.stdout` file under `tests/functional/expected/examples/`, then
update the example count in `tests/runner/main.panack` and the ordered example
list and transcript total in `tests/functional/cases/runner_smoke/main.panack`.
Update the matching mutation counts and totals in `tests/fixture_inventory_test.sh`.
Run `sh tests/fixture_inventory.sh` for immediate bookkeeping feedback and
use the runner's `--example NAME` selection for source/saved transcript checks.
Select additional checks for the behaviour changed; a new example alone does not
require a whole-project run. See the [preflight contract](../tests/README.md#fixture-inventory-preflight).

The [HTTP playbook](../docs/guides/HTTP_PLAYBOOK.md) walks through the routed server examples, including [explicit listener shutdown](network/http_server_lifecycle/README.md).

The [State counter](state/README.md) combines a pure anonymous
transform with a closure retaining a cell, without HTTP. The network guide includes
equivalent [closure](network/http_state_closure/README.md) and
[contextual](network/http_state_contextual/README.md) request-count/uptime services.

## Practical I/O

The [text-report project](io/text_report/README.md) combines bounded input,
confined reads, environment values and create-only report publication. The
[worked guide](../docs/guides/PRACTICAL_IO_EXAMPLES.md) also covers explicit
resource cleanup and the migrated public HTML examples.

For native concurrent commands, see [process workers](concurrency/process_workers/README.md):
explicit process settings, independent joins and cancellation ownership. This
example requires the development PW4 implementation, not the current release.
