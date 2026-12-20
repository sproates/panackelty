# Dependency addition and project preparation

This RM#163 batch completes dependency addition and normal project-run
preparation. The [project guide](../guides/PROJECTS.md) describes the public
commands. Delivery takes effect on validated integration of
[PR #927](https://github.com/sproates/panackelty/pull/927) into `next`.

## Ownership and behaviour

`project_commands.panack` owns source selection, manifest editing, run modes and
pin preservation. It reuses the existing manifest parser, dependency graph,
archive/Git acquisition and lock format. The graph can read candidate root
metadata without first publishing it. Bundled HTTP is copied to a private stage;
only candidate graph resolution redirects `vendor/http` to that stage. The lock
keeps the portable declared path.
Trusted bundle copying and distribution installation omit the local coordinator
file. A pending bundle transaction still blocks copying; it is never filtered out
to conceal unfinished metadata. Acquired archive/Git integrity rules are unchanged.

Addition checks every existing root edge and package record against the new
graph, including shared transitive packages. Existing aliases are refused.
Filesystem arguments resolve from the caller's directory and are stored relative
to the selected manifest. macOS `/tmp` and `/var` aliases are normalised only
after their physical identity is checked.

Run creates a missing lock or restores genuinely absent materialisation at
existing pins. Present altered files, stale state and missing state alongside
present packages require explicit restore. Existing raw lock bytes are retained
when only materialisation changes; cache state uses the canonical lock encoding.
Check and compile remain verify-only. Offline Git preparation refuses ref
discovery before invoking Git; a first Git lock requires an online operation.

## Publication and interrupted recovery

The native process adapter holds an exclusive OS lock on the persistent
`.panack-project.lock` inode while a dependency command or run preparation is
active. Contenders fail promptly. Process exit releases the lock; the file is
never unlinked by the tool. Compilation and application execution do not retain
it. Check and compile do not create this coordination file. The launcher still
owns argument, stdin and signal forwarding; package policy remains Panackelty.

`project_transaction.panack` checks metadata, cache state, graph root identity and
present tree contents before publication. Its private journal records old/new
manifest and lock bytes, old/new cache state, presence flags and the bundled tree
digest. The locks themselves describe affected archive/Git paths and digests.
Files are prepared before the journal appears; publication adds missing trees
without replacing existing ones, then writes manifest, lock and state in order.
`project_guard.panack` blocks root and dependency graph loading while a journal
exists. Source packaging uses that same graph guard.

Explicit `deps restore` recovers the journal first. A complete new manifest/lock
pair is retained; a mixed pair rolls back. Both graphs' present cache entries and
any bundled addition are checked before either direction writes metadata.
External metadata, state or affected file changes cause refusal. Missing entries
can be restored at recorded pins; offline restrictions still apply. Rollback of
an originally absent lock restores its absence, after which ordinary restore
reports that a lock is required. Unreferenced acquired files may remain after
rollback; recovery does not delete those directories.

Final cleanup exchanges the journal for an empty directory before removing it.
An interrupted final cleanup therefore leaves an empty completion marker which
explicit restore can remove. Malformed nonempty records remain blocked. These
are process-interruption guarantees, not a claim of an atomic snapshot against
arbitrary concurrent external writers or power loss.

## Acceptance

Focused tests cover path/archive/bundled addition, portable publication, exact
lock-byte preservation, default/locked/offline/frozen runs, missing versus
altered cache/state, both recovery directions, external-edit refusal, original
lock absence, cleanup interruption, exclusive locking and lock-file symlinks.
The same journey runs through a relocated installation. Existing launcher tests
retain file, pipe, EOF, closed-descriptor and failure-status controls.

The HTTPS and Git integration peers exercise actual acquisition, no-network
offline refusal, unchanged pins, moved Git refs, conflicting shared transitive
packages and changed remote archives. No compiler, language, VM or bootstrap
change is needed. Independent review and focused validation findings are recorded
with the delivery PR; hosted Ubuntu/macOS checks remain the integration gate.

Local validation passed: package-tool build/bytecode check, all ten dependency
groups, relocated installation and bundle metadata cases, HTTPS and Git integration,
existing diagnostic/recovery transcripts, stdin controls and protected-entry
regressions. Coverage inventory/policy, CI routing, workflow/layout and documentation
checks passed. Earlier unchanged acquisition cases were reused after the final
diagnostic-only correction; no whole-project or hosted validation is claimed.

Review found that rollback needed to validate newly published additions and that
an invalid project filename could prepare a neighbouring manifest before refusal.
Both are fixed and covered by regressions. Follow-up review also confirmed bundle
coordinator exclusion and pending-journal refusal. The final review has no
outstanding blockers.

Application repair/rollback, uncertain-use recovery, offline HTTPS application
root caching and release-only installer acceptance remain separate work.
Website documentation waits for alpha.17 publication.
