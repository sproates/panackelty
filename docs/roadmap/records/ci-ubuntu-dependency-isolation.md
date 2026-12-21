# Ubuntu CI dependency isolation

17 December 2026.

## Observed failure

[Post-merge fuzz run 50077886746](https://github.com/sproates/panackelty/actions/runs/50077886746)
failed during dependency setup, before compilation or fuzzing. The runner's
unrelated Microsoft Ubuntu 24.04 package feed returned HTTP 403 to
`apt-get update`; APT exited 100. The Ubuntu archives were reachable. The
pre-merge fuzz check passed, as did the normal post-merge Check workflow.

## Repair

All sixteen Linux dependency setup blocks now use `scripts/ci_apt.sh`.
It supplies signed Ubuntu archive sources and a fresh, temporary index directory
for both update and install, excluding runner-supplied third-party feeds and
cached indexes. It leaves global APT sources unchanged. Supported runners are
Ubuntu 22.04 and 24.04 on amd64; other identities fail explicitly.

Acquisition retries are limited to three with thirty-second HTTP/HTTPS timeouts.
Each workflow dependency step has a five-minute deadline. Exhausted index errors
fail the update and prevent installation; signature verification stays enabled.
Package lists are unchanged. Nightly jobs use the helper from their separate
workflow-revision checkout, independently of the source revision being tested.

## Verification

Hermetic installer tests cover both releases, identical update/install options,
invalid inputs and runner identities, temporary-file cleanup, update failure
without installation, and install failure propagation. Workflow tests prohibit
reintroducing raw global APT update/install calls. Routing tests select focused
workflow validation for installer changes; fuzzing also watches the helper.

Hosted workflow validation exercises both Ubuntu versions with a deliberately
unreachable unrelated feed present, then installs the real native dependencies.
This proves source isolation on actual APT rather than relying on command mocks.
The fuzz workflow separately exercises its LLVM packages and sanitizer campaign.
No compiler or parser implementation changes are part of this repair.

Local validation uses the installer contracts, CI routing, workflow YAML and
layout contracts, artifact diagnostics, release-gate contracts and documentation
checks. Actual hosted results are recorded on the repair pull request. This
change removes the demonstrated third-party-feed dependency; Ubuntu archive or
runner failures can still fail honestly after bounded retries.
