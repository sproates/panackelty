# Bounded bytecode fuzzing

This opt-in harness decodes arbitrary bytes, verifies successfully decoded
programs and frees the result. It never executes bytecode or calls host effects.
The linked VM library supplies ownership helpers, not an execution path.

Use LLVM Clang with libFuzzer, AddressSanitizer and UndefinedBehaviorSanitizer.
Apple's bundled Clang may omit libFuzzer; on this Mac use Homebrew LLVM:

```sh
make FUZZ_CC=/opt/homebrew/opt/llvm/bin/clang fuzz-bytecode-smoke
make FUZZ_CC=/opt/homebrew/opt/llvm/bin/clang fuzz-bytecode-campaign
```

On Linux use `FUZZ_CC=clang-18` with the matching compiler-rt package.
Ordinary native curl, OpenSSL and zlib build dependencies still apply.
`make native-fuzz-replay` needs only the normal C compiler. It replays all
148 independent valid/malformed hex fixtures from `tests/fixtures/vm_contracts`
and empty input. `sh tests/fuzz/contracts.sh` checks corpus and runner behaviour.

The smoke runs for ten seconds and the manual campaign for 600 seconds, plus
bounded startup and finalisation. Seed 164 fixes the mutation seed; compiler,
platform, scheduling and sanitizer differences can still change the trajectory.
The 2 MiB input cap covers the decoder's 1 MiB text payload plus framing and
all seeds. It deliberately does not cover every supported 16 MiB artifact.
Each input has a five-second timeout. A 256 MiB individual allocation cap and
1 GiB RSS cap bound amplification from forged counts while allowing the observed
sanitizer overhead. Resource-limit findings need triage, just like crashes;
these campaign bounds are not language or decoder contract limits.

Each run writes logs, source/binary/seed hashes, parent revision, dirty status,
compiler version, bounds and exit status below `build/fuzz-runs/run.*`.
Preserve this directory before `make clean`; use `FUZZ_OUTPUT_DIR` to select
an evidence directory outside the build tree. The workflow uploads it even on
failure. The manual workflow input selects the ten-minute campaign; dependency
PRs use only the short smoke. Normal development CI restrictions still apply.

Replay a finding with the same instrumented binary:

```sh
UBSAN_OPTIONS=halt_on_error=1 build/fuzz/vm/fuzz_bytecode -runs=1 PATH_TO_FINDING
UBSAN_OPTIONS=halt_on_error=1 build/fuzz/vm/fuzz_bytecode -minimize_crash=1 -max_total_time=60 -timeout=5 -rss_limit_mb=1024 -malloc_limit_mb=256 -exact_artifact_path=build/minimal.bc PATH_TO_FINDING
```

Keep the original finding and metadata. Turn any confirmed defect into a fixed
regression with an explicit expected result, repair it and rerun acceptance.
A successful bounded campaign establishes harness evidence, not security or
exhaustive input coverage. LeakSanitizer availability varies by platform; Linux
sanitizer validation supplies leak checking where Apple silicon does not.
