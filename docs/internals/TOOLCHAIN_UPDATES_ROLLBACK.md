# Toolchain updates and rollback

Integrated into `next` through PR #923 on 19 December 2026. This record preserves
the original batch boundaries; subsequent runtime acquisition and discovery are
described in [the current delivery record](RUNTIME_ACQUISITION_DISCOVERY.md).


This RM#163 batch adds `panack toolchain update VERSION [--offline]` and
`panack toolchain rollback`. Integration is complete. The subsequent
[protected-entry batch](PROTECTED_ENTRY_COORDINATOR.md) adds runtime removal.
Automatic release discovery and application runtime acquisition are covered by the current delivery record linked above.

## Update and retention

An update acquires an exact official version and then selects it. The version
must be equal to or newer than the current selection. Comparison runs in the
Panack package tool: major, minor and patch precede the alpha number, and a stable
release follows its matching alpha releases. Canonical decimal strings avoid
host-number rounding or overflow. Unknown channels and malformed versions fail.

The adapter checks ordering before acquisition, then checks again under the
shared mutation lock. A newer concurrent selection therefore cannot be silently
downgraded by an update that started earlier. Acquisition uses the existing
preparation-only installer path. It creates no explicit-install retention root;
an already explicit root remains explicit. A failure between acquisition and
selection may retain a verified, unselected runtime, but leaves selection intact.

Offline update requires an exact version and verified official cached runtime.
There is no implicit newest-version lookup. Equal identity is a verified no-op
that preserves the current generation and previous selection. To select an older
version deliberately, use `install VERSION` followed by `use VERSION`.

## Rollback and recovery

Rollback reads the previous runtime identity under the same lock, verifies its
receipt, capabilities and command compatibility, then creates a new generation
with the *current* application registry. It does not restore an old registry or
remove tools installed after the upgrade. Repeated successful rollbacks toggle
the two selections. Missing history fails without mutation or network access.

The generation selector remains the commit point. A failure before that rename
keeps the old selection. If the compatibility `current` projection fails after
commit, the diagnostic names the selected version and instructs the user to run
`panack toolchain use VERSION`. Repeating rollback would toggle the selection
again, so it is not the recovery action. Repeated use repairs the projection
without losing history.

## Why removal is not enabled

The stable bootstrap reads a runtime before its versioned dispatcher registers
the invocation lease. Deletion must not assume that an empty lease directory
means no starting command can still reference the runtime. The reviewed
[handoff prerequisite](../design/TOOLCHAIN_REMOVAL_HANDOFF.md) specifies protected
entry, migration, supported bypass routes and retirement acceptance. Runtime
bytes continue to be retained until that prerequisite is implemented and tested.

## Focused acceptance

All 11 command acceptance groups pass, together with 18 version-order assertions
and the existing 56 manifest assertions. Documentation/link and shell syntax
checks pass. Independent review findings are addressed, with no further blockers
in the focused rereview. Integration CI is still pending.

The exact-command suite covers update without explicit retention, equal update
history, downgrade rejection before network access, rollback after installing a
new application, repeated rollback, selection-commit and projection failures, and
an update paused while another command selects a newer runtime. Existing exact
install/use/list cases remain in the same suite. Pure ordering tests cover alpha
and stable ordering, large decimal components and malformed identifiers.

The package-tool build and saved-bytecode verification pass; compiler/VM semantics
and bootstrap compiler inputs are unchanged. Controlled version fixtures are not
published-release interoperability evidence. No stable installation, system
package, release or website content changes in this batch.
