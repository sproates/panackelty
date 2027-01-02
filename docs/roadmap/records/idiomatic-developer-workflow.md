# Developer project workflow and configurable timeouts

GI#310 human review follow-up, 2 January 2027. The owner found the initial
message/checksum introduction too slight and requested a real project workflow
with configurable timeouts. This implements that feedback. The owner accepted
the revised developer example on 2 January 2027; see the
[assisted-review record](../../guides/EXAMPLES_REVIEW.md#developer-tool-acceptance-2-january-2027).

## Contract

The canonical [ledger task file](../../../examples/tools/ledger/tasks.json)
prepares its output directory, checks the ledger project, compiles saved bytecode,
runs the balanced sample and packs an installable archive. It uses the existing
public CLI through the checkout launcher, with an explicit environment and paths
relative to the configuration file. It neither installs nor publishes anything.
The [guide](../../guides/DEVELOPER_TASKS.md) explains adaptation, output locations,
archive overwrite refusal and the repository-layout prerequisite.

Configured steps default to 60 seconds instead of five. An optional task-level
`timeout_seconds` sets the default for that task's children; a step-level value
overrides it. JSON numeric values must be exact whole seconds from 1 to 3600.
Wrong kinds, null, nonpositive, fractional and excessive values fail before
any step starts. Numeric conversion uses the public checked conversion API.
Current developer-tool source therefore requires the matching development
library/compiler/VM after alpha.20; no published package is silently changed.

The ledger allows 600 seconds for checking, compilation and packing, and 60
seconds for preparation and the sample. These are per-child budgets, not a total
task deadline. Combined output remains bounded to 65,536 bytes. Failure stops
later steps, and process timeout retains the existing child-group cleanup.
Completed filesystem effects remain. Existing `run` and serial/worker file-build
calls retain the five-second default in the shared execution helper.

The schema remains 1 with optional fields. Existing configurations remain valid,
but omitted task timeouts now mean 60 seconds. Older runners reject the new fields
as unknown; they do not silently ignore them. No new curriculum units are counted.

## Focused evidence

Local `tests/developer_tasks.sh` passes 71 configuration assertions, including
default/inherited/overridden timeout values, boundaries and malformed input.
Source and saved execution retain the ordered-build, exact launch-input,
failure-stop and installed-relocation coverage. New execution cases prove:

- An omitted timeout allows a six-second child, beyond the old ceiling.
- A step override permits a two-second child under a one-second task default.
- An inherited one-second timeout stops and reaps its child in source and saved
  execution, without starting the following step.
- The unmodified ledger task file runs against a temporary copy of the real
  project, reports the expected 89.95 balance and produces bytecode and an archive
  whose application source and sample match the project.
- Invalid project source stops at the check step, leaving no compiled program
  or archive from later steps.

The retained `tests/developer_tools.sh` checks the unchanged serial discovery,
process and build contracts. The hosted developer-task profile supports
`application=task-config` to select configured tasks,
retained serial checks and documentation/contracts on Linux/macOS. Its default
still includes worker acceptance and benchmarks. This follow-up reuses accepted
worker evidence rather than rerunning performance measurements for a task setting.

No compiler, runtime, package implementation or worker scheduler changes are made.
No full verification, stable installation change, release allocation or website
publication is part of this work. A future examples website handover should use
the ledger workflow and these timeout rules for the release containing them;
live documentation for released versions remains unchanged.
