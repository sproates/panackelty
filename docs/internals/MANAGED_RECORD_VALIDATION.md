# Generation-record validation experiment: rejected

The bounded experiment moved repeated text-record policy
checks into one call to the existing self-hosted package tool. This followed the
permission batching integrated in PR #932. It does not remove any generation
validation boundary or change selection, locks, invocation lifetimes or cleanup.

**Decision, 20 December 2026:** do not ship the helper. It reduced counted utility
processes and improved small-application samples, but made validation of a valid
dense registry substantially slower. The experiment meets the agreed stop
condition. Product code, tests and workflow configuration are restored to PR #932;
only this evidence and programme-status documentation remain. No unused helper,
size-dependent fallback or new VM optimisation work is introduced.

## Evaluated boundary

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

## Results and disposition

Apple M5 Pro, macOS 26.5 arm64, 20 December 2026. The experimental implementation
and fixtures are retained in Git history at
`b2abce74d6b0c1bff5918bab21ad51bb8f233b72`, not in the delivered product tree.
Baseline adapters came from `7d8b36a50e7184a23fea4b4c97eebfddc612619b` (PR #932).
Both packaged sides used the same newly compiled package bytecode, so additional
module loading cost was present on both sides; only the candidate called the new
operation. The baseline substituted `manager.sh`, `entry-library.sh`,
`applications.sh` and its generated `application-driver.sh` in disposable staging.

Functional comparison, grouped permissions, installed generation publication,
protected installation/lifetimes and migration passed locally. The comparison
included exact scalar/registry bounds, protocol 2/3, newline rules, leading-zero
slots, malformed text, duplicate commands, raw-byte digests, unsafe metadata and
partial/extra output. Independent review found no implementation blocker and
agreed that the measured regression warranted rejecting the change.

All performance commands ran serially after validation, with warm caches and
five samples. Ordinary host scheduling was uncontrolled; tiny/asset baselines
preceded candidates and their ranges overlap. Dense measurements alternated
shell and helper within each pair. These are observations, not portable speed-up
guarantees or agreed acceptance thresholds.

| Operation | Existing median | Experimental median |
| --- | --- | --- |
| Tiny named invocation | 0.49 s | 0.35 s |
| Asset-rich named invocation | 0.91 s | 0.63 s |
| Dense registry validation, 10,000 commands | 0.073 s | 1.197 s |

Raw samples, seconds:

- Tiny existing: 0.57, 0.52, 0.42, 0.43, 0.49.
- Tiny experimental: 0.70, 0.41, 0.35, 0.35, 0.35.
- Assets existing: 0.98, 1.44, 0.91, 0.82, 0.60.
- Assets experimental: 0.63, 0.50, 0.64, 0.55, 0.73.
- Dense existing: 0.073, 0.105, 0.069, 0.070, 0.075.
- Dense experimental: 1.176, 1.197, 1.209, 1.205, 1.193.

The asset workload adds one 8 MiB file and 256 small files to the tiny application.
The dense registry contains 10,000 distinct rows of
`commandN app.A123 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef`,
each LF-terminated, for 858,890 bytes. A separate correctness fixture pads a
1,000-command registry with legal leading spaces to exactly 1,048,576 bytes and
tests refusal at one byte over the limit. Dense and padded fixtures exercise
different parsing/duplicate-tracking costs.

The candidate reduced counted utilities from 232 to 163 for both named-invocation
workloads. This count excludes shells, supervisors and VMs, including the three
additional helper invocations. The dense helper's user CPU time was 1.147–1.190
seconds versus 0.030–0.039 seconds for the shell route. That is enough evidence
to reject this implementation; it does not isolate the cost to a particular VM,
collection or parser operation and does not establish a general language limit.

To reproduce, use the experimental revision above in an isolated checkout,
build the normal installed-acceptance prerequisites and run serially:

```sh
PANACK_RECORD_PROFILE=1 sh tests/manager_records.sh
PANACK_PROFILE_BASELINE=7d8b36a5 sh tests/managed_launch_profile.sh
sh tests/managed_launch_profile.sh
PANACK_PROFILE_ASSETS=1 PANACK_PROFILE_BASELINE=7d8b36a5 sh tests/managed_launch_profile.sh
PANACK_PROFILE_ASSETS=1 sh tests/managed_launch_profile.sh
```

The first command uses the shell's `time` around complete generation validation;
the launch fixture uses `/usr/bin/time -p`. The launch fixture's standalone
`generation-verify` operation still calls the bootstrap shell validator on both
sides, so it is not a measurement of the helper and is not used to support the
decision. Overlapping operations must not be added or subtracted as phase costs.

PR #932's permission batching remains the shipped implementation. Startup
acceptance stays open. Any further process-reduction proposal needs a separate
bounded design and must include both small and dense registries from the start.
This experiment changes no public command or website guidance; alpha.17 release
gates and website publication timing remain unchanged.
