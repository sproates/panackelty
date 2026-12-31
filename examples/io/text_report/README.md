# Read input and publish a report

This small project joins several everyday tasks: validate a command, read a bounded
message, decode text, build JSON and optionally publish a complete output directory.
It uses the native alpha.20 public APIs. Run from the checkout with `./bin/panack`;
these new examples are development source, not a newly published release.

```sh
printf 'Aλ🙂' | ./bin/panack run --project examples/io/text_report/panack.json stdin
./bin/panack run --project examples/io/text_report/panack.json file /tmp notes.txt
./bin/panack run --project examples/io/text_report/panack.json file /tmp notes.txt --publish /tmp report
```

The first command prints:

```json
{"label":"input","bytes":7,"characters":3}
```

`stdin` reads until EOF. `file ROOT RELATIVE` reads beneath an explicit root using
`confined.read`; an absolute relative argument, parent traversal and symlinks are
refused. The root is a filesystem location, not a textual prefix check. This
example performs one confined read; it does not pin a directory identity across
multiple operations.

Both inputs allow at most 4096 bytes. Stdin chunks are at most 512 bytes and may
split a UTF-8 sequence. Decode the complete bounded message, not each arbitrary
chunk. Empty input is valid, invalid UTF-8 is an error, and `characters` counts
Unicode scalars rather than graphemes or display columns. A short read isn't EOF.
An interactive stdin invocation waits for EOF; it does not stop at a newline.

`TEXT_REPORT_LABEL` supplies the JSON label. Missing means `input`; an empty
value remains empty. Labels may contain at most 128 Unicode scalars. The JSON
encoder handles quotes and control characters. No input text is included in the
report. Usage and label errors reject before input is read.

The optional `--publish PARENT NAME` writes `report.json` in a staged directory,
then publishes it create-only at `PARENT/NAME`. The parent must exist and NAME
must satisfy the staging API's single-component destination contract. The report
is small enough for one staging write; the helper explicitly rejects more than
65536 bytes. Larger publishers should write bounded chunks, as the
[shared application preparation utility](../../html/prepare_application.panack) does.

Publication success consumes the stage. On a write or publication failure, the
helper discards its stage and preserves both the original error and any discard
error. An existing destination remains untouched. Published output belongs to the
caller and is not removed on success. No cleanup block is promised after process
termination; this example handles ordinary returned failures explicitly.

The JSON report goes to stdout after publication. If stdout fails, the directory
has already committed and remains published. Exit status 4 does not mean it was
rolled back. Check the output location before choosing how to retry.

| Exit | Meaning |
| --- | --- |
| 0 | Report written, or help displayed |
| 1 | Input read or UTF-8 decoding failed |
| 2 | Invalid arguments/path syntax or excessive label |
| 3 | Publication failed; original and any cleanup errors go to stderr |
| 4 | Report encoding or console output failed |

`main.panack` owns command/environment/report policy, `input.panack` owns bounded
reads and decoding, and `publication.panack` owns the stage lifetime. This is a
teaching project rather than another application-suite slot. See the
[practical I/O guide](../../../docs/guides/PRACTICAL_IO_EXAMPLES.md) for the surrounding
lessons and `sh tests/practical_io_examples.sh` for focused acceptance.
