# B5: independent installed-user replay

GI#310, 1 January 2027. This follows the [discovery/adaptation replay](idiomatic-b5-replay.md).
An independent agent started from the public catalogue at `41a5e5a9`, using the
current published native alpha.20 toolchain on an already configured Mac. It
followed public sharing, application, ledger and developer-task instructions;
private guidance, implementation tests and earlier replay evidence were excluded.
The primary author investigated and fixed the defect separately.

The selected applications were the exact ledger reconciler and configured
`dev-tools`. Both use existing alpha.20 APIs and have no package dependencies.
This exercises author packing and recipient installation, named invocation,
input/configuration handling, source independence, update and rollback. It is
agent evidence, not a human trial, clean-machine onboarding, dependency-bearing
application acceptance or runtime acquisition.

## Observed journey

The participant copied each application into a temporary author directory and
ran `pack --list` and `pack --output`. These copies already contained their public
lockfiles. Both archives installed offline through the ordinary `panack` command.
Before installation, `panack list` contained only the bundled HTTP server and
`info` confirmed both replay command names were absent.

It moved the author directories and original archive paths, then invoked named
commands from a third, unrelated directory with recipient-owned inputs:

| Case | Observed outcome |
| --- | --- |
| Balanced ledger | Exit 0, exact closing balance 89.95 EUR |
| Incorrect running checkpoint despite matching final balance | JSON discrepancy, exit 1 |
| Correct checkpoint 8 to 10, retaining transaction amounts | Reconciled JSON, exit 0 |
| Shipped configured message and README inspection | Exit 0; configuration-relative paths work from another directory |
| Ordered stage/check/publish task with missing approval file | Exit 1, staged file retained, publication step not executed |
| Add approval and rerun | Exit 0; published file matches source |
| Failed update with stale publisher lock | Existing 0.1.0 remains runnable; no rollback predecessor is invented |
| Refresh author lock and publish 0.1.1 | Update succeeds; info reports 0.1.1 and named command runs |
| Roll back | Info restores 0.1.0 and its original archive digest; named command runs |
| Dependency-free archive without any lock | Separate probe: packing, offline installation and named execution succeed |

An initial text replacement assumed spaces in minified JSON and failed to change
the checkpoint; its exit remained 1. A premature repack before following the
stale-lock diagnostic also repeated the refusal. These operator mistakes are
retained in the [command transcript](idiomatic-b5-installed-transcript.md), not
counted as product defects or successful recovery.

Only the replay-owned `ledger` and `dev-tools` applications were uninstalled.
The final list matched the initial list byte for byte. No HOME/PATH changes,
toolchain replacement, unrelated application updates or global cleanup occurred.
Normal retained revisions and caches remain subject to documented cleanup; this
was namespace isolation in the real store, not an isolated OS or alternate store.

## GAP-010: pack accepted an unusable stale lock

The author bumped the ledger manifest from 0.1.0 to 0.1.1 and retained the old
lock. Alpha.20 packing succeeded, but recipient update rejected the archive with
`APP_INVALID`: the publisher's lock did not match the application. The working
installation was preserved. Public `deps lock` then exposed `PKG_LOCK_STALE`
and its `deps update` recovery guidance; following that guidance made update and
rollback succeed.

The cause was the publisher's use of `verify_local_lock`, whose dependency-free
path returns success without comparing an existing lock. Recipient restoration
already compares present locks with the current project. The correction adds
that comparison to packing only for the otherwise-skipped dependency-free case,
reusing the existing lock comparison and actionable mismatch diagnostic. It does
not relax recipient validation, rewrite locks, change missing-lock policy or
repeat dependency-graph validation for applications that already require it.

`tests/application_pack_lock.sh` covers absent/current/stale/refreshed locks,
refusal before archive/checksum publication, unchanged author lock on failure,
and the actual recipient restoration operation for a corrected archive. It runs
inside the existing publishing suite and through the focused manual
`application=pack-lock` Linux/macOS profile. No full verification is selected.

A labelled participant follow-up extracted the original failing archive and
retried with the corrected checkout tool. It received `PKG_LOCK_STALE`; neither
archive nor checksum existed. This is confirmation after assistance, separate
from the initial unaided discovery. The stable alpha.20 installation was not
replaced with a development build.

The [publishing guide](../../guides/APPLICATIONS.md#publish-your-application) and
[sharing guide](../../guides/SHARE_A_TOOL.md) now explain present-lock validation,
manifest version changes and the alpha.20 workaround. GAP-010 is corrected on
`next`; the already published alpha.20 still needs that explicit author check.
No new release is published by this batch.

## Completion boundary

B5 independent agent discovery/adaptation and this representative installed-user
batch are delivered. Reuse the prior application/compiler/runtime evidence for
unchanged behaviour. Human replay and release-specific website/guide handover
remain; so do the separate public-worker, checked numeric-conversion and
collection API decisions. There is no new curriculum count or first non-alpha
acceptance claim. Future release selection determines which broader scenarios
must be accepted, rather than treating two applications as coverage of all six.
