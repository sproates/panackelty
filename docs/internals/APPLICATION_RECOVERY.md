# Application repair and rollback

This RM#163 batch adds exact local repair and user-facing rollback. Delivery takes
effect through merged PR #928 in `next`; it does not publish alpha.17 or the
website. The public commands and storage trade-off are in the
[application guide](../guides/APPLICATIONS.md).

## Authority and exact recovery

The registry continues to bind each command to an immutable revision and its
whole-tree digest. No registry, management or bytecode protocol changes are needed.
New installs and updates publish an independent recovery copy before activation.
It contains the complete revision: source, restored dependency cache, provenance,
metadata, previous pin, compiled commands and private VM. There are no hardlinks.

The package tool's `app-source-copy-revision` operation uses the existing bounded
inventory and private staging primitives. It verifies the input pin, copies each
entry, verifies both the resulting copy and the source again, then publishes
exclusively. The existing tree limits apply separately to each copy: 256 MiB and
16,384 entries. Retaining a recovery copy roughly doubles retained revision bytes;
repair and rollback also need temporary space for their new revision pair.

Repair trusts an intact original, or an independent copy verified against the
registry digest. Metadata in an altered original is never used as recovery
instructions. The command does not acquire sources, resolve Git refs, fetch
runtimes or compile. Both normal and explicit `--offline` repair use local bytes.
If both copies are unavailable or altered, repair refuses and preserves the
registration. There is no online reconstruction fallback in this version.
The later [independent HTTP implementation](INDEPENDENT_HTTP_TOOL.md) on `next`
adds a narrowly scoped online reconstruction route for the official `http-server`
command. Generic application repair retains this local-only contract.
An intact legacy revision can establish its first recovery copy; a damaged legacy
revision without one cannot be repaired by this mechanism.

An intact pair is a verified no-op. An intact original with a damaged recovery
copy can supply a new pair. A missing or altered original is marked in the owned
`quarantine` directory and recovered into a fresh immutable revision. Quarantine
is logical: original paths and files remain in place for existing invocations
and inspection. It is not a sandbox and does not reverse external edits already
seen by running code. Quarantine entries are retained until manual investigation;
cleanup does not delete them.

## Rollback and publication

Rollback reads the embedded previous pin only from verified current contents,
using the recovery copy if necessary. It verifies the previous contents, checks
the package identity and clones them into a fresh revision. The clone's previous
pin is the revision being left. Repeated rollback therefore toggles content and
repair preserves the resulting history. This staged history is covered by the
new whole-tree digest and committed with the complete command set, avoiding a
separate mutable history transaction.

All replacement names are checked against other applications and the selected
runtime's reserved commands. Saved bytecode is checked with the cloned private
VM; its executable permission is restored separately because tree digests bind
bytes and paths rather than mode bits. Activation uses the existing registry
rename or shared-manager generation publication. The selected runtime and its
selection history are unchanged. Failure before activation leaves registration
unchanged; uncertain publication retains prepared revisions for later cleanup.
Application code is never run during repair or rollback.

## Retention and interruption

Cleanup retains active and direct-previous revisions and their recovery copies.
A verified recovery copy can supply a retained previous revision's metadata even
when its original is damaged. Runtime retirement uses the same fallback so it
continues to preserve the previous application's required toolchain.
Offline Git source reuse likewise reads a verified recovery copy when a retained
original has changed, so quarantining an old revision does not block cached commits.

Unreferenced intact originals and recovery copies enter the existing owned
retirement namespace with separate per-entry inventories. Their shared receipt
survives until both are removed. After interruption, remaining entries must be a
subset of the original inventory: changed or newly added files prevent deletion.
Quarantined revisions are reported and skipped, allowing unrelated verified
obsolete revisions to be reclaimed. Unrecognised or unfinished trees remain
preserved. Active or uncertain invocation leases still prevent cleanup.

## Acceptance

The focused recovery suite covers intact and legacy repair, complete command-set
rollback, repeated rollback and history preservation, damaged source/metadata/
VM/bytecode, missing revisions, non-executable VMs, altered or symlinked recovery
copies, unavailable publisher files, command collisions, failed activation,
interrupted recovery deletion and live invocations reading old assets. The
relocated installed-toolchain suite repeats that journey through packaged files.
Managed-toolchain checks exercise generation publication, unchanged default
selection, offline recovery and runtime retention from a damaged previous
revision's verified copy. Existing installation, lifecycle and publishing checks
cover unchanged source acquisition and update consumers.

These checks establish focused local acceptance, not whole-project or published
cross-version interoperability. Hosted Ubuntu/macOS checks remain the integration
gate. The subsequent [invocation recovery batch](INVOCATION_RECOVERY.md) addresses
marked execution roots. Offline HTTPS application-root caching,
signing/notarisation and clean-machine release acceptance remain separate work.

Local macOS arm64 acceptance passed for the package-tool build and bytecode
verification, nine recovery groups through a relocated installation, the existing
installation/lifecycle/publishing suites, managed toolchain acceptance and
documentation links. Review findings corrected the live-assets fixture and
offline Git discovery when only a recovery copy remains. Both regression cases
pass; follow-up review found no remaining blocker. Recovery-source discovery
searches both namespaces, deduplicates identities and validates owned receipts.
