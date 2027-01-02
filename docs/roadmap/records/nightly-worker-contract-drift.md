# Nightly integration contract drift after public workers

## Diagnosis — 2 January 2027

[Run 53284248788](https://github.com/sproates/panackelty/actions/runs/53284248788)
used workflow revision `a5f4f6f90f96ab00dc041285de78a1923cf4affa` from `main`
and tested pinned `next` revision
`8cd2f8ebec3748cf3fdb56064690e410ec157a64`. These are different identities:
the workflow revision is not the product revision.

The failed Linux and macOS lanes share six stale integration contracts:

| Consumer | Cause | Correction |
| --- | --- | --- |
| Typed execution mutations | Version 11 was still an unsupported-version test, although public workers introduced it. | Accept an ordinary saved program under v11 explicitly; reject version 65535. Retain typed return/argument and malformed-section checks. |
| Native bytecode corpus | Two unsupported-version vectors both used v11. | Use unsupported versions 12 and 65535; retain exact diagnostics and the separate historical codec fixtures. |
| Specialised native registry | The exact count, ABI rows and source-owner grants omitted ten public scoped operations. | Declare all ten expected rows and owner grants explicitly, with count 104 and the corrected fixed-signature boundary. |
| Native module runner | A nested process-owner test printed a success line into the enclosing runner's exact transcript. | Keep all ownership/quiescence assertions, but let the enclosing runner print its success result. |
| Compiler CLI fixture | The usage transcript omitted the accepted colour-option guidance. | Include that exact line in both source and saved-bytecode expectations. |
| Installed/archive inventory | The expected list omitted `numeric.panack` and ten public worker module files. | Extend the explicit inventory; retain exact archive membership and relocation checks. |

The module binary was reproduced locally before the correction: it exited zero
and printed `independent process owner quiescence: ok` followed by its normal
success line. This was a transcript failure, not a failed ownership assertion.
Registry expectations were compared with the public operation definitions and
source owner grants; arbitrary source access is not newly permitted.

The previous process-group race, compiler shared-artifact type limit, browser
bundle omission and authenticated release discovery investigations were reused.
This run supplies no evidence of those failures recurring. Changing runtime
scheduling, adding retries or waiting for another nightly would not correct
these deterministic contract failures.

## Focused prevention and verification

`sh tests/nightly_worker_contracts.sh` executes the affected typed execution,
native bytecode, exact registry, compiler CLI and native-module contracts, then
builds an unpublished archive and checks its complete inventory and relocation.
It does not invoke `make check`, quick-start or the full release smoke route.
The archive uses a dedicated name so it cannot replace a normal release archive.

The `core` part is retained by the worker-foundation route. The `package` part
is retained by installed worker acceptance. The manual profile choice
`nightly-worker-contracts` runs this bounded route on Linux and macOS. Existing
compiler-drift checks remain available unchanged.

Local diagnosis confirmed the corrected 830 registry assertions, 80 native
bytecode assertions, four source/saved compiler CLI assertions and typed
execution checks. Final combined and hosted results are recorded below when
available. Whole-nightly and overall worker-performance acceptance are separate;
this correction does not claim either is complete.

The combined local route passed on macOS arm64, including native-module exact
stdout/stderr, archive metadata, complete file inventory and relocated launcher
version. Workflow structure/routing tests and `make docs` also passed.
