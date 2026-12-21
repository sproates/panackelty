# Pre-recovery bootstrap fixture

These two files preserve the protected entry library and native supervisor from
core commit `0f03744ddd34b714c0f0550ddae499b99c974491` (PR #928), before inherited
invocation lifetime locks. Do not update them with current production sources.

The installed acceptance test temporarily uses this verified older bundle to
prove that new application drivers retain conservative unmarked leases and give
a clear recovery-capability refusal. The current bundle is restored before later
installation/retirement checks. This models a development installation, not
interoperability between published releases.
