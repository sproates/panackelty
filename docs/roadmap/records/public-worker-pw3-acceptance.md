# PW3 completion review

GI#1013. Native nested composition is merged through #1043 as
`1abe7d628a1d1bf33963ce3ca3ced803acf71953`. The matching
[browser candidate #26](https://github.com/sproates/panackelty-browser/pull/26)
pins that exact compiler/VM/stdlib pair. This ledger records the implementation
gates and their limits. Both are now merged: browser #26 as `7fcc012a` and core #1044 as `167607c5`.
PW3 implementation integration is complete; no release or publication is included.

## Gate review

| Required behaviour | Evidence | Finding |
| --- | --- | --- |
| Nested scope ownership and dynamic descendant tasks | #1042 native owner tree; #1043 public continuations; three-level source/saved case; nested pipeline spawns two transform tasks in a child | Implemented; only the root pumps execution |
| Shared ancestor admission and deadlines | #1041 snapshot quotas; #1042 active/record/channel/operation/scope ceilings and 64-owner limit; #1043 typed capacity errors and inherited transfer limits | Implemented; a waiting caller still consumes a slot, and children cannot multiply ancestor allowances |
| Borrowed endpoint traffic | #1043 captured/contextual endpoints and live capacity-one pipeline; browser native/WASI comparison of the exact module pair | Implemented; producer and collector continue while the outer body awaits the child |
| Cross-scope authority and message direction | #1043 rejects ancestor Scope controls and child-owned endpoint messages into ancestor queues; stale aliases retain generation checks | Implemented; borrowing permits Sender/Receiver operations, including sender close, without granting Scope/Task/Channel control |
| Cancellation ownership and quiescence | #1042 native sibling isolation; #1043 blocked borrowed-send/receive cancellation, retained parent messages, child fault/deadline recovery, allocator injection and sanitizer checks | Implemented; caller completion is not observable before its owned subtree quiesces |
| Request/reply recycling | Browser #26 runs the same source through native and WASI: 12 parent reply-channel and child-scope retirements under two task records, two scopes and one channel; #1043 separately repeats child retirement 100 times | Implemented; channels and owner records are reclaimed for subsequent work |
| Source-free and browser acceptance | #1043 has 21 new native source/saved fixtures; browser #26 compares native/WASI bytecode for normal and failing exact pipelines and runs saved artifacts without sources | Local focused cases pass; exact-head hosted evidence is linked in the browser PR |
| Real browser lifecycle | Browser #26 checks streaming, capacity, reply recycling, typed child errors, cancellation, failure, Stop and restart in Chromium/Firefox/WebKit | Local engine cases pass; Stop proves invocation retirement, not a particular blocked scheduler state |
| Bounded cost and reclamation | #1043's fixed native timings, peak requested bytes and zero retained allocations; native allocator sweeps and ASan/UBSan | Measured, not performance-accepted; no additional tuning search selected |

## Evidence reuse

Core #1043 passed focused Linux/macOS run
[53217798175](https://github.com/sproates/panackelty/actions/runs/53217798175)
on `af5dbb04004fa223e5fe7a335bba21f764add355`. It includes 68 retained public
worker cases, 22 streaming cases, 21 nested cases, native owner/channel/snapshot
checks and allocation-injection evidence. The merge changes no implementation
bytes. This acceptance record changes only informational documentation and reuses
those results; it does not rerun native compilation or whole-project validation.

Browser #26 materialises the complete portable runtime inventory from the merged
core pin. Local acceptance passed seven retained/new public-worker runtime cases,
the PW3 scenario in all three engines and asset/release-safety checks. Its hosted
component route preserves the browser runtime corpus, deterministic WASI build,
asset contracts, real engines and packaging. Publication is disabled on every
branch, including main. The earlier stale local SDK attempt is not acceptance
evidence; the successful build used the intact WASI SDK 34.0 installation.

## What completion means

The PW3 implementation review found no remaining native composition feature gap
within its agreed scope. Browser #26 and core #1044 passed their applicable checks and are merged, so
PW3's implementation gates are complete. That does not settle worker performance
or complete GI#1013.

The nested 256-item pipeline measured 8.338 ms warm median locally. The retained
PW2 workload measured 5.157 ms, but their collector checks differ, so that pair
cannot establish a matched nesting overhead ratio. Allocation observations return
to baseline. Browser timings are not substituted for native measurement, and
cooperative workers are not a multicore claim. The
[public integration record](public-worker-nested-public.md) retains the method,
spread and memory observations.

PW4 is the next implementation batch: owner-aware host services and cancellation
of real filesystem/process work, preserving unrelated scopes. PW5 then exercises
the developer-tool application and useful overlap; PW6 supplies the convenience
operation, broader generality matrix, guides and installed acceptance. The examples
programme's public-worker gap remains open. The existing website follow-up remains
gated on release acceptance; nothing is published by this completion review.

Browser exact-head run [53218773765](https://github.com/sproates/panackelty-browser/actions/runs/53218773765) passed on `1a57ec2cdcd51940283d070b1c8261456d215109`, including all three engines; publication was skipped. Core documentation run [53218926878](https://github.com/sproates/panackelty/actions/runs/53218926878) passed on `7dc59d60ca7d90e4598a0e35377e79e0520d5cde`. Merge reconciliation reuses those exact implementation/documentation results.
