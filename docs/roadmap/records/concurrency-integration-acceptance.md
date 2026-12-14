# Concurrency after development integration

[PR #808](https://github.com/sproates/panackelty/pull/808) merged into `next`
at `1a05644e65f6f8e7265019d3052b024113c3cee6`. Its tree matches the
[checked head](https://github.com/sproates/panackelty/actions/runs/49187449566)
`2b3d7da186c36adbc3b246637dff223cab0af145`. Both the post-merge
[Check](https://github.com/sproates/panackelty/actions/runs/49187871195) and
[bytecode fuzz](https://github.com/sproates/panackelty/actions/runs/49187871175)
runs passed.

At this checkpoint v9 remained the default. [PR #810](v10-default-performance.md)
later switched the development launcher to v10. The merge build failed to compile 17 of the 61
examples with typed output. The [follow-up](#example-follow-up) resolves
the observed failures.
The owner subsequently [accepted the measured costs](v10-default-performance.md#recommendation). The [compiler trials](compiler-performance-recommendation.md) have ended.

## Rebuilding and switching back

Starting with the verified `bootstrap/compiler-v9.bc`, compile
`src/compiler/main.panack` with `./panack-vm run <previous.bc> compile`,
using the checkout as bootstrap root and its standard library and VM.
Use each output as the next compiler. Leave the cache unset. Run
`panack-vm check` on every output, check the typed disassembly header and
compare the files within each format byte for byte.

| Successive outputs | Writer setting | SHA-256 |
| --- | --- | --- |
| Rebuilt seed | Unset | `566057802076dca97721e025ca53e3a07e09e2ec3df668b37451af961da9f678` |
| Three consecutive typed builds | `PANACKELTY_EXPERIMENTAL_TYPED=1` | `58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623` |
| Third typed compiler writing v9 | Unset | Same as checked-in seed |

The rebuilt seed and third typed compiler each passed all six cases in
[the writer harness](../../../tests/unit/harness/typed_writer.sh) using
`PANACK_TEST_COMPILER`. They and the rollback compiler produced identical
files per format for the hello-world fixture (v9 and v10) and the
[worker application](../../../tests/fixtures/workers/application_completion.panack)
(v10).

With the input directory moved aside, an absent standard library and an
unrelated working directory, the merged VM checked all three files and ran
both hello-world versions with exact output. The retained `d5bbd969` VM
ran v9 and rejected the v10 worker with `unsupported bytecode version`.
The merged `build/vm/test_modules worker-application` runner passed the
saved worker's completion checks and all ten file-backend cases.

## Example coverage

Enumerate tracked entry points with
`git grep -lE '^(async )?main\(' -- 'examples/*.panack'`. Use the isolated
launcher layout from the writer harness with `PANACKELTY_COMPILE_CACHE_DIR=`.
Compile the 53 standalone files directly and the eight network applications
with `compile --project` and their checked-in manifests. Check the format
bytes at offset 9 and run `panack-vm check` on every successful output.
This tests compilation and verification only. No example services were started.

The rebuilt seed wrote 61 valid v9 files. With typed output enabled, both
compiler builds accepted the same 44 inputs and produced matching SHA-256
digests for each pair. Both rejected the same 17 inputs.

| First reported obstacle | Count | Examples |
| --- | ---: | --- |
| Unsupported async native | 10 | async_digest, async_temporary_note, async_timing and all seven network projects named `http_*` |
| Missing typed `host_decode_utf8` | 6 | async_console_input, async_gzip, async_pipe_input, async_publish_note, decode_message and read_temporary_note |
| Local `read_file` collides with the native name | 1 | network/esi_includes |

To identify the async operation, a separate copy of the compiler appended
`native` to the generic error in the `BodyCore` await branch of
[the typed writer](../../../src/bytecode/typed_body_codec.panack).
Rebuilding that copy with the seed and rerunning the ten failures identified
`host_exit_async` in every case. The counts above come from unmodified builds.
Later failures may be hidden by the first rejection.

## Original follow-up plan

Start with `async_timing` and `http_state_closure`. Preserve the
[existing exit behaviour](../../../src/vm/execute.c) for invalid statuses,
embedded execution and active HTTP services. Check that code following exit
cannot run. Then cover valid and malformed UTF-8 with `decode_message` and
distinguish local declarations from native operations in `esi_includes`.
Repeat the corpus after each change. Keep these compatibility checks separate
from accepting the cooperative worker design or approving a default switch.

## Example follow-up

Repeating the same exercise with the refreshed v9 seed and its v10 self-build
gave 61 successful compilations in each of three runs. The v9 control passed,
both typed runs passed verification, and the two sets of typed file digests
matched entry by entry. These are compile and verification results. The
runtime tests below exercise selected behaviours.

* Async exit now uses the existing VM dispatch. Tests cover statuses 0, 255
  and 256, nested invocation and exit while an HTTP listener is active.
* Valid and malformed input exercise the typed UTF-8 result conversion.
* A local function such as read_file keeps its declaration identity even
  when a native operation has the same name. The saved map tests exercise
  both a function reference and native dispatch in one programme.
* Once async exit compiled, both stateful HTTP examples reached a further
  failure in uptime formatting. The writer and verifier now admit the
  existing decimal formatter. A saved programme checks its exact output.

The default writer, bytecode version and cooperative scheduling model
are unchanged.
