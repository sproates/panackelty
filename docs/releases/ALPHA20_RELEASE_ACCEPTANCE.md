# Alpha.20 publication and default promotion

Published native version: `0.1.0-alpha.20`.

Alpha.20 was published on 29 December 2026 from
`7c6dfbb88f334db9cf8a80171d3c6c87011b1f53` after PR #1001. The annotated tag
resolves to that commit, whose tree matches the focused-validated PR head.

[Release run 52621184477](https://github.com/sproates/panackelty/actions/runs/52621184477),
attempt 1, completed in 3 minutes 16 seconds. It reused validation
52573270382/1 and the original accepted native archives from 52592928089/1.
Full verification and both native builds were skipped. The macOS installer was
signed, notarised, stapled and verified before publication.

All eleven public assets were downloaded without authentication and passed the
complete checksum/provenance checks. Native archive and browser-runtime bytes
match the previously accepted hashes; original archive provenance is unchanged.
The public macOS installer passed signature, stapler and Gatekeeper checks. The
public macOS archive passed compiler-seed comparison, source checking/execution,
saved-bytecode execution, source-aware error mapping and HTTP file serving.
This Mac's stable link selects alpha.20, with alpha.19 retained for rollback.
Fresh-shell command discovery passed. Original hosted Linux/macOS installation
and upgrade evidence is reused; this is not a claim of fresh public Linux execution.

Browser 0.6.0 was published on 30 December (local time) from the exact accepted
archive in run 52579351584. Its public download matches SHA-256
`1434501f640b6656969154d7069cbff9670c0add62f8602415a952815d81a581`.
Source `3c324eee607cdbe0850f18608c6ee2b1032c4f4c` has the tested PR's identical
tree. No browser rebuild or repeated compiler validation ran.

## Default promotion

The standalone installer and installation guide now select published alpha.20.
Installer logic is unchanged. The exact alpha.19-to-alpha.20 substitutions in
the installer, guide and published-installer acceptance use focused CI contracts;
other edits or file-mode changes retain the ordinary validation route. Changelog
prose is classified as informational documentation. Published installation checks
exercise the current commands and defaults on Linux and macOS before merge.

VS Code 0.3.0 Marketplace acceptance is complete. Website promotion is tracked
in website PR #98. Browser publication does not itself deploy the playground to the
website. The independent HTTP server remains 0.1.0 with its retained alpha.18 runtime.

## Editor delivery

VS Code 0.3.0 was uploaded through the verified personal `sproates` publisher.
Marketplace processing completed on 30 December (local time); public registry
metadata reports the accepted VSIX SHA-256
`2d9a214ad8b4f9d86ef4efef0718ab098e25014abbaa0124ab7244e202451c63`.
The initial public-install attempt while processing was pending returned not found;
that attempt is not counted as acceptance. The unchanged package is used for the
subsequent Marketplace-sourced installation and real 0.2.0 upgrade checks.

The Marketplace-sourced fresh install and explicit 0.2.0-to-0.3.0 upgrade passed
in VS Code 1.151.1 on macOS arm64, including exact payload, editing, compiler/runtime
diagnostics and lifecycle checks. See the [editor publication record](../../editors/vscode/RELEASE.md#version-030-publication-30-december-2026).

Published installation run [52635025223](https://github.com/sproates/panackelty/actions/runs/52635025223)
passed Ubuntu 22.04, Ubuntu 24.04 and macOS 15. Earlier run 52634564200 passed both
Linux jobs, but macOS release discovery received HTTP 403 after successful archive
installation and source/bytecode execution. The hosted test now authenticates
only this repository API with its read-only job token and prohibits redirects.
Downloads remain anonymous; installer behaviour and assertions are unchanged.

## Development branch reconciliation

Website PR #98 is published from `71104a4d517c82d75a12731448aa57fef5d80220`.
Publication run 52636457825 reused accepted website run 52634942521; live
provenance, alpha.20 downloads and browser 0.6.0 playground execution were verified.

The release baseline on `main`, `469e75d1b4b1fe27f9e48b9c4d472bd79ec7a82a`,
is reconciled into `next` on integration of this change. Merge commit
`7e953e20` preserves the existing `next` history and released `main` ancestry.
Its complete tree is identical to released `main`:
`c624ab4b768695f9ead4f291de810bee239e338d`. Conflicts caused by the squash
promotion were resolved to the accepted release versions; no newer development
was displaced. Only this record and the current release-status summary differ
after that merge.

Native release evidence above, default-promotion checks 52635284812 and published
installation checks 52635025223 are reused. Documentation and whitespace checks
cover the new records. No CI, package rebuild or full verification is needed for
this identical released product tree. This reconciliation changes neither the
published release nor the website.
