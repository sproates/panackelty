# B5 installed-user command transcript

Agent evidence for the [installed replay](idiomatic-b5-installed.md). Paths are
normalised: `$WORK` is the owned temporary tree, `$REPO` the checkout, `$HOME` the
existing user directory. No HOME reassignment occurred. Commands 01–59 precede
the correction; 60–63 are the labelled follow-up. All command statuses, including
unsuccessful operator attempts, are retained. Selected outputs below substantiate
the important outcomes; unchanged repeated help, inventory and reports are omitted.

## Commands and statuses

```text
01-version (exit 0)
cwd=$HOME/Documents/ChatGPT/Panackelty (personal project)
command=$HOME/.local/bin/panack --version
02-list-before (exit 0)
cwd=$HOME/Documents/ChatGPT/Panackelty (personal project)
command=$HOME/.local/bin/panack list
03-ledger-info-before (exit 1)
cwd=$HOME/Documents/ChatGPT/Panackelty (personal project)
command=$HOME/.local/bin/panack info ledger
04-dev-info-before (exit 1)
cwd=$HOME/Documents/ChatGPT/Panackelty (personal project)
command=$HOME/.local/bin/panack info dev-tools
05-ledger-pack-list (exit 0)
cwd=$WORK/author/ledger
command=$HOME/.local/bin/panack pack --list
06-ledger-pack (exit 0)
cwd=$WORK/author/ledger
command=$HOME/.local/bin/panack pack --output $WORK/recipient/ledger.tar.gz
07-dev-pack-list (exit 0)
cwd=$WORK/author/developer_tools
command=$HOME/.local/bin/panack pack --list
08-dev-pack (exit 0)
cwd=$WORK/author/developer_tools
command=$HOME/.local/bin/panack pack --output $WORK/recipient/dev-tools.tar.gz
09-ledger-install (exit 0)
cwd=$WORK/recipient
command=$HOME/.local/bin/panack install ./ledger.tar.gz --offline
10-dev-install (exit 0)
cwd=$WORK/recipient
command=$HOME/.local/bin/panack install ./dev-tools.tar.gz --offline
11-ledger-info (exit 0)
cwd=$WORK/recipient
command=$HOME/.local/bin/panack info ledger
12-dev-info (exit 0)
cwd=$WORK/recipient
command=$HOME/.local/bin/panack info dev-tools
13-ledger-help (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger --help
14-ledger-balanced (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/balanced.json
15-ledger-discrepancy (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/discrepancy.json --json
16-dev-tasks (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack dev-tools tasks ../recipient/tasks.example.json
17-dev-message (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack dev-tools task ../recipient/tasks.example.json message
18-dev-inspect (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack dev-tools task ../recipient/tasks.example.json inspect
19-ledger-recovered (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
20-dev-failure (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack dev-tools task ../recipient/tasks.review.json review-report
21-partial-staged (exit 0)
cwd=$WORK/unrelated
command=/bin/cat $WORK/recipient/staged.txt
22-unpublished (exit 1)
cwd=$WORK/unrelated
command=/bin/ls $WORK/recipient/published.txt
23-dev-recovered (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack dev-tools task ../recipient/tasks.review.json review-report
24-published (exit 0)
cwd=$WORK/unrelated
command=/usr/bin/cmp $WORK/recipient/source.txt $WORK/recipient/published.txt
25-ledger-recovered (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
26-ledger-v2-pack (exit 0)
cwd=$WORK/author-ledger-v2
command=$HOME/.local/bin/panack pack --output $WORK/recipient/ledger-v2.tar.gz
27-ledger-update (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack update ledger --source $WORK/recipient/ledger-v2.tar.gz --offline
28-ledger-updated-info (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
29-ledger-updated-run (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
30-ledger-rollback (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack rollback ledger
31-ledger-rollback-info (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
32-ledger-rollback-run (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
33-pack-no-lock (exit 0)
cwd=$WORK/probe-no-lock
command=$HOME/.local/bin/panack pack --output $WORK/recipient/no-lock.tar.gz
34-refresh-lock (exit 1)
cwd=$WORK/author-ledger-v2
command=$HOME/.local/bin/panack deps lock --project panack.json
35-repack-v2 (exit 0)
cwd=$WORK/author-ledger-v2
command=$HOME/.local/bin/panack pack --output $WORK/recipient/ledger-v2-fixed.tar.gz
36-update-fixed (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack update ledger --source $WORK/recipient/ledger-v2-fixed.tar.gz --offline
37-info-fixed (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
38-run-fixed (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
39-rollback-fixed (exit 1)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack rollback ledger
40-info-rollback (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
41-run-rollback (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
42-update-lock (exit 0)
cwd=$WORK/author-ledger-v2
command=$HOME/.local/bin/panack deps update --project panack.json
43-pack-refreshed (exit 0)
cwd=$WORK/author-ledger-v2
command=$HOME/.local/bin/panack pack --output $WORK/recipient/ledger-v2-refreshed.tar.gz
44-update-refreshed (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack update ledger --source $WORK/recipient/ledger-v2-refreshed.tar.gz --offline
45-info-refreshed (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
46-run-refreshed (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
47-rollback-refreshed (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack rollback ledger
48-info-restored (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
49-run-restored (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
50-ledger-uninstall (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack uninstall ledger
51-dev-uninstall (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack uninstall dev-tools
52-list-after (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack list
53-list-restored (exit 0)
cwd=$WORK/unrelated
command=/usr/bin/cmp $WORK/02-list-before.stdout $WORK/52-list-after.stdout
54-no-lock-install (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack install $WORK/recipient/no-lock.tar.gz --offline
55-no-lock-info (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack info ledger
56-no-lock-run (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack ledger reconcile ../recipient/corrected.json --json
57-no-lock-uninstall (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack uninstall ledger
58-final-list (exit 0)
cwd=$WORK/unrelated
command=$HOME/.local/bin/panack list
59-final-list-restored (exit 0)
cwd=$WORK/unrelated
command=/usr/bin/cmp $WORK/02-list-before.stdout $WORK/58-final-list.stdout
60-followup-extract (exit 0)
cwd=$HOME/Documents/ChatGPT/Panackelty (personal project)
command=/usr/bin/tar -xzf $WORK/recipient/ledger-v2.tar.gz -C $WORK/followup-stale
61-followup-pack (exit 1)
cwd=$WORK/followup-stale
command=$REPO/bin/panack pack --output $WORK/followup-rejected.tar.gz
62-followup-archive-absent (exit 0)
cwd=$WORK/followup-stale
command=test ! -e $WORK/followup-rejected.tar.gz
63-followup-checksum-absent (exit 0)
cwd=$WORK/followup-stale
command=test ! -e $WORK/followup-rejected.tar.gz.sha256
```

## 02-list-before

```text
stdout:
http-server  Serve a local directory (bundled with Panackelty)
```

## 14-ledger-balanced

```text
stdout:
Ledger EUR
Transactions: 2
Opening: 100
Net movement: -10.05
Expected closing: 89.95
Calculated closing: 89.95
Difference (calculated - expected): 0
Checkpoints: 2; mismatches: 0
Result: reconciled
Entries:
purchase: amount=-12.55; balance=87.45; expected=87.45; difference=0
refund: amount=2.5; balance=89.95; expected=89.95; difference=0
```

## 15-ledger-discrepancy

```text
stdout:
{"version":1,"unit":"EUR","opening":0,"expected_closing":0,"calculated_closing":0,"net_movement":0,"difference":0,"checkpoints":2,"mismatches":1,"reconciled":false,"entries":[{"id":"receipt","amount":10,"balance":10,"expected_balance":8,"difference":2},{"id":"reversal","amount":-10,"balance":0,"expected_balance":0,"difference":0}]}
```

## 20-dev-failure

```text
stderr:
task review-report/stage
task review-report/review
cat: approval.txt: No such file or directory
review-report/review: process exited 1
```

## 21-partial-staged

```text
stdout:
Report for installed recipient
```

## 26-ledger-v2-pack

```text
stdout:
Packed: /private$WORK/recipient/ledger-v2.tar.gz
Checksum: /private$WORK/recipient/ledger-v2.tar.gz.sha256
stderr:
wrote /var/folders/x2/vmjmcsfx0cgcm2vgzbp59jzm0000gn/T//panack-pack.Xfx6IeV2/command.bc
ok
```

## 27-ledger-update

```text
stderr:
Preparing application...
panack: error[APP_INVALID]: The publisher's lockfile does not match this application.

Check the installation arguments or obtain a corrected application package from its publisher. Existing installed commands have not been replaced.
```

## 29-ledger-updated-run

```text
stdout:
{"version":1,"unit":"EUR","opening":0,"expected_closing":0,"calculated_closing":0,"net_movement":0,"difference":0,"checkpoints":2,"mismatches":0,"reconciled":true,"entries":[{"id":"receipt","amount":10,"balance":10,"expected_balance":10,"difference":0},{"id":"reversal","amount":-10,"balance":0,"expected_balance":0,"difference":0}]}
```

## 30-ledger-rollback

```text
stderr:
panack: no retained previous revision; nothing activated
```

## 34-refresh-lock

```text
stderr:
panack: error[PKG_LOCK_STALE]: Cannot use the lockfile because the project manifest has changed since the lockfile was created.

  Project: /private$WORK/author-ledger-v2/panack.json
  Lockfile: /private$WORK/author-ledger-v2/panack.lock.json

The package definitions no longer match the lockfile. Panack checks the complete manifest files, so formatting changes also require the lockfile to be updated.

If the change was unintended, restore the previous package definition. Otherwise, review the change before running panack deps update. Updating the lockfile may select different package versions or contents.
```

## 44-update-refreshed

```text
stderr:
Preparing application...
wrote $HOME/.local/share/panackelty/applications-v1/versions/app.bXT0dktK/commands-bytecode/ledger.bc
ok
Updated application; previous revision retained.
Installed: panack ledger
```

## 45-info-refreshed

```text
stdout:
examples.ledger
0.1.1
0.1.0-alpha.20
examples.ledger
Commands:
ledger
Source: /private$WORK/recipient/ledger-v2-refreshed.tar.gz
Source kind: archive
Source SHA-256: 1d4c364dc699431d9ac3b20828d9a72644895a62be8152b160c4e11a0b1efc88
```

## 47-rollback-refreshed

```text
stderr:
ok
Application rollback complete; exact pinned contents activated.
```

## 48-info-restored

```text
stdout:
examples.ledger
0.1.0
0.1.0-alpha.20
examples.ledger
Commands:
ledger
Source: /private$WORK/recipient/ledger.tar.gz
Source kind: archive
Source SHA-256: d224d1bad6b138fc2d963bf4204b8f77bbfe5a5a48d42d9cf8d8439d95d55345
```

## 55-no-lock-info

```text
stdout:
examples.ledger
0.1.0
0.1.0-alpha.20
examples.ledger
Commands:
ledger
Source: /private$WORK/recipient/no-lock.tar.gz
Source kind: archive
Source SHA-256: de1d80cf4b89fa9429b09f95fae7adef83ae2a6bf522f28b9ece36b23d274035
```

## 56-no-lock-run

```text
stdout:
{"version":1,"unit":"EUR","opening":0,"expected_closing":0,"calculated_closing":0,"net_movement":0,"difference":0,"checkpoints":2,"mismatches":0,"reconciled":true,"entries":[{"id":"receipt","amount":10,"balance":10,"expected_balance":10,"difference":0},{"id":"reversal","amount":-10,"balance":0,"expected_balance":0,"difference":0}]}
```

## 61-followup-pack

```text
stderr:
panack: error[PKG_LOCK_STALE]: Cannot use the lockfile because the project manifest has changed since the lockfile was created.

The package definitions no longer match the lockfile. Panack checks the complete manifest files, so formatting changes also require the lockfile to be updated.

If the change was unintended, restore the previous package definition. Otherwise, review the change before running panack deps update. Updating the lockfile may select different package versions or contents.
```
