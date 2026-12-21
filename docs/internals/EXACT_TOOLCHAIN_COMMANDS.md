# Exact-version toolchain commands

Integrated into `next` through PR #923 on 19 December 2026. This record preserves
the original batch boundaries; subsequent runtime acquisition and discovery are
described in [the current delivery record](RUNTIME_ACQUISITION_DISCOVERY.md).


The follow-on [update/rollback batch](TOOLCHAIN_UPDATES_ROLLBACK.md) adds exact
update and rollback. The original batch boundaries below are historical; discovery
and removal were outside that original batch.

This RM#163 batch implements `panack toolchain install VERSION [--offline]`,
`use VERSION` and local `list` on the shared manager foundation. Integration is complete. Exact update, rollback/removal, release discovery and application-driven
acquisition of a different runtime remain follow-on work.

## Acquisition and provenance

The installed manager invokes its bundled installer in preparation-only mode.
That mode requires an existing managed installation, official release acquisition,
management protocol 2 and toolchain-command protocol 1. It never changes PATH,
shell profiles, the system package, the default generation or application pins.
It uses the existing HTTPS-only archive/checksum route, path/member validation,
native smoke checks and refusal of conflicting retained release bytes.

The installer records a runtime receipt under `runtime-records/`, keyed by the
exact release/platform/archive-digest slot. The receipt contains protocol, origin
and the existing Panack package-tree digest. Publication uses a staged directory.
A successful explicit install also records retention intent. Runtime reclamation
is still disabled, so interrupted preparation retains copies conservatively.

Local installer archives are labelled `installer-local`. They can be selected
after verification, but do not satisfy offline *official acquisition*. A subsequent
online install can promote provenance only after downloading the same official
archive identity and verifying the retained tree. Official provenance means the
known release URL and acquired checksum, not a separate publisher signature.
No arbitrary release host or new local-import syntax is exposed.

Offline install requires a retained runtime with verified official provenance.
`use` and `list` never contact the network. Candidate verification checks tree
contents, required executable files, version identity and both management
capabilities before running candidate smoke checks. The capability marker does
not change the language or bytecode version.

## Selection and visibility

Selection holds the shared mutation lock and invocation-registration gate. It
checks candidate reserved commands against the current application registry,
then commits one generation preserving that registry. A repeated selection of
the same identity preserves the previous-selection record. `current` is reconciled
after commit; unexpected regular files or unrelated symlinks are refused before
commit. If projection reconciliation fails afterwards, the committed generation
remains authoritative; repeating `use` repairs the projection without losing history.
This is rename-based publication, not a guarantee of durability through power loss.

Local listing shows default, previous and explicit-install flags, active
application counts by declared exact runtime version, and provenance. Applications
currently retain private runtime copies; the count does not claim references to
that archive directory or include previous application revisions. Legacy retained
copies without receipts remain visible as unrecorded and not selectable. Altered
recorded copies fail verification rather than being silently omitted or repaired.

The stable bootstrap protocol is unchanged. Its selected manager dispatches the
new commands, and supported macOS package entry reaches the same user generation.
No runtime files are reclaimed, including during the bootstrap/manager handoff.

## Acceptance and limits

The seven command-acceptance groups, all thirteen shared-manager groups, existing
installer regression suite and relocated installed-file inventory pass locally.
Documentation links and shell syntax checks also pass. Independent review findings
are addressed, including multiline input, executable-mode verification, legacy
listing and projection ownership. Compiler/VM semantics and bootstrap inputs are
unchanged; no whole-project run was needed for this adapter/package change.

`tests/toolchains.sh` uses complete installed artifacts and a controlled transport
fixture. It verifies exact input rejection before network access; install without
selection; explicit retention; official/local provenance; offline hits and misses;
selection preserving application pins; no-op history; backwards selection;
content and executable-mode corruption; mutation locks; legacy listing;
unexpected projection preservation; same-version upstream conflicts and unsupported
capabilities. The shared-manager migration/recovery suite covers the affected
installer consumers. Installed-file inventory includes the bundled installer,
receipt helper, command adapter and capability record.

Fixtures relabel a complete local build to distinguish versions. They do not prove
interoperability between two published compatible releases. That acceptance gate,
signed/notarised packaging and clean-Mac graphical installation remain open.
No stable installation or published release changes in this batch.
