# Practical I/O and resource handling

Use these examples when a program needs to accept real input, preserve a filesystem
boundary or clean up after a failed operation. Each is complete source you can run
and adapt. The first B3 batch builds on the language/data lessons and the site-audit
application; it doesn't complete the remaining HTTP, subprocess or concurrency
curriculum.

The sources use the native alpha.20 APIs. New and migrated examples are on `next`,
not in a newly published release. Commands below assume the repository root and
its `./bin/panack`; `panack run --project` prepares declared dependencies normally.
There is no bootstrap-root setting or internal-package import to copy.

## Start with a complete input-to-output workflow

The [text-report project](../../examples/io/text_report/README.md) accepts stdin or
a file beneath a chosen root, reports byte/scalar counts as JSON, and optionally
publishes a report directory. Its README fixes the command and exit contract.

```sh
printf 'Aλ🙂' | ./bin/panack run --project examples/io/text_report/panack.json stdin
TEXT_REPORT_LABEL='' ./bin/panack run --project examples/io/text_report/panack.json stdin < /dev/null
```

The first report contains seven bytes and three Unicode scalars. The second has
an empty label and zero counts. An absent variable instead gets the default label
`input`. `Option` carries that distinction; an empty string need not mean missing.
Use the `/async` environment import from an async entry point and await the lookup.

The command validates arguments and label bounds before reading. Stdout contains
the report; diagnostics go to stderr. This makes redirected output usable without
having to remove progress messages. `--help` succeeds without reading stdin.

## Read chunks without mistaking them for characters

[The input module](../../examples/io/text_report/src/input.panack) reads until
`Ok(None())`, the console API's EOF value. `Ok(Some(chunk))` is data even when the
chunk is smaller than the requested read size. A read can split a UTF-8 character,
so decoding each chunk independently would reject otherwise valid input.

The example checks the total byte budget before appending a chunk, then decodes
once. Its 4096-byte limit makes this simple buffering strategy reasonable. A
larger streaming tool needs a deliberate buffering/decoding policy; removing the
limit isn't that policy. The checks cover empty input, the exact limit, one byte
over it, malformed UTF-8 and a two-byte character crossing the 512-byte boundary.

For the smallest standalone form, use
[async_console_input.panack](../../examples/async_console_input.panack). It prints
a scalar count and shares the same EOF and total-limit model. Neither example
counts graphemes or promises a line-oriented interactive prompt.

## Keep filesystem confinement explicit

`file ROOT RELATIVE` uses `confined.read(root, relative, 4096)`. A lexical Path
represents a name; joining strings or paths does not establish what a symlink
will resolve to. The confined operation enforces the actual read boundary.

Try a regular file beneath a temporary root, then a missing file, a `../` path
and a symlink leading outside it. Successful input uses the same decoder and
report code as stdin; refusal must not produce a misleading successful report.
The example is one bounded read, not an atomic snapshot of a changing tree.

For several operations tied to a particular directory identity, read the
[confinement guidance](ASYNC_INPUT_AND_FILES.md#confinement-is-an-operation-not-a-string-prefix)
and the public API contract before extending the example.

## Save a result before cleanup

[async_temporary_note.panack](../../examples/async_temporary_note.panack) owns a
new temporary file. It saves the write/read result, attempts removal, then returns
the original outcome or combines it with a cleanup failure. Propagating the
write/read error immediately would skip that removal.

This is ordinary `Result` control flow. There is no finally block or exception
mechanism, and no promise that application cleanup runs after process termination.
Keep ownership local: this example removes only the exact temporary file it created.

[async_publish_note.panack](../../examples/async_publish_note.panack) extends the
same pattern to a staged directory and confined read. Its successful demonstration
removes the published file and directory because they are temporary example data.
The text-report project deliberately leaves successful output for its caller.

## Publish, then transfer ownership

[The publication module](../../examples/io/text_report/src/publication.panack)
separates acquired-stage work from cleanup. A helper writes and publishes; its
caller saves that Result. On failure it attempts `discard`, retaining an extra
cleanup error instead of hiding the original. On success the stage has been
consumed and must not be discarded.

The mode is `staging.PublishMode.CreateOnly()`. An existing destination causes a
failure without replacing its contents. The focused test checks both the saved
report and the absence of an abandoned stage after refusal. It also exercises an
invalid destination name and a missing parent.

Publication and later output are different operations. A broken stdout cannot
undo an already published directory. The Linux check sends stdout to `/dev/full`
and verifies both the nonzero exit and the retained report. The guide and exit
contract make that partial-success state visible to callers.

The [shared application distribution helper](../../examples/html/prepare_application.panack)
is a larger use of the same public staging APIs: copy bounded package sources,
write in chunks, publish create-only, and clean up an unsuccessful stage.

## Parse and query saved HTML through public handles

These formerly internal examples now declare the public HTML package in their
project manifests:

| Task | Canonical project | What to notice |
| --- | --- | --- |
| Extract a title and links | [Saved page](../../examples/html/extract_saved_page/README.md) | Public element handles, namespace filtering, recovered tree order and diagnostics |
| Select specific elements | [Query saved page](../../examples/html/query_saved_page/README.md) | `select`, checked text extraction, attributes and invalid selectors |
| Parse a context-dependent snippet | [Fragment](../../examples/html/extract_fragment/README.md) | Explicit context, fragment-owned selection and diagnostics |

All read bounded UTF-8 files. They retain the existing fixture transcripts,
including omitted wrappers, malformed markup, foreign content and inert templates.
Public selection replaces direct access to parser nodes and query indices. Query
and extraction errors are resolved before printing the collected output.

A selector supplied as a selector is intentional syntax. A user-supplied literal
ID is different: use the [dynamic-ID example](../../examples/html/extract_by_id/README.md)
and `html.identifier` rather than interpolating it unescaped into selector syntax.

## Coverage and checks

This batch assesses ten learning units, not ten new source files:

| Unit | Behaviour and source |
| --- | --- |
| B3-01 | Arguments, help, output channels and exit policy: text-report main |
| B3-02 | Missing/empty environment and bounded values: text-report main |
| B3-03 | EOF, byte budgets and checked UTF-8 across chunk boundaries: input module and console example |
| B3-04 | Lexical paths versus confined file reads: input module |
| B3-05 | Temporary-file ownership and preserving results across cleanup: temporary-note example |
| B3-06 | Create-only staging, consumption and failure cleanup: publication module and publication-note example |
| B3-07 | Failure after committed publication: text-report output policy |
| B3-08 | Saved HTML extraction and namespaces: saved-page project |
| B3-09 | Checked selection and element text: saved-query project |
| B3-10 | Context-aware fragments: fragment project |

Run `sh tests/practical_io_examples.sh`. It checks source and saved execution,
expected failures, retained example transcripts and the migrated HTML contracts.
Unchanged compiler, parser, crawler and native resource conformance evidence is
reused. Full verification is not part of this batch. Subsequent application deliveries and
the [composition lessons](COMPOSITION_EXAMPLES.md) now cover subprocesses, HTTP,
supported concurrency and compression. Independent newcomer replay remains B5.

Continue with [configured developer tasks and subprocess lessons](DEVELOPER_TASKS.md)
for literal launch inputs, ordered work, child failures and bounded capture.
