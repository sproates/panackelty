# Batched generation-record validation

The next bounded managed-launch improvement moves repeated text-record policy
checks into one call to the existing self-hosted package tool. This follows the
permission batching integrated in PR #932. It does not remove any generation
validation boundary or change selection, locks, invocation lifetimes or cleanup.

## Proposed boundary

For runtime application management, shell retains type, ownership, no-symlink and
mode checks on the generation directory and all required records. The package
helper reads bounded record contents, validates protocol/slot/registry syntax and
checks the existing generation digest over the original bytes in the existing
order. It uses the established standard-library SHA-256 implementation unchanged.
It returns protocol, runtime and previous slot as plain data; callers never eval
or source its output. Shell then validates the referenced runtime directories and
runtime protocol. Every existing call reads again; there is no verdict cache.

The first implementation targets the runtime application adapter only. Stable
bootstrap and installer paths retain their current shell validator, avoiding a
new bootstrap dependency or migration. New and old bootstrap bundles therefore
continue to work with the new runtime. The selected runtime already provides the
VM and package bytecode used by application operations. No new native executable,
package format, version protocol or system dependency is introduced.

Preserve protocol 2 and 3, existing slot grammar (including legacy numeric text),
field byte limits, trailing-newline handling, registry field/duplicate-name rules
and exact digest input bytes. Malformed or unsupported text must fail closed.
Generated records are ASCII; explicitly document any stricter refusal of invalid
text that the shell previously tolerated. Do not silently canonicalise bytes
before checking the recorded digest.

## Acceptance and stop conditions

Differential fixtures compare old shell and package-backed validation on valid
and malformed generations, including protocol 2/3, empty previous slots, bounds,
wrong digests, duplicate commands, symlinks, unsafe modes and missing records.
Installed manager, update/rollback, migration and lifetime suites cover callers.
Compare process counts and tiny/asset timings against PR #932 with identical
packaged bytes except the changed adapter, preserving the actual helper loading
cost. Include a larger registry fixture to detect policy-parser scaling problems.

Keep the change only if it preserves behaviour and reduces process overhead with
useful observed latency. If no useful gain is demonstrated, retain the findings
and stop this implementation experiment. Independent review precedes integration;
startup-performance acceptance and release-only gates remain open.

## Review refinements

The helper is executed with the VM and package bytecode already supplied to the
running application adapter, never with a runtime path read from the candidate.
Shell reads the already-checked bounded protocol record first. For protocol 3 it
checks entry-record metadata before invoking the helper; protocol 2 ignores any
optional entry file as before. The helper receives that expected protocol and
refuses a changed protocol before reading entry contents.

The helper emits a versioned marker and exactly three LF-terminated data lines
(protocol, runtime, previous). A shell transport sentinel is appended only after
successful helper exit, preserving an empty previous line and exposing extra
newlines despite command-substitution trimming. The caller checks every line and
absence of extra data before assigning manager state. No data is evaluated.
Digest input is the original bounded byte buffers; decoded strings are used only
for syntax checks, never to reconstruct bytes for hashing.

All scalar records, including `manager`, retain their existing 256-byte bound;
the registry retains its 1 MiB bound. Scalar parsing removes all trailing LF
characters. Registries accept a final row without LF and reject blank rows.
Leading-zero version components remain valid. NUL and non-ASCII input are
explicitly refused: some system `awk` implementations silently discard NUL, so
that malformed-input behaviour is intentionally stricter and platform independent.
Valid generated records are ASCII and are unaffected.
