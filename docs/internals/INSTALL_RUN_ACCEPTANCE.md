# Install, create and run acceptance

This record tests RM#163 as one author/recipient journey. Functional acceptance
passed locally against the development tree based on `01b2f262` (PR #930), on
20 December 2026. The packaged product sources are unchanged by this acceptance
batch. This is not acceptance of a published alpha.17 release or a clean operating
system installation. The stable local installation remains published alpha.16.

## Reproduce

Build the normal prerequisites, then run `make install-run-acceptance`. The
focused installed-toolchain workflow repeats the journey on Ubuntu 22.04,
Ubuntu 24.04 and macOS 15. Its measurements are observations, not CI budgets.
The test creates and removes its own temporary homes and installations. It does
not install a development build as the user's stable toolchain.

The fixture uses a real packaged development build, the terminal installer with
a local archive/checksum, automatic PATH setup, and a fresh interactive login
shell with a system-only initial PATH. Author and consumer have separate homes.
Application commands use the installed launcher; the source checkout supplies
only fixture/build inputs and assertions. This does not prove absence of build
tools on the host; separate installed-package checks cover that boundary.

## Functional evidence

- A fresh shell discovers `panack` without manual PATH editing.
- `init`, ordinary `run` and frozen repeat execution work in the generated project.
- Packing supplies a recipient with an archive and no handwritten manifest.
- An HTTP project runs the documented stateful service: two requests give counts
  1 and 2 and three decimal places of uptime, using its copied HTTP dependency.
- A separate recipient installs the archive offline and invokes its named command
  from another directory, after the author's working tree is moved away.
- Update changes output; rollback restores it. Repair and invocation work after
  the publisher archives are deleted. A failed update preserves working output.
- An asset-rich application follows the same publishing/install/run path.

The [complete walkthrough](../guides/SHARE_A_TOOL.md) contains the user-facing
commands and the HTTP source. Pinned offline HTTPS reinstallation, remote locked
dependencies, recovery-copy fallback and no-network evidence are covered by the
[merged PR #930 acceptance](APPLICATION_OFFLINE_HTTPS.md).

## Bounded measurements

One local run on Apple M5 Pro, macOS 26.5 arm64, using `/usr/bin/time -p`.
Five sequential warm launches per case; no cold-cache or statistical confidence
claim. Launches include the managed launcher, inherited lifetime protection,
whole-revision integrity verification and the trivial program's output.
Installation includes compilation and the independent recovery copy, but excludes
runtime archive creation and network transfer. Filesystem caches were not cleared.

| Operation | Observed wall time |
| --- | --- |
| Runtime installation, author / recipient | 1.16 / 1.36 s |
| Project creation | 0.29 s |
| First / frozen repeat source run | 0.58 / 0.36 s |
| Small application installation | 1.18 s |
| Update / rollback / intact repair | 1.21 / 1.10 / 0.55 s |
| Small warm launch, median (range) | 0.47 s (0.47–0.67 s) |
| Asset-rich application installation | 2.03 s |
| Asset-rich warm launch, median (range) | 0.61 s (0.57–0.81 s) |

Small launch samples: 0.67, 0.47, 0.57, 0.47, 0.47 seconds.
Asset-rich launch samples: 0.61, 0.61, 0.57, 0.59, 0.81 seconds.
A repeat through the Make target also passed: small launch samples were 0.49,
0.65, 0.50, 0.59, 0.49 seconds (median 0.50), and asset-rich samples were 0.85,
0.82, 0.59, 0.60, 0.62 seconds (median 0.62). Storage results were unchanged.
The asset case adds one 8 MiB file and 256 small files to the same trivial
program. It is a representative bounded fixture, not the maximum supported size.
Direct invocation of each retained VM/bytecode pair printed 0.00 seconds for all
five samples at this timer's display precision. That is not zero execution time
and bypasses management protections; it is a diagnostic comparison, not a supported
shortcut or a recommendation for users.

Allocated storage (`du -sk`) for the active revision was 4,712 KiB for the small
application and 13,924 KiB for the asset-rich one. Each had an equally sized
independent recovery copy, giving pairs of 9,424 and 27,848 KiB. These totals
exclude shared toolchains, older revisions, downloaded archives and temporary
space. Sparse/zero-filled fixture data and filesystem allocation affect these
figures; archive compression size is not representative of arbitrary user assets.

## Decision and remaining gates

The functional journey works, but startup performance is **not accepted**. Roughly
half a second of overhead for a trivial installed command deserves a bounded
follow-up before calling the experience finished. The direct-VM comparison shows
that the managed launch path dominates this fixture; it does not identify which
part of that path is responsible. Do not weaken integrity or lifetime checks to
meet a target. The proposed next performance task is to separate launcher/admission,
verification and execution costs, then choose a targeted change based on evidence.
No new threshold or open-ended optimisation programme is agreed by this record.

Release gates remain signed/notarised package publication, real clean-Mac
Finder/Installer acceptance, and interoperability with published compatible
versions. The test's development build still carries the source VERSION value;
it is not evidence that alpha.16 provides alpha.17 commands. Live website updates
remain gated on alpha.17 publication.
