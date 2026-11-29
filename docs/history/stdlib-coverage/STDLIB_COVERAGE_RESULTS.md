# Stdlib coverage results

> Archived delivery record. Status, commands and measurements below describe the
> original work. For current use, start with [the documentation index](../../README.md).

Verified hosted results, 29 November 2026.

Core PR #721 merged as `c85039c`; [hosted collection 46209316883](https://github.com/sproates/panackelty/actions/runs/46209316883) passed with 78 sessions over 103 production sources. [Publication 46210239490](https://github.com/sproates/panackelty-coverage/actions/runs/46210239490) passed, including live-file verification. The public source provenance identifies that exact core commit.

[Published report](https://coverage.panackelty.com/source/html/index.html).
The hosted figures match the local integration result below.

The published baseline was generated 2026-11-28T15:43:27.319Z from 72d7d1cd0607f78e598c988649a244cd8528f435.
The candidate combines the original corpus with all 47 stdlib contract cases.
This comparison separates newly measured modules and changed executable
denominators; it is not a like-for-like percentage improvement attributable only
to added tests. Core-method attribution and compile-time namespace classification
were corrected as part of this work.

| Measure | Published baseline | Verified integrated result |
| --- | --- | --- |
| lines | 87/345 (138 unavailable) | 907/1058 (0 unavailable) |
| functions | 46/111 (27 unavailable) | 290/316 (0 unavailable) |
| branches | 33/249 (82 unavailable) | 780/905 (0 unavailable) |

## Per-module executable start lines

New modules are labelled unmeasured in the earlier report, not assigned zero
coverage. Each entry shows covered/eligible lines and unavailable measurements.

| Module | Before | After | Source bytes |
| --- | --- | --- | --- |
| async_filesystem | Unmeasured | 2/2 (0 unavailable) | Newly measured |
| async_host | Unmeasured | 2/4 (0 unavailable) | Newly measured |
| bounded_filesystem | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| bytes | 2/2 (0 unavailable) | 2/2 (0 unavailable) | Unchanged |
| compiler_files | 3/4 (0 unavailable) | 4/4 (0 unavailable) | Unchanged |
| compiler_paths | 5/6 (0 unavailable) | 6/6 (0 unavailable) | Unchanged |
| compression/gzip | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| compression/gzip/async | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| compression/gzip/errors | Unmeasured | 43/43 (0 unavailable) | Newly measured |
| console | Unmeasured | 5/5 (0 unavailable) | Newly measured |
| console/async | Unmeasured | 5/5 (0 unavailable) | Newly measured |
| console/errors | Unmeasured | 28/28 (0 unavailable) | Newly measured |
| core | 0/97 (97 unavailable) | 97/97 (0 unavailable) | Unchanged |
| digest | Unmeasured | 4/4 (0 unavailable) | Newly measured |
| digest/sha256 | Unmeasured | 5/5 (0 unavailable) | Newly measured |
| digest/sha256/async | Unmeasured | 4/4 (0 unavailable) | Newly measured |
| digest/sha256/errors | Unmeasured | 31/31 (0 unavailable) | Newly measured |
| encoding/utf8 | Unmeasured | 43/43 (0 unavailable) | Newly measured |
| environment | 3/3 (0 unavailable) | 3/3 (0 unavailable) | Unchanged |
| environment/async | Unmeasured | 1/1 (0 unavailable) | Newly measured |
| filesystem_stage | Unmeasured | 7/7 (0 unavailable) | Newly measured |
| filesystem | 6/14 (6 unavailable) | 14/14 (0 unavailable) | Unchanged |
| filesystem/async | Unmeasured | 14/14 (0 unavailable) | Newly measured |
| filesystem/confined | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| filesystem/confined/async | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| filesystem/errors | Unmeasured | 89/89 (0 unavailable) | Newly measured |
| filesystem/legacy | Unmeasured | 15/15 (0 unavailable) | Newly measured |
| filesystem/legacy/async | Unmeasured | 15/15 (0 unavailable) | Newly measured |
| filesystem/staging | Unmeasured | 8/8 (0 unavailable) | Newly measured |
| filesystem/staging/async | Unmeasured | 8/8 (0 unavailable) | Newly measured |
| gzip | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| host | 2/7 (0 unavailable) | 3/7 (0 unavailable) | Unchanged |
| host/async | Unmeasured | 0/0 (0 unavailable) | Newly measured |
| http_runtime | Unmeasured | 24/25 (0 unavailable) | Newly measured |
| http_stream | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| http_transport | 0/1 (0 unavailable) | 1/1 (0 unavailable) | Unchanged |
| network/http_stream | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| network/http_stream/async | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| network/http_stream/errors | Unmeasured | 52/52 (0 unavailable) | Newly measured |
| network/tcp/async | Unmeasured | 34/35 (0 unavailable) | Newly measured |
| network/tcp/errors | Unmeasured | 68/69 (0 unavailable) | Newly measured |
| package_filesystem | Unmeasured | 2/2 (0 unavailable) | Newly measured |
| package_filesystem/async | Unmeasured | 1/1 (0 unavailable) | Newly measured |
| path | 3/3 (0 unavailable) | 3/3 (0 unavailable) | Unchanged |
| prelude | 0/0 (0 unavailable) | 0/0 (0 unavailable) | Unchanged |
| process | 0/8 (5 unavailable) | 1/8 (0 unavailable) | Unchanged |
| process/async | Unmeasured | 0/6 (0 unavailable) | Newly measured |
| process/errors | Unmeasured | 39/41 (0 unavailable) | Newly measured |
| process/legacy | Unmeasured | 0/4 (0 unavailable) | Newly measured |
| process/types | Unmeasured | 5/5 (0 unavailable) | Newly measured |
| state | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| state/async | Unmeasured | 3/3 (0 unavailable) | Newly measured |
| tcp_service | Unmeasured | 1/1 (0 unavailable) | Newly measured |
| tcp | 0/4 (0 unavailable) | 4/4 (0 unavailable) | Unchanged |
| testing_async | 1/1 (0 unavailable) | 1/1 (0 unavailable) | Unchanged |
| testing_commands | 0/77 (29 unavailable) | 0/77 (0 unavailable) | Unchanged |
| testing_files | 3/25 (0 unavailable) | 20/25 (0 unavailable) | Unchanged |
| testing | 12/16 (0 unavailable) | 13/16 (0 unavailable) | Unchanged |
| testing/filesystem | Unmeasured | 2/2 (0 unavailable) | Newly measured |
| testing/filesystem/async | Unmeasured | 16/19 (0 unavailable) | Newly measured |
| testing/process | Unmeasured | 0/1 (0 unavailable) | Newly measured |
| testing/process/async | Unmeasured | 0/29 (0 unavailable) | Newly measured |
| testing/reporting | Unmeasured | 16/18 (0 unavailable) | Newly measured |
| testing/reporting/async | Unmeasured | 16/18 (0 unavailable) | Newly measured |
| time | 5/8 (1 unavailable) | 7/8 (0 unavailable) | Unchanged |
| time/async | Unmeasured | 2/2 (0 unavailable) | Newly measured |
| time/errors | Unmeasured | 19/19 (0 unavailable) | Newly measured |
| validation | 42/69 (0 unavailable) | 69/69 (0 unavailable) | Unchanged |

The declaration-only runtime/bytecode re-export remains outside the executable
denominator. Exact-environment and testing subprocess fixtures retain separate
normal tests and explicit measurement exclusions. Native cancellation, ownership
and fault-injection checks are separate behavioural evidence. Neither this report
nor the improved source counts claim exhaustive native coverage.
