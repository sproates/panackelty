# Published HTTP startup comparison

26 December 2026. This completes the bounded startup comparison for the
independent HTTP pilot. It does not accept startup performance or close
[GI#106](https://github.com/sproates/panackelty/issues/106).

The owner subsequently selected the bounded dispatch optimisation recorded
[below](#bounded-dispatch-optimisation). Original published-release measurements
remain unchanged; the candidate is not a published toolchain.

The independent application adds noticeable launch overhead. Across two local
passes, its repeat-launch median to a correct HTTP response was 0.56–0.73 seconds,
against 0.24–0.27 seconds for the bundled command. The same servers executed
directly through their VMs reached a correct response in about 0.02 seconds,
including the measurement harness. The next useful optimisation target is
managed application dispatch, rather than the HTTP implementation.

## Matched workload and limits

The host was an Apple M5 Pro, arm64, macOS 26.5 (25F71). Both disposable homes
used published alpha.19 managers and retained alpha.18 runtimes. One retained
the default bundled HTTP selection; the other installed official HTTP 0.1.0,
which pins alpha.18. Acquisition, installation and compilation finished before
timing. The normal user installation was untouched.

The official source archive SHA-256 was
`603ac64ca5386a0d527ac486a5f6a6eecc77fd7dfdb28d28632eee5cb46f9746`.
Manager identity, application identity and host information are captured by the
[diagnostic launcher](../../../tests/http_startup_profile.sh). The two direct-VM
controls use each selection's actual VM and bytecode; they are diagnostic controls,
not suggested replacements for integrity checks or managed invocation.

Each pass runs seven rounds in alternating order. Round zero is reported
separately as the first observed launch in that pass. It is **not cold-cache
evidence**: installation and identity checks have already touched the files,
and the second pass reuses the homes. No filesystem cache flush or reboot occurs.
The six subsequent rounds supply the repeat-launch statistics.

Two operations are timed with `/usr/bin/time -p`:

- `http-server --version`, checking the exact expected version output.
- Start the server on a loopback port, request a fixed small file, and compare
  its complete response body with the file. Time ends after the comparison;
  server termination happens outside the timed command.

The readiness probe includes shell/curl overhead and 10 ms polling sleeps. The
timer reports hundredths of a second; a displayed zero does not mean zero work.
Each server receives the same root, cache and index options. Every sample checks
correctness and stops on failure. No network acquisition occurs in the timed path.

This is a local desktop comparison, not Linux acceptance, a throughput benchmark
or an isolated-machine performance promise. The host was doing other work
(load averages around 3–4); variation is retained below. Neither pass justifies
millisecond precision or a universal slowdown ratio.

## Results

Repeat-launch median, with observed minimum–maximum in parentheses, seconds:

| Pass | Selection | Version command | Correct HTTP response |
| --- | --- | --- | --- |
| Initial | Bundled | 0.220 (0.18–0.39) | 0.270 (0.21–0.34) |
| Initial | Independent | 0.545 (0.51–0.78) | 0.725 (0.53–0.81) |
| Final | Bundled | 0.195 (0.18–0.24) | 0.235 (0.22–0.28) |
| Final | Independent | 0.540 (0.46–0.83) | 0.555 (0.51–0.77) |
| Initial | Direct bundled VM | 0.000 (0.00–0.00) | 0.020 (0.02–0.02) |
| Initial | Direct independent VM | 0.000 (0.00–0.00) | 0.020 (0.02–0.02) |
| Final | Direct bundled VM | 0.000 (0.00–0.00) | 0.020 (0.02–0.03) |
| Final | Direct independent VM | 0.000 (0.00–0.00) | 0.020 (0.02–0.10) |

The independent selection adds about 0.32–0.46 seconds to the observed readiness
medians. There is no evidence here that independent packaging makes the HTTP
server itself materially slower once reached. Serving throughput was not measured.

All samples below are seconds in round order, with round zero first:

| Pass | Selection / operation | Rounds 0–6 |
| --- | --- | --- |
| Initial | Bundled / version | 0.23, 0.18, 0.21, 0.27, 0.39, 0.21, 0.23 |
| Initial | Bundled / ready | 0.24, 0.21, 0.30, 0.34, 0.30, 0.24, 0.24 |
| Initial | Independent / version | 0.47, 0.51, 0.78, 0.61, 0.57, 0.52, 0.52 |
| Initial | Independent / ready | 0.58, 0.53, 0.74, 0.81, 0.71, 0.56, 0.74 |
| Initial | Direct bundled / version | 0.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| Initial | Direct bundled / ready | 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02 |
| Initial | Direct independent / version | 0.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| Initial | Direct independent / ready | 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02 |
| Final | Bundled / version | 0.38, 0.20, 0.23, 0.18, 0.19, 0.18, 0.24 |
| Final | Bundled / ready | 0.37, 0.24, 0.28, 0.26, 0.23, 0.22, 0.23 |
| Final | Independent / version | 0.78, 0.83, 0.57, 0.46, 0.56, 0.52, 0.49 |
| Final | Independent / ready | 0.64, 0.77, 0.66, 0.55, 0.56, 0.51, 0.53 |
| Final | Direct bundled / version | 0.00, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| Final | Direct bundled / ready | 0.03, 0.03, 0.03, 0.02, 0.02, 0.02, 0.02 |
| Final | Direct independent / version | 0.01, 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| Final | Direct independent / ready | 0.03, 0.02, 0.10, 0.03, 0.02, 0.02, 0.02 |

## Where to look next

Three untampered component probes from the installed alpha.19 distribution gave:

| Control | Three samples (seconds) |
| --- | --- |
| Application tree verification (`app-verify`) | 0.03, 0.02, 0.02 |
| Official HTTP ownership validation, including tree verification | 0.09, 0.07, 0.08 |
| One manager generation validation | 0.05, 0.05, 0.05 |

These controls overlap and omit other launch work. Their times must not be added
as if they were a complete profile. They show that tree hashing alone does not
explain the observed cost.

A separate untimed PATH-wrapper trace counted 113 selected external utilities
for bundled launch and 244 for independent launch. The latter included 76 `cat`,
65 `find`, 53 `wc`, 12 `awk` and 9 checksum invocations. These are counts of the
listed wrapped utilities, not total processes or a measured attribution of time.
Native supervisors, shell builtins and VM processes are not counted.

Source inspection explains the additional work: application invocation opens and
validates the active manager generation, validates the supplied pinned generation,
checks storage, acquires a lease and verifies the selected application and official
HTTP ownership. The bootstrap has already performed generation/runtime checks.
Those checks protect different handoffs; their apparent repetition is not proof
that any can safely be removed.

The recommended next slice is to trace those handoffs precisely and consolidate
repeated record reads or external utility calls within a single validated
snapshot. Preserve generation pinning, permissions, digest verification, leases,
concurrent mutation behaviour and refusal of damaged state. Compare a candidate
against this same workload before claiming an improvement. No optimisation,
performance acceptance or Linux follow-up is silently authorised by this record.

## Reproduction and validation

Create two disposable homes with `scripts/install.sh --version 0.1.0-alpha.19
--no-configure-path --bin-dir <home>/bin`, passing the corresponding `HOME` to
each invocation. Install retained alpha.18 in both using `panack toolchain install
0.1.0-alpha.18`. In the independent home only, run `panack update http-server
--version 0.1.0`. Then run:

```sh
sh tests/http_startup_profile.sh /absolute/bundled-home /absolute/independent-home /absolute/new-results-directory
```

The script refuses an existing results directory or a bundled home that actually
selects an independent HTTP application. It records identities, samples, component
timings, utility counts and server/error logs. It compiles only the existing C
test client's port-allocation helper; it never rebuilds the language or server.
Do not use a real user installation as either home: managed launches write leases.

Both local passes checked every version response and HTTP body. The final pass
also exercised the component probes and untimed traces. Focused failure probes
cover an immediately failed server and a mismatched response body; shell syntax,
documentation links and whitespace are checked. No full verification ran.
Production files, release assets and the website are unchanged. This investigation
has no separate issue; GI#106 remains open and no broader acceptance is claimed.

## Bounded dispatch optimisation

The follow-up removes duplicate validation within an application-admission phase.
After `manager_open`, the adapter validates a supplied pinned generation separately
only when it differs from the generation just checked. Managed paths also rely
on that complete validator's registry checks instead of immediately repeating
the registry size, syntax and uniqueness checks. Legacy application storage
retains its standalone registry validation.

Bootstrap admission, application admission, refresh under the mutation lock and
refresh under the lease gate remain separate validation boundaries. In particular,
the adapter does not reuse a pre-lock verdict after acquiring either gate.
Permissions, registry bounds/grammar, original-byte generation digests, official
HTTP ownership, application tree verification and invocation lifetimes remain.
There is no persisted cache or new protocol.

The experiment uses newly prepared disposable published installations on the same
host. Only `applications.sh` and its generated function-only `application-driver.sh`
are replaced in the independent home's alpha.19 runtime. All server, VM, package
tool, bootstrap and bundled-control bytes remain unchanged. This deliberate
candidate substitution is not signed-release or installed-archive acceptance.

Four block passes produced these repeat-launch medians (seconds):

| Pass, in execution order | Bundled version / ready | Independent version / ready |
| --- | --- | --- |
| Baseline 1 | 0.205 / 0.250 | 0.560 / 0.530 |
| Candidate 1 | 0.225 / 0.255 | 0.410 / 0.480 |
| Baseline 2 | 0.185 / 0.250 | 0.490 / 0.600 |
| Candidate 2 | 0.225 / 0.265 | 0.545 / 0.615 |

The second block comparison did not confirm a latency improvement. Rather than
discarding it, the final bounded check alternated baseline/candidate adapters
within ten rounds in the same independent home, reversing order on even rounds.
Both variants incur the same untimed copy step before launch. The
[paired diagnostic](../../../tests/http_dispatch_profile.sh) saves and restores
the original adapters, checks each version and response body, and excludes
adapter copying and server termination from timing. No other test suite ran
concurrently with these measurements.

| Round | Baseline version | Candidate version | Baseline ready | Candidate ready |
| --- | --- | --- | --- | --- |
| 1 | 0.83 | 0.56 | 0.71 | 0.51 |
| 2 | 0.49 | 0.42 | 0.54 | 0.47 |
| 3 | 0.60 | 0.54 | 0.71 | 0.49 |
| 4 | 0.46 | 0.47 | 0.57 | 0.46 |
| 5 | 0.50 | 0.47 | 0.58 | 0.56 |
| 6 | 0.48 | 0.40 | 0.79 | 0.52 |
| 7 | 0.48 | 0.42 | 0.55 | 0.55 |
| 8 | 0.73 | 0.44 | 0.65 | 0.53 |
| 9 | 0.48 | 0.43 | 0.55 | 0.61 |
| 10 | 0.48 | 0.59 | 0.62 | 0.59 |
| Median | 0.485 | 0.455 | 0.600 | 0.525 |

The readiness median improves by 0.075 seconds (12.5%); the median paired
readiness difference is 0.09 seconds. Eight readiness pairs improve, one ties
and one regresses. Version-command medians improve by 0.03 seconds. Independent
launch uses 209 counted external utilities instead of 244, a repeatable reduction
of 35 calls. These observations support retaining this small simplification,
not a universal speed guarantee or acceptance of the remaining half-second cost.

Reproduce the paired check with an already installed disposable independent home,
the original published `applications.sh` saved outside its runtime, and the
candidate source file:

```sh
sh tests/http_dispatch_profile.sh /absolute/disposable-home /absolute/baseline-applications.sh scripts/applications.sh /absolute/new-paired-results
```

The focused admission fixture exercises current and distinct pinned generations,
duplicate and malformed registries with valid digests, over-limit registries,
damaged digests and legacy storage. Protocol-3 fault injection changes registry
contents and recomputes their digest after initial admission, at both mutation
and lease gates; the adapter must refuse the changed state before dispatch.
Manager generation, protected entry, HTTP ownership/recovery and protected
installation fixtures provide the surrounding lifecycle checks. This change
does not select full verification, publish a release or close GI#106.
