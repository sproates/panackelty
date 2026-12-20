# Offline HTTPS application sources

This RM#163 batch completes cached HTTPS application-root reuse. Delivery takes
effect on validated integration; alpha.17 publication and installer release
acceptance remain separate. Public commands are in the
[application guide](../guides/APPLICATIONS.md).

## Selection and provenance

Offline install requires an explicit archive SHA-256 and the original source URL.
Offline update without a source override or digest keeps the installed revision's
URL and compressed-archive digest. An explicit digest can select another retained
revision; an explicit source override always needs a digest. There is no latest
selection, aliasing through redirect destinations or fallback to network access.

The existing whole-revision receipt binds source location, archive digest, source
tree and restored dependencies. The source adapter examines verified originals
or independent recovery copies. It accepts archive provenance only, matching both
URL and digest before copying. Unusable contents are skipped without consulting
their unverified metadata or altering them, so an unrelated damaged revision
cannot block an intact match. Invalid receipt ownership or revision names still
refuse traversal. If no verified match exists, installation fails. Existing receipt-bearing archive
installations work without a storage migration.

## Copy and activation

The Panackelty `app-source-cached` operation verifies the complete revision pin,
inventories its source tree, and makes a bounded independent staged copy. It
compares the copied source digest and rechecks the complete input revision before
publishing `source` exclusively. Source includes the verified `.panack_modules`
cache, so publisher-locked remote dependencies remain available offline. The
normal restore, required-runtime verification, command compilation and atomic
activation paths then run with offline acquisition enforced throughout.

The archive digest remains the original compressed-byte identity, rather than
being replaced by a reconstructed tar or tree digest. Its authority comes from
the verified acquisition receipt. No archive bytes, cache index or second mutable
transaction are introduced. Installation still does not execute publisher code.

## Retention and limits

Existing mutation exclusion protects retained revisions during selection/copy.
Failure removes the private candidate and preserves registration. Recovery-copy
fallback and cleanup use the existing revision receipts and retention rules.
Uninstall does not erase source immediately; cleanup may reclaim unreferenced
revisions and their recovery copies. No permanent offline availability is promised.

The existing 256 MiB and 16,384-entry tree limits apply. Offline reuse adds bounded
verification and source-copy I/O, with no additional persistent archive copy.
It recompiles commands; repair and rollback remain the compile-free alternatives.
Compiler/VM semantics, bytecode and manager protocols are unchanged.

## Acceptance

The controlled TLS application fixture exercises redirects, online updates,
same-pin offline update, explicit old-pin selection, missing/wrong pins, wrong
URLs and source overrides. Connection counts check zero offline requests.
An HTTPS dependency is locked by the publisher and restored before retaining the
revision. Reinstall runs after stopping the publisher and removing an original,
then checks independent-copy reuse, idempotence, corrupted-copy refusal, unchanged
registration on failure and cache misses after cleanup. The relocated installed
suite repeats the same fixture through the packaged CLI.

Independent review found an order-dependent refusal when an unrelated damaged
revision preceded a healthy match, and a test that could accidentally reuse an
intact duplicate. The implementation now skips unusable contents, and an isolated
fixture places the damaged pair before the sole healthy recovery copy. Follow-up
review found no remaining blocker. Hosted platform checks remain the integration
gate; this record does not claim released-version or clean-Mac acceptance.
