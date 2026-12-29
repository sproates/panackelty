[Release efficiency plan](release-boundaries-and-validation-reuse.md)

# Independent HTTP command ownership and migration

23 December 2026. Design for the selected HTTP delivery work under GI#106.
The [first implementation](../../internals/INDEPENDENT_HTTP_TOOL.md) supplies
ownership, managed dispatch, retained-copy lifecycle and migration checks. The
recovery follow-up adds exact publisher reconstruction after both payload copies
are lost, subject to the retained-record/runtime prerequisites documented there.
HTTP 0.1.0 is published and accepted with the alpha.19 manager and retained
alpha.18 runtime. Stock alpha.18 has ownership support but rejects the signed
download redirect; see the [publication and correction record](../../releases/HTTP_0_1_0_ACCEPTANCE.md).
Commands below describe the design, not capabilities already available in alpha.17.

The public command stays `panack http-server`. The distribution keeps a working
bundled server; an explicit update may select an official, independently versioned
application. Normal invocation never downloads, updates or changes ownership.
No additional PATH entry is required.

## Ownership and selection

`http-server` stays reserved and Panackelty-owned. Generic archive, directory and
Git installs cannot claim it, even with the official package name or an ownership
assertion in a manifest. Other reserved commands retain their current rules.

| Selection | What runs | Update owner |
| --- | --- | --- |
| Bundled | The server in the selected distribution | Toolchain management |
| Official application | A verified HTTP revision with its exact runtime pin | HTTP application management |

A committed official selection takes precedence. An absent selection uses the
bundle. A damaged, missing or incompatible selected application produces an
actionable error; it must not silently run the bundle and change server behaviour.

`panack info http-server` reports selection, independent version where applicable,
pinned runtime and available bundled fallback. `panack list` shows one public
HTTP command. An installed `http-server-pilot` remains a separate user application;
migration does not rename, remove or adopt it.

## User operations

| Command | Behaviour |
| --- | --- |
| `panack http-server ...` | Run the committed selection without network access or implicit preparation |
| `panack update http-server` | Resolve an official compatible release, prepare it privately and atomically select it; also the explicit opt-in from bundled operation |
| `panack update http-server --version VERSION` | Select an exact official version through the same verified route |
| `panack update http-server --offline` | Use only previously verified compatible release metadata and retained bytes; fail if unavailable |
| `panack repair http-server --offline` | Restore the exact independent revision from verified recovery data; never upgrade |
| `panack repair http-server` | Permit reacquisition of those exact official bytes when local recovery is unavailable |
| `panack rollback http-server` | Restore the previous verified independent revision; the first independent selection records a return to bundled selection |
| `panack uninstall http-server` | Remove the independent selection and explicitly restore bundled operation; the distribution's server remains |

When already bundled, uninstall reports that no independent override is installed.
Repair directs the user to existing toolchain repair/reinstallation facilities;
rollback reports that there is no independent selection to roll back. Repeating
an update to identical verified bytes is idempotent and preserves rollback history.
An unavailable release leaves the current selection intact.

The official route rejects generic `--source`, `--git`, `--path` and `--ref`
replacement options. Forks remain ordinary applications under non-reserved command
names. No manifest field, environment variable or caller-provided URL grants
ownership of `http-server`.

## Official source admission

The identity is `panackelty.http_server`, with one public command, `http-server`.
The pilot is not renamed in place. A dedicated manager operation resolves metadata
from the fixed official repository, `sproates/panackelty`, and its HTTP publication
namespace. The publication batch defines exact tag/asset spelling; this design
allocates no release version.

Admission binds repository and release/asset identities, application version,
archive digest, dependency closure and exact supported toolchain. Verify the
archive before granting the reserved command. A matching name or a checksum
supplied alongside an arbitrary local archive is insufficient. Reuse existing
verified HTTPS and archive primitives, not a new signing system or package manager.

An integrity-bound source receipt supports offline use of the same revision.
Dispatch trusts the committed selection and verified receipt, not a network
lookup. Changed bytes at an existing release identity are rejected. Official
publication must refuse overwriting an existing version.

Default discovery considers published, non-draft HTTP releases declaring support
for the installed manager and an available supported runtime. It must not silently
install a new language version. Missing runtime prerequisites produce a specific
toolchain-install instruction before selection changes. The first official package
requires the first ownership-capable toolchain; the alpha.17 pilot does not prove
compatibility with reserved-command admission.

## Implementation boundaries

Current ownership checks span the [launcher](../../../bin/panack),
[manifest policy](../../../src/packages/application_metadata.panack),
[application adapter](../../../scripts/applications.sh),
[toolchain selector](../../../scripts/toolchains.sh) and
[shared manager](../../../scripts/manager.sh).
The [compatibility launcher](../../../tools/http-server/launch.sh) follows the
public selection; `--bundled-http` remains the explicit internal bundle route.

Separate ordinary name syntax from authority to admit a reserved command. Only
verified official admission may exercise the HTTP exception. Packing/preparation,
installation, repair and rollback must use that distinction without a globally
permissive parser flag. Exercise every generic installation source against it.

Reuse application revisions, runtime pins, recovery copies, locks and invocation
leases. A versioned capability identifies ownership-aware manager/capsule readers;
do not infer support from version ordering. No compiler semantic or bytecode-version
change is required by this design.

Selection, authority receipt and rollback predecessor form one committed
generation. Prepare and verify before the selector rename. Interruption before
commit preserves the old selection; recovery after commit retains the new one.
Do not add an independently mutable override file. Prefer the existing generation
layout with integrity-bound application records; any necessary format change
must be explicitly versioned and tested during implementation.

An already running server keeps its application/runtime lease through updates.
New invocations use the new generation. Cleanup preserves current, rollback and
live-process dependencies, and uncertain state is retained for diagnosis.

## Installation and toolchain migration

1. A compatible manager release leaves existing users on the bundle. Upgrading
   the language does not opt them into an independent download.
2. The first HTTP update prepares the official application and selects it
   atomically, with bundled selection as its rollback predecessor.
3. Later HTTP updates retain exact application runtime pins. Selecting another
   compatible default toolchain does not recompile, repin or replace the server.
4. Both toolchain switching and installer activation reject an older manager
   while HTTP ownership state requires capabilities it lacks. Preserve the
   current selection and explain the incompatibility; do not silently disable it.
5. Downgrade is permitted only after a capable manager restores bundled selection
   and safely removes incompatible retained records. Reuse uninstall/cleanup and
   lease protections. Prove the exact cleanup path before documenting it as
   available; toolchain selection must not implicitly delete recovery history.

New installer-owned `panack-http-server` wrappers follow the same public selection
as `panack http-server`. Update only owned projections during the existing
migration transaction, without rewriting retained release payloads or unrelated
executables. The internal `--bundled-http` route remains an explicit bundle route.
Direct invocation of an old retained distribution keeps that distribution's
behaviour.

Cover shell and macOS system/user entry paths separately. Unmanaged extracted
archives retain bundled operation and explain that independent updates require
managed installation. No change adds a binary to PATH or changes another user's
selection.

## Acceptance and delivery

| Boundary | Focused evidence |
| --- | --- |
| Authority | Reject takeover through generic archive/directory/Git sources, forged identity, caller flags and mismatched receipts |
| Normal operation | Bundle by default, explicit first update, one list/info entry, relocation, both public launchers agree |
| Recovery | Exact repair, failed-update preservation, independent and first-to-bundle rollback, uninstall, offline success/refusal |
| Transactions | Interruption before/after commit, concurrent mutation, old live process retained while new invocations use the update |
| Toolchains | Pin survives compatible switches, incompatible installer/selector rejection, proven cleanup/downgrade path |
| Packaging | Dependency inventory, publisher relocation, source preparation and saved-bytecode execution on Linux/macOS |
| Performance | Compare bundled/independent launch on the same host; separate acquisition/preparation from steady-state execution |

Use disposable managed homes and existing application/installer fixtures, published
toolchains where compatible, and candidate package-manager builds only where
changed. Check source and saved-bytecode paths for changed Panackelty policy.
Preserve the existing managed-startup performance limitation. No full verification
is authorised for this batch; report any concrete shared invariant that focused
checks cannot establish rather than launching the whole suite by default.

Delivery sequence: this design, an ownership/lifecycle implementation batch, then
official publication integration and its immutable release schema. Publication
requires its own authorisation. Website instructions change only once compatible
toolchains and application assets are published; alpha.17 guidance remains valid.
