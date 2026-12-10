> Current decision: coverage now has an independent GitHub Pages publisher in
> [`sproates/panackelty-coverage`](https://github.com/sproates/panackelty-coverage),
> verified live in run `36933404078`. The combined-site coverage attachment and
> refresh design below is historical and superseded. Website cutover is verified;
> remaining schedule/core-only and cold/warm timing acceptance are tracked in [#187's current roadmap state](../docs/roadmap/records/current-status-and-grooming-2026-10-01.md#next-fast-website-ci-and-prepared-browser-test-environments).

# Validation profiling baseline

## GI#789 terminal equality, 10 December 2026

Both variants are rejected. Production runtime source is restored to 76a23978;
only regression tests and evidence are retained. Terminal-frame deferral was
confirmed in assembly, but neither variant improved compiler performance.

The equality routine previously reserved its structural-traversal workspace
before checking identity, kinds or scalar values. The first variant below separates
allocation-free pair comparison from the iterative structural walker. Terminal
roots, including empty named and sequence values, return without entering that
walker; nonempty equal-header roots carry their already-compared child spans
into it. Each pair is classified once.

Endpoint containment is still rejected before identity and kind checks. Exact
numeric helpers, byte comparisons, named-header order and ordered collection
semantics are unchanged. Root accounting retains capacity 32 and the same
32-to-64-to-128 growth points, allocation order and cleanup. Values remain
borrowed; there is no schema, layout, cache or bytecode-version change.

### Validation

New tests cover scalar identities and kind distinctions, exact decimal values
and negative zero, embedded-NUL bytes, empty named/sequence values, resource
identity, mixed siblings, shared nested children and ordered array/set/map
comparisons. Endpoint flags reject before identity, kind mismatch and child
access, with actual flag propagation also covered by existing worker tests.

Fault tests at structural depths 31, 32, 33, 64 and 65 assert exact growth
attempts, failure results and allocation cleanup, including early and deepest
mismatches and identity shortcuts. Existing 30,000-deep graph and collection
caller tests remain. The new assertions also pass against the unchanged baseline
value implementation in isolated normal/fault links.

Focused normal and ASan/UBSan value-depth module/fault suites and full native
module suites pass, including real worker endpoint checks. Fault value-depth
mode also executes its existing preceding service checks. Broader default fault,
typed-execution, snapshot, policy and bundle checks were gated on a worthwhile
performance result; they were not run for this rejected variant. Native sanitizer
module runs use detect_leaks=0 and halt_on_error=1. Canonical full programme
acceptance remains pending.

### Assembly check

The first ordinary-static split and a standard `static inline` classifier both
left the traversal walker inlined into `value_equal`. Object assembly still
showed eager large-frame setup, so neither form was benchmarked. A private
GCC/Clang-guarded `noinline` annotation on the walker now preserves the intended
boundary. Other compilers have a plain-C fallback with identical semantics;
frame deferral is not guaranteed there. No global compiler flags change.

Final linked binary inspection uses the same before/candidate binaries pinned
below. Exact commands, from the core checkout:

```sh
otool -tvV build/performance-remediation/direct-call-index-vm | sed -n '/^_value_equal:/,/^_copy_text:/p' > /tmp/panack-terminal-equality-before.asm
otool -tvV build/performance-remediation/terminal-equality-vm | sed -n '/^_value_equal:/,/^_copy_text:/p' > /tmp/panack-terminal-equality-linked-vm.asm
```

The baseline reserves `0x60 + 0x410 = 0x470` (1,136 bytes) and sets up its stack
canary before endpoint/identity checks. The candidate rejects endpoint flags
before reserving any frame. Other terminal paths reserve `0x30` in `value_equal`
and `0x30` in its called classifier; only equal nonempty roots enter the private
walker, whose own reservation is `0x40 + 0x430 = 0x470`. These figures describe
the named functions' frames, excluding other callees.

This is terminal-frame deferral, not a reduction in structural traversal's
maximum stack usage. Public, walker and classifier frames can coexist, and
structural pairs gain helper-call overhead. Assembly proves code structure on
this build, not elapsed-time benefit. The paired measurements decide retention.

Candidate entry excerpt:

```text
_value_equal:
0000000100037a00	cbz	x0, 0x100037a0c
0000000100037a04	ldrb	w8, [x0, #0xc]
0000000100037a08	tbnz	w8, #0x0, 0x100037a18
0000000100037a0c	cbz	x1, 0x100037a20
0000000100037a10	ldrb	w8, [x1, #0xc]
0000000100037a14	tbz	w8, #0x0, 0x100037a20
0000000100037a18	mov	w0, #0x2
0000000100037a1c	ret
0000000100037a20	sub	sp, sp, #0x30
0000000100037a24	stp	x29, x30, [sp, #0x20]
0000000100037a28	add	x29, sp, #0x20
0000000100037a2c	mov	x2, sp
0000000100037a30	bl	_equality_pair
0000000100037a34	cbz	w0, 0x100037a48
0000000100037a38	ldr	x8, [sp, #0x10]
0000000100037a3c	cbz	x8, 0x100037a48
0000000100037a40	mov	x0, sp
0000000100037a44	bl	_equality_walk
0000000100037a48	ldp	x29, x30, [sp, #0x20]
0000000100037a4c	add	sp, sp, #0x30
0000000100037a50	ret
_equality_pair:
```


### Measurements and disposition

Baseline revision: 76a23978b275c3c49635f55c7c50727509bc642f. Its runtime is
identical to the preceding retained direct-call index checkpoint. Before VM
SHA-256: `1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d`. Candidate VM SHA-256:
`b8bb6bbf3ed95d458cd700c3e330ffc57dc7965acdcdd1b46564659491186a46`, retained locally as
build/performance-remediation/terminal-equality-vm. Product source SHA-256:
`b5a4431af512051b9514993f395f4e6377df9f8955f6e613abb05f346d872b26`.

The saved workloads are unchanged: the 10-body tree program, 50-body array
program and v9/v10 compiler self-compilation. Artifact hashes are checked by the
runner and recorded in each row. Compiler source and toolchain remain unchanged
from the preceding checkpoint: Apple M5 Pro, macOS 26.5, Apple Clang 21, default
O2 and the same libraries. The v10 compiler also emits the identical v9 artifact.

The fixed protocol uses 12 labelled warm-up launches, then 48 measured launches.
Each workload/format has four adjacent before/after pairs with each order twice.
No observations are excluded or pooled with earlier series. Medians average the
middle two observations. Builds and checks finish before serial timing starts.
OS activity, CPU frequency and binary placement remain uncontrolled; wall
precision is 0.01 seconds. Exact stdout and emitted compiler bytes are asserted
before each observation is recorded. Emitted copies are then deleted; runner
assertions, completion and raw logs are the retained evidence for that equality.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.675 (1.66–1.70) | 1.660 | 62.59 | 42640456645.5 |
| retention | after9 | 1.715 (1.69–1.75) | 1.695 | 62.58 | 42563632811.5 |
| retention | before10 | 2.045 (1.98–2.10) | 2.025 | 62.63 | 54691132252.5 |
| retention | after10 | 2.020 (2.00–2.05) | 2.010 | 62.61 | 54405507757.5 |
| arrays | before9 | 0.675 (0.65–0.69) | 0.665 | 25.91 | 19274405800 |
| arrays | after9 | 0.675 (0.67–0.70) | 0.670 | 25.98 | 19274346478.5 |
| arrays | before10 | 0.860 (0.81–0.86) | 0.845 | 26.72 | 23868625268 |
| arrays | after10 | 0.825 (0.81–0.88) | 0.815 | 26.05 | 23870856515.5 |
| compiler | before9 | 18.940 (18.86–18.99) | 18.775 | 528.34 | 445875829713 |
| compiler | after9 | 20.420 (20.26–20.66) | 20.275 | 529.23 | 452185890643 |
| compiler | before10 | 22.125 (21.91–22.30) | 21.955 | 523.36 | 512894310326 |
| compiler | after10 | 23.430 (23.10–23.63) | 23.260 | 525.41 | 519464370114.5 |

Changes are ratios of medians, not medians of paired effects. Positive means
more time or instructions.

| Workload | Format | Wall change | User change | Instruction change | Paired wall deltas, rounds 1–4 (s) |
| --- | --- | --- | --- | --- | --- |
| retention | v9 | 2.39% | 2.11% | -0.18% | +0.06, -0.01, +0.09, +0.02 |
| retention | v10 | -1.22% | -0.74% | -0.52% | +0.05, -0.10, -0.05, +0.02 |
| arrays | v9 | 0.00% | 0.75% | -0.00% | +0.05, +0.01, -0.02, -0.01 |
| arrays | v10 | -4.07% | -3.55% | 0.01% | +0.02, +0.02, -0.04, -0.05 |
| compiler | v9 | 7.81% | 7.99% | 1.42% | +1.43, +1.80, +1.29, +1.51 |
| compiler | v10 | 5.90% | 5.94% | 1.28% | +1.19, +1.30, +1.31, +1.33 |

The first variant is rejected. Compiler wall medians rise 7.81% for v9 and
5.90% for v10; all four pairs for each format are slower. Compiler instructions
rise 1.42% and 1.28% respectively. Typed tree/array medians improve, but those
small-workload results do not justify the consistent compiler regressions.

A separately predeclared synthetic comparison (below) shows terminal gains
and structural losses. This supports investigating the observed classifier
calls as a cost, but neither series isolates them as the cause of the complete
workload regression. A distinct second variant inlines the classifier while
keeping the walker separate; it receives fresh measurements against the same
retained baseline. No first-variant observation is excluded or pooled.

### First-variant source patch

```diff
diff --git a/src/vm/value.c b/src/vm/value.c
index af47ac11..93e0f7d8 100644
--- a/src/vm/value.c
+++ b/src/vm/value.c
@@ -572,57 +572,71 @@ typedef struct {
     size_t count, next;
 } EqualityFrame;

-/* Values are borrowed throughout. State/resources retain identity semantics;
- * no traversal mutates a value or recursively consumes the native stack. */
-ValueEquality value_equal(const Value *a, const Value *b)
-{
-    if ((a && a->worker_endpoint_contained) || (b && b->worker_endpoint_contained)) {
-        return VALUE_EQUALITY_ERROR;
+/* Pair classification does not allocate or traverse children. Identity-bearing
+ * values retain their existing semantics, including nested pointer aliases. */
+static inline ValueEquality equality_pair(const Value *a, const Value *b, EqualityFrame *children)
+{
+    children->count = 0;
+    children->next = 1;
+    if (a == b) return VALUE_EQUAL;
+    if (a->kind != b->kind) return VALUE_UNEQUAL;
+    ValueEquality result = VALUE_EQUAL;
+    switch (a->kind) {
+    case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
+        result = pn_big_compare(&a->as.integer, &b->as.integer) == 0;
+        break;
+    case V_RAT:
+        result = pn_big_compare(&a->as.rational.numerator, &b->as.rational.numerator) == 0 &&
+                 pn_big_compare(&a->as.rational.denominator, &b->as.rational.denominator) == 0;
+        break;
+    case V_DEC:
+        result = decimal_compare(&a->as.decimal, &b->as.decimal) == 0;
+        break;
+    case V_STR: case V_BYTES: case V_PATH:
+        result = a->as.bytes.length == b->as.bytes.length &&
+                 !memcmp(a->as.bytes.data, b->as.bytes.data, a->as.bytes.length);
+        break;
+    case V_BOOL:
+        result = a->as.boolean == b->as.boolean;
+        break;
+    case V_UNIT: case V_VOID:
+        break;
+    case V_ARRAY: case V_SET: case V_MAP:
+        result = a->as.sequence.count == b->as.sequence.count;
+        children->count = a->as.sequence.count;
+        children->left = a->as.sequence.items; children->right = b->as.sequence.items;
+        break;
+    case V_RECORD: case V_VARIANT: case V_CLOSURE:
+        result = !strcmp(a->as.named.name, b->as.named.name) && a->as.named.count == b->as.named.count;
+        children->count = a->as.named.count;
+        children->left = a->as.named.values; children->right = b->as.named.values;
+        break;
+    default:
+        result = VALUE_UNEQUAL; /* Distinct identity-bearing values. */
+        break;
     }
+    return result;
+}
+
+/* Values are borrowed throughout; traversal never recursively consumes the
+ * native stack. Count the root frame to retain the exact growth schedule. */
+/* Keep traversal scratch out of terminal equality. Other compilers remain
+ * correct but may merge this frame into the public entry. */
+#if defined(__GNUC__) || defined(__clang__)
+__attribute__((noinline))
+#endif
+static ValueEquality equality_walk(EqualityFrame root)
+{
     EqualityFrame inline_frames[32], *frames = inline_frames;
-    size_t used = 0, capacity = 32;
-    ValueEquality result = VALUE_EQUAL;
+    size_t used = 1, capacity = 32;
+    frames[0] = root;
+    const Value *a = root.left[0], *b = root.right[0];
+    ValueEquality result;
     for (;;) {
-        Value *const *left = NULL, *const *right = NULL;
-        size_t count = 0;
-        if (a == b) goto advance;
-        if (a->kind != b->kind) { result = VALUE_UNEQUAL; break; }
-        switch (a->kind) {
-        case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
-            result = pn_big_compare(&a->as.integer, &b->as.integer) == 0;
-            break;
-        case V_RAT:
-            result = pn_big_compare(&a->as.rational.numerator, &b->as.rational.numerator) == 0 &&
-                     pn_big_compare(&a->as.rational.denominator, &b->as.rational.denominator) == 0;
-            break;
-        case V_DEC:
-            result = decimal_compare(&a->as.decimal, &b->as.decimal) == 0;
-            break;
-        case V_STR: case V_BYTES: case V_PATH:
-            result = a->as.bytes.length == b->as.bytes.length &&
-                     !memcmp(a->as.bytes.data, b->as.bytes.data, a->as.bytes.length);
-            break;
-        case V_BOOL:
-            result = a->as.boolean == b->as.boolean;
-            break;
-        case V_UNIT: case V_VOID:
-            break;
-        case V_ARRAY: case V_SET: case V_MAP:
-            result = a->as.sequence.count == b->as.sequence.count;
-            count = a->as.sequence.count;
-            left = a->as.sequence.items; right = b->as.sequence.items;
-            break;
-        case V_RECORD: case V_VARIANT: case V_CLOSURE:
-            result = !strcmp(a->as.named.name, b->as.named.name) && a->as.named.count == b->as.named.count;
-            count = a->as.named.count;
-            left = a->as.named.values; right = b->as.named.values;
-            break;
-        default:
-            result = VALUE_UNEQUAL; /* Distinct identity-bearing values. */
-            break;
-        }
+        EqualityFrame child;
+        result = equality_pair(a, b, &child);
         if (result == VALUE_UNEQUAL) break;
-        if (count) {
+        if (child.count) {
             if (used == capacity) {
                 if (capacity > SIZE_MAX / 2 / sizeof(*frames)) { result = VALUE_EQUALITY_ERROR; break; }
                 size_t next_capacity = capacity * 2;
@@ -632,11 +646,10 @@ ValueEquality value_equal(const Value *a, const Value *b)
                 if (frames != inline_frames) free(frames);
                 frames = next; capacity = next_capacity;
             }
-            frames[used++] = (EqualityFrame){left, right, count, 1};
-            a = left[0]; b = right[0];
+            frames[used++] = child;
+            a = child.left[0]; b = child.right[0];
             continue;
         }
-advance:
         while (used && frames[used - 1].next == frames[used - 1].count) used--;
         if (!used) break;
         EqualityFrame *frame = &frames[used - 1];
@@ -646,6 +659,17 @@ advance:
     return result;
 }

+ValueEquality value_equal(const Value *a, const Value *b)
+{
+    if ((a && a->worker_endpoint_contained) || (b && b->worker_endpoint_contained)) {
+        return VALUE_EQUALITY_ERROR;
+    }
+    EqualityFrame root;
+    ValueEquality result = equality_pair(a, b, &root);
+    if (result == VALUE_UNEQUAL || !root.count) return result;
+    return equality_walk(root);
+}
+
 char *copy_text(const char *text_value)
 {
     size_t n = strlen(text_value);
```

### Differential baseline reproduction

Working directory: the core checkout.
Baseline revision: 76a23978b275c3c49635f55c7c50727509bc642f; branch feature/typed-worker-transport.
Only product source changed by this contribution is src/vm/value.c. Tests changed: tests/unit/vm/value_depth.c and tests/unit/vm/native_faults.c. No ABI/layout changes.

#### Toolchain

```
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin25.5.0
Thread model: posix
InstalledDir: /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin
```

#### Candidate checks

All commands exited 0, sequentially. Normal and ASan/UBSan module and fault value-depth suites passed. After adding endpoint ordering assertions, affected module binaries were rebuilt and both module checks repeated successfully. Fault tests were unchanged by that addition. There were no sanitizer diagnostics. Fault mode also runs its existing preceding native service checks (39 typed service allocation sites). Real worker-endpoint coverage is checked separately in the full native module suites.

```sh
make -j4 native-module-build native-fault-build
build/vm/test_modules value-depth
build/fault/test_faults value-depth
make -j4 BUILD_DIR=build/sanitize CFLAGS='-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined' LDFLAGS='-fsanitize=address,undefined' native-module-build native-fault-build
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/vm/test_modules value-depth
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/fault/test_faults value-depth
make -j4 native-module-build
build/vm/test_modules value-depth
make -j4 BUILD_DIR=build/sanitize CFLAGS='-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined' LDFLAGS='-fsanitize=address,undefined' native-module-build
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/vm/test_modules value-depth
```

Build logs: /tmp/panack-terminal-equality-build.log and /tmp/panack-terminal-equality-sanitize-build.log.

#### Isolated baseline differential

The baseline is the unchanged value.c implementation, compiled twice and linked with current other VM objects and the new tests. This is not a clean full baseline build. Main build outputs and tracked sources were not replaced. Captured link scripts each contained exactly one command and were inspected before execution. Both baseline checks exited 0, printing `native value-depth contracts: ok` and `value-depth allocation failures: ok`. Exact allocation assertions for 31/32/33/64/65 levels, mismatches and injected failures passed unchanged against baseline.

```sh
git show 76a23978b275c3c49635f55c7c50727509bc642f:src/vm/value.c > /tmp/panack-terminal-equality-baseline-value.c
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -c /tmp/panack-terminal-equality-baseline-value.c -o /tmp/panack-terminal-equality-baseline-value.o
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h -c /tmp/panack-terminal-equality-baseline-value.c -o /tmp/panack-terminal-equality-baseline-fault-value.o
make -n -W tests/unit/vm/value_depth.c native-module-build | sed 's|build/vm/value.o|/tmp/panack-terminal-equality-baseline-value.o|g; s|build/vm/test_modules|/tmp/panack-terminal-equality-baseline-modules|g' > /tmp/panack-terminal-equality-baseline-module-link.sh
make -n -W tests/unit/vm/native_faults.c native-fault-build | sed 's|build/fault/value.o|/tmp/panack-terminal-equality-baseline-fault-value.o|g; s|build/fault/test_faults|/tmp/panack-terminal-equality-baseline-faults|g' > /tmp/panack-terminal-equality-baseline-fault-link.sh
sh /tmp/panack-terminal-equality-baseline-module-link.sh
sh /tmp/panack-terminal-equality-baseline-fault-link.sh
/tmp/panack-terminal-equality-baseline-modules value-depth
/tmp/panack-terminal-equality-baseline-faults value-depth
```

Link log: /tmp/panack-terminal-equality-baseline-link.log.

### Captured exact link commands

```sh
sh tests/profile_command.sh "native-build//tmp/panack-terminal-equality-baseline-modules" cc -I/opt/homebrew/opt/openssl@3/include  -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm  tests/unit/vm/native_modules.c tests/unit/vm/schema.c tests/unit/vm/schema_variants.c tests/unit/vm/decimal_format.c tests/unit/vm/value_depth.c tests/unit/vm/resumable.c tests/unit/vm/coverage.c tests/unit/vm/coverage_session.c tests/unit/vm/tasks.c tests/unit/vm/worker_execution.c tests/unit/vm/worker_service.c tests/unit/vm/worker_callable.c tests/unit/vm/worker_source.c tests/unit/vm/async.c tests/unit/vm/tcp.c tests/unit/vm/http.c tests/unit/vm/http_state.c tests/unit/vm/root_read.c tests/unit/vm/console_read.c tests/unit/vm/console_write.c tests/unit/vm/process_async.c tests/unit/vm/tcp_server.c tests/unit/vm/state.c build/vm/bigint.o build/vm/buffer.o build/vm/builtins.o build/vm/builtins_collections.o build/vm/builtins_http_state.o build/vm/builtins_numeric.o build/vm/builtins_text.o build/vm/builtins_vm.o build/vm/console_read.o build/vm/console_write.o build/vm/coverage.o build/vm/coverage_session.o build/vm/decode.o build/vm/digest.o build/vm/execute.o build/vm/filesystem_stage.o build/vm/gzip_stream.o build/vm/host.o build/vm/host_capabilities.o build/vm/host_types.o build/vm/http_runtime.o build/vm/http_state.o build/vm/http_transport.o build/vm/numeric.o build/vm/process_async.o build/vm/program.o build/vm/render.o build/vm/root_read.o build/vm/schema.o build/vm/snapshot.o build/vm/state.o build/vm/tasks.o build/vm/tcp.o build/vm/tcp_server.o build/vm/typed_native.o build/vm/utf8.o /tmp/panack-terminal-equality-baseline-value.o build/vm/verify.o build/vm/worker_group.o build/vm/worker_queue.o build/vm/worker_service.o build/vm/worker_wait.o -o /tmp/panack-terminal-equality-baseline-modules -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
sh tests/profile_command.sh "native-build//tmp/panack-terminal-equality-baseline-faults" cc -I/opt/homebrew/opt/openssl@3/include  -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h  tests/unit/vm/native_faults.c tests/unit/vm/root_read_faults.c tests/unit/vm/console_read_faults.c tests/unit/vm/console_write_faults.c tests/unit/vm/process_async.c build/fault/bigint.o build/fault/buffer.o build/fault/builtins.o build/fault/builtins_collections.o build/fault/builtins_http_state.o build/fault/builtins_numeric.o build/fault/builtins_text.o build/fault/builtins_vm.o build/fault/console_read.o build/fault/console_write.o build/fault/coverage.o build/fault/coverage_session.o build/fault/decode.o build/fault/digest.o build/fault/execute.o build/fault/filesystem_stage.o build/fault/gzip_stream.o build/fault/host.o build/fault/host_capabilities.o build/fault/host_types.o build/fault/http_runtime.o build/fault/http_state.o build/fault/http_transport.o build/fault/numeric.o build/fault/process_async.o build/fault/program.o build/fault/render.o build/fault/root_read.o build/fault/schema.o build/fault/snapshot.o build/fault/state.o build/fault/tasks.o build/fault/tcp.o build/fault/tcp_server.o build/fault/typed_native.o build/fault/utf8.o /tmp/panack-terminal-equality-baseline-fault-value.o build/fault/verify.o build/fault/worker_group.o build/fault/worker_queue.o build/fault/worker_service.o build/fault/worker_wait.o build/fault/injection.o -o /tmp/panack-terminal-equality-baseline-faults -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
```

#### Assembly evidence

Initial ordinary static helper split and subsequent standard inline classifier both retained eager 0x490 public stack reservation. Evidence: /tmp/panack-terminal-equality-initial-assembly.txt and /tmp/panack-terminal-equality-inline-assembly.txt. A narrowly guarded GCC/Clang noinline annotation on the private walker enforces the intended boundary, with a plain-C fallback. Unsupported compilers remain correct without a deferral guarantee.

```sh
make -j4 build/vm/value.o
otool -tvV build/vm/value.o | sed -n '/^_value_equal:/,/^_copy_text:/p' > /tmp/panack-terminal-equality-final-assembly.txt
otool -tvV build/vm/test_modules | sed -n '/^_value_equal:/,/^_copy_text:/p' > /tmp/panack-terminal-equality-linked-assembly.txt
```

Final object and linked test binary agree: endpoint rejection occurs before stack reservation; public entry reserves 0x30 and calls equality_pair (0x30), and only an equal nonempty structural root calls equality_walk (0x40+0x430=0x470). This demonstrates terminal traversal-frame deferral, not lower overall structural stack use or measured performance. Public, walker and classifier frames may coexist for structural comparisons. No benchmark was run.

#### SHA-256 provenance

Captured after passing checks, before broader native checks. Includes all linked other objects and directly compiled test sources.

```
b5a4431af512051b9514993f395f4e6377df9f8955f6e613abb05f346d872b26  src/vm/value.c
b6927661a9684a8897aad081d719af80d497036d106c89449654bd17cf580a7e  /tmp/panack-terminal-equality-baseline-value.c
b7cc0b3b1c3cceec727692c715b604b34729e8949b5b54b7e908e0cdc60f06b5  /tmp/panack-terminal-equality-baseline-value.o
051c5f4780728ba6ca78e2d911053e0c5fb67d4f87c77a3f462cfcecdc1b8240  /tmp/panack-terminal-equality-baseline-fault-value.o
5bdf845f1e7ed5371a2fed641565307a1900908d2e4a499d49aa15b4aaa40ad3  /tmp/panack-terminal-equality-baseline-modules
edec340d1d53cb559eeeac5613e6d4c0d1df165854113c2d44e5692461b4205d  /tmp/panack-terminal-equality-baseline-faults
9f13c40f4c2a8007eed6d12bd4f246fb55d5b6c8e2c7ceb55ddbfe5262c3db6e  build/vm/test_modules
931d982fef3d14fffe4e1a1b4515ffd5d550bcdd4d1a03ad92832aa2ded03239  build/fault/test_faults
5df25a9fe943ab5c9392f07f5051d48e01254fd135d4b6590c8dbc9b9baebb73  build/sanitize/vm/test_modules
7491629b3bd5c4abcbf2cc26d9ea1ac4cb3e952b93862997bfcf4d5b38e48492  build/sanitize/fault/test_faults
051ded2463633838187cdb17005c3dea878714962065e42ae790f825cc2ad884  /tmp/panack-terminal-equality-initial-assembly.txt
051ded2463633838187cdb17005c3dea878714962065e42ae790f825cc2ad884  /tmp/panack-terminal-equality-inline-assembly.txt
8450704702e6497f373a413562400d5770007c28f4664e26d194b48616c6e638  /tmp/panack-terminal-equality-final-assembly.txt
a031a0dad7b5cf10d51527e00681300dc7d17a4764f1011c70ef2463a77be66c  /tmp/panack-terminal-equality-linked-assembly.txt
c31914f99e933272f19bb9e02b025d6796856d0f77a2e600127136491dbabfe7  tests/unit/vm/native_modules.c
4076417027b4c6b3211226cbe2d4b4c17e3a538acc7fb27dbe6ff0b62b0b9fab  tests/unit/vm/schema.c
44233c3595528dd3cf5ae85c01876e1a5603a7ec827f295e6c5ce81826f254bc  tests/unit/vm/schema_variants.c
b7d0606ae61964e7f0108a2f5103c29f74e85c1beb85150c7eb07c16c62c7e4c  tests/unit/vm/decimal_format.c
47861607c45f3baa9d3741dec2632f719b1215a54d70977e29c13853c15b37a4  tests/unit/vm/value_depth.c
3a854c5386d178661b8ca7a4696c6416d2055c242f1cedab2ebfadf190503fab  tests/unit/vm/resumable.c
284fce4da29b9e5eda84205c8d2c8a3aceb735eaa08ff557416ceb48a5a6b4d0  tests/unit/vm/coverage.c
890078abf15b7ee3b5501bdebf24cb0b7683600afa01c94d549bcbf9bb5a83d3  tests/unit/vm/coverage_session.c
5cf9172cc74152a7d58894b413fef51aa46e05a06cc445f2d2bc2e8ec3f6a8d7  tests/unit/vm/tasks.c
ce1f81358b164aa8998bb33b9942b7d7c2ce9a970247cc721f16078793e0d986  tests/unit/vm/worker_execution.c
18e9d093c75bed54088e50f11d1a51796ca2a74d0f5c8682bb9551a2737fc3c0  tests/unit/vm/worker_service.c
8f63d2ca698b125c009d2cdf529b582ec225a2bda4fa1b35c22e99b1e04efb88  tests/unit/vm/worker_callable.c
db2ebf7358559b8318a74fec67f7520ada7f586bec99d8963a75cbf457c46ea8  tests/unit/vm/worker_source.c
7e5dab0f27958c0b1803bf61b39512371870219f4a42fffd05f5c773f6a2482f  tests/unit/vm/async.c
c8a0001bdb19d586dcc58a44136030f6704d42f22372e88eb17a7ec921a0ba43  tests/unit/vm/tcp.c
102427a09a55255d8890772c36c1151070fea3e0ae877189c7e73110512bdc60  tests/unit/vm/http.c
a5ab589b76b9280c7b553fb3a68796f914c7a0e444fdc41f778b2b3c96a90e17  tests/unit/vm/http_state.c
1791f8f628141442aef8adeed639250595663a2470751c95cdc23c804d24d166  tests/unit/vm/root_read.c
a4dc00c53bb4f43b2309b3600dd2af2680e4080384547f1072ace5a83185c5a1  tests/unit/vm/console_read.c
a5f6936fae6fbd3fbe7b5576b35d22c3076015e149d335b15dfb4d7ec34b56d8  tests/unit/vm/console_write.c
f17ecbecef2b34573675bfafbff6c4be7386b1b5adcec8bb72696d322c9524a3  tests/unit/vm/process_async.c
a3e2fe118111b1f22d8620bd567adeaaccd8527e980ecba69438af0d6a72d1d3  tests/unit/vm/tcp_server.c
455fbc7982f2e04c8d093da14ecea69c386d559880c26dbb68b94f8c37c817d3  tests/unit/vm/state.c
9f705aee3ec90d8a3e7d2c3312383144545defa4102d54d69dd5a1beaa638bdb  build/vm/bigint.o
5d1d31817c0fc8015ecfa061615d46493f935029251edf4be5a0ac351dc13c93  build/vm/buffer.o
b46f03de1f3323a0578f0aa01a33bc8cb71b8c4a44614b2c869fb1e8676fc2ce  build/vm/builtins.o
4c8369fd0c000d3fe28b69481843ff7649f4853dc7946f3f4292d26a06ad51e6  build/vm/builtins_collections.o
b8675cbb65a6d5759d7c52538e899ba62090d236b0c8cd1e8487e467316f90b4  build/vm/builtins_http_state.o
d6ccc6c12c2a499224a59d9db398457336901991dd04f3d76703d4c43a0a3362  build/vm/builtins_numeric.o
a5bd110f18cf006c22ce1dcc04cc0daddafac3bf751e523e8b646a308dcad555  build/vm/builtins_text.o
8b7ef94d540965e39a0289c563930f054301848a7da0fc05132d2f8c801975e2  build/vm/builtins_vm.o
565fa3d21759fde8c7f62ae9d0787f6112fb0be07b09e2e12801f2262fd75946  build/vm/console_read.o
5a8fe39715d2987ec0947e44c898dcfe7eb06af6bf17c9866bfdfe25d41c3a67  build/vm/console_write.o
862610fa59394029466c1ce38c56a6510bde82f8fc576edffb40e9161cb648a6  build/vm/coverage.o
0dc9da621ecebd1340b23dc73cf63bb38c435daba4ddeadb89e484e3066f0c0f  build/vm/coverage_session.o
ff3311f1ed6d4e18aac1c098a74134936a66cff68380376b32ba3a4a6ceba424  build/vm/decode.o
e78f2d51d3c45f21778b4653c75cefa83f2ad69ad7f509a7fbbf41055ae23f7f  build/vm/digest.o
8cd53dd98bd205a3ac5b8f12a7e0880f041a82a289dbb417596f46e792b0f030  build/vm/execute.o
b590181be57a26d6c4c8757b820ee07c4a314f9e4411378fd9a6fbfff8bd6978  build/vm/filesystem_stage.o
7ac42f6c50430f69a41ff3d22aa23baf54777ef7fa7e79d010618610d972ec4b  build/vm/gzip_stream.o
dab116c177587488317eb99d76f6f503b582dba1f44f46c9ee396e161a94ba88  build/vm/host.o
ec0c5bddcf9697df43064838b81818f86b860bf7793fe7b6870d60d2bb90d41e  build/vm/host_capabilities.o
e5f5aa0f0f8e90ba6c73fdb74609889d476f941993d1205e3d4873adca2ae54c  build/vm/host_types.o
93b6ff4553889ca89d8d6855c6ce9e9a3e459420bd3209cda775f283c8f63096  build/vm/http_runtime.o
4ca122cbfb898a514a3c86572eba4d861135852b5ff938ecf4fc6e61bdcf839a  build/vm/http_state.o
8f6048d0b022a0516303f50aead3044ae363db6b1ce34ade001bd8310dd97287  build/vm/http_transport.o
d017ad425231efb143fe638576f68ea3f3fcc1fb3c3478144c19abe1061bed24  build/vm/numeric.o
f2e17f4508edb560581f4bf33977622fe53d6e32206364adf2d1beebd342e0ef  build/vm/process_async.o
b5dc3f39b653cf18d220ada4e78f3512f497b73c5d2a57a11202b0d18125497a  build/vm/program.o
325448e46dddd5d6d3ce32604202627a5ebadf03c841c1bd5d42ca64122b51fd  build/vm/render.o
30dbb9814899aa4995c7458c4c911bf53524c6b1a0547cfdf15c740d3a61cf14  build/vm/root_read.o
a363b7f83353d1ad5cc2cd44445a45ab0c0aba17bc1e473bbbc5865166600713  build/vm/schema.o
ee48d0409bc9d493f05ae8a79d864071f51bdf872e074e85c9e68df1d3a8be8a  build/vm/snapshot.o
fa7c3d8b2130b28d803829012cdde50b8c3b6a19c24f04ac385e225b0f7eae12  build/vm/state.o
05546c7e58b58905e4a4555b68af61b2068754f5396a4618ec20b4ff6e5b7bab  build/vm/tasks.o
14c525231628ba9be83f9f8c7ccf702d672041641415d62f5f741c9e8650754c  build/vm/tcp.o
86416bae5fda7b9825111923e6965be3c94cd71115ead9aba28e8dfb85d05142  build/vm/tcp_server.o
78e033a8be51de608cece96308220ad7dedd549f449138a12fcfdac47b3f7dba  build/vm/typed_native.o
f7c7cfb3154c098a6a304a44f1c0fcf55974dcc04935dc15a120448dec4985d6  build/vm/utf8.o
2d80b63b95d4ed109597f613304ee136b4dfd40a53d98cfb4fa8d5c020943d82  build/vm/verify.o
7dd9dbfb247050c97118d61252f022606e5ff9457c6ee0fb1c6beb2ddddf26a3  build/vm/worker_group.o
ca64852eac7b740e9e083b5eae9be0d2e02f4211b9ecb1c7652150c3e569d0cd  build/vm/worker_queue.o
9ea6dcdcd2d87895a39539284da5e2b7da19c1b8c475df1e52f9689da53e002f  build/vm/worker_service.o
96c41cc7008cb8210b5d0f71a3be6ce2c47e97b34a2f6f069fd177adf5d4615b  build/vm/worker_wait.o
54c63927596e87067294cf32067738bdaf568b875c090401d1e5b40278ee17a9  tests/unit/vm/native_faults.c
aa4598104c166ae7b3890112300ce59dcc92229af805d9c60abd347d69a457b9  tests/unit/vm/root_read_faults.c
f4032d2ae0c634a84ea60d478d40bc9a0c93cc30e41070cd60e94f6eedde6aab  tests/unit/vm/console_read_faults.c
4e26651b51c084a6b965cc9105891001952c237633045dc6499e4733d7141dd5  tests/unit/vm/console_write_faults.c
b9135f521c2255e4e072dc157659b2b4ac66d14a60fc459484ecf4ad086c5a4d  build/fault/bigint.o
f137587cab089745883494e923d33a6049f0e0293751f0a4b77b688e0878c6e5  build/fault/buffer.o
6e13ababc6b4d5a51ac8c611752329348029bda43f1fd370b238eca4672a8d40  build/fault/builtins.o
fa2faae2b049dfefc39071143bf565b9a46f579452a40168ba6c2f388ffdf5a0  build/fault/builtins_collections.o
2c0fa0f5c09cec23ef1c617a38b9b5d898abfa047d95a49d4ec44d63e187e410  build/fault/builtins_http_state.o
689690d54f6dde4f969dc90573e7d6dbbf41fc2de6bd1dc0f0f29729386cc830  build/fault/builtins_numeric.o
d8abe57a502bbbdb3ade494c6ea5193e4664e0a79d3a906f5d37ebf917d0298b  build/fault/builtins_text.o
1feeaa21a2499ce7ebbb7ca0fae1fe25e9ed29ae0fd3ab918c0f958e0d59858d  build/fault/builtins_vm.o
6644beb1f5a3ca765a6b89dc0a7da81898eb3fbc56a007aaad5e3210b95307b4  build/fault/console_read.o
979435b5f4b97feb9cc89317c38aee7563f7cf191cfc80158e95151183cba277  build/fault/console_write.o
2fdac10ffc21f09013787266fdccad0745e3f7b4f82ed7f79db24a96082d0ea5  build/fault/coverage.o
7be3d2468fe5b76cfe4570a039c465294a1e63f02d1de31dbd9eed1337233b59  build/fault/coverage_session.o
2fdcf3f0594dea5febe4f0685a2d8405405bcd11008a9a39116396635491b2a3  build/fault/decode.o
13220fbd98150330a169591eba7e7a6f407186a2f01f3b23c63edff9d568faa9  build/fault/digest.o
b7b31fc43e2d68c284cefb6aa2488b07a4c1dc78abf94312fce1ceb9b9c9d93b  build/fault/execute.o
7ba5651388d7f58f56a1a83ad2ce9d9251dd056a6f108f452dabf65e7ec07b1a  build/fault/filesystem_stage.o
90b7bc399fd7d8991eef194184ea29d0630935e5dd34f6446e9771a968e2a574  build/fault/gzip_stream.o
5435f3992b5a8ab2fcf5d91330bb0ba20aea1b33ad3a0c27a8a9a9b4e0e2ee83  build/fault/host.o
6628cca96b62058b2238ea73229c029f147248fb7db0ecfe6b6ffd53ada0ce78  build/fault/host_capabilities.o
551e7c811859f152d940ce0795c7967000ee7b1212a539540b305b2871c43a4e  build/fault/host_types.o
5d53df149d96ebfa9143c99c62b993004d5d7aef51f8f8157f59d025bea48e51  build/fault/http_runtime.o
909e879255673c9ffdaf760511ed2d6e1dc1a6aa824021ed0a9d4ef04c0e168b  build/fault/http_state.o
e606f49b5cf46af232c4f885d9fddd8503bbdff1447dcffb9bf99fb8c62f8299  build/fault/http_transport.o
d017ad425231efb143fe638576f68ea3f3fcc1fb3c3478144c19abe1061bed24  build/fault/numeric.o
e21cb90012b3d75ae8fcb21c09fe544106d6cc65c879f52a6905d89e7f6c503a  build/fault/process_async.o
afb5e07be5362500064c14a383f69f1dc98e8b775b2d4c9e243fb849542b4b35  build/fault/program.o
7e70dff7212f5b7ed890a0c34252212e32ca0578939687095bdf2e42cd9ea8e5  build/fault/render.o
31a1f0791821011938711d2b5bd49828474b9a7271fbc9d1b002d8cd2a5163ff  build/fault/root_read.o
d32d589e468fbe0d638b472af3a350399f929252f777007f2865ca5251d23961  build/fault/schema.o
b6ad3fb0cb458b3aea5178fc5c7e5fd5fd65ab9effc332bab326005eeb5a1416  build/fault/snapshot.o
fa7c3d8b2130b28d803829012cdde50b8c3b6a19c24f04ac385e225b0f7eae12  build/fault/state.o
1dee35cffb857198409987cebf4fbfaaef112c9c3e2b7c3f24895d267d4667ca  build/fault/tasks.o
d734d3de5c4477af7341168487b9b1abb589d0acad2e2c6a31c0ed3c3ad9ce36  build/fault/tcp.o
30301cb067a347e1c894784ffff7160e24aa47a86fef3fa294592840889dd99a  build/fault/tcp_server.o
6c772c702a274560ed459bcf9edd83eb46901a65ad8eba0480c5beee2094645d  build/fault/typed_native.o
f7c7cfb3154c098a6a304a44f1c0fcf55974dcc04935dc15a120448dec4985d6  build/fault/utf8.o
f1a903b1ca67943b370abb83320a2f76c436b7d2b933b4e336df254b469623aa  build/fault/verify.o
09d067a1a0828efe9f8b3269d7e3f6eff0ef88e78e443b69f20dc8e513dec5d0  build/fault/worker_group.o
3aa6d1f98d487c98bc43271b4981323ef7fc55a90ac8825843a9571d7189a4c0  build/fault/worker_queue.o
1ae5babc185114a83c5b8596eb573ef7084ad6986fe98cc8a90964aa9f146d5a  build/fault/worker_service.o
efb91f4f951ef27467a705f2be7cdf1ace2a9949c723edeb29323e32712d7094  build/fault/worker_wait.o
8ddd5186419b5a12bfa16db6bd7f46552bcb707005d36141f10bfd26c8dbe72d  build/fault/injection.o
```


### Exact timing runner and complete observations

Run from the core checkout with pinned binaries/artifacts present. The output
directory must not exist. Local raw timing logs and report.json remain under
/tmp/panack-terminal-equality-pairs. Runner SHA-256:
`44bb34419da5469af04e0cf537f252ec7547ca4555886dce400b22acfd34cdc3`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-terminal-equality-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/direct-call-index-vm'),after=path.resolve('build/performance-remediation/terminal-equality-vm');
assert.equal(hash(before),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');
assert.equal(hash(after),"b8bb6bbf3ed95d458cd700c3e330ffc57dc7965acdcdd1b46564659491186a46");
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=0;round<=4;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2?['before9','after9','before10','after10']:['after10','before10','after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,warmup:round===0,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"0-after10-retention","warmup":true,"round":0,"variant":"after10","workload":"retention","wall":2.32,"user":1.96,"sys":0.01,"rss":65732608,"instructions":54402499895,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-before10-retention","warmup":true,"round":0,"variant":"before10","workload":"retention","wall":1.96,"user":1.95,"sys":0,"rss":65699840,"instructions":54786619664,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-after9-retention","warmup":true,"round":0,"variant":"after9","workload":"retention","wall":1.64,"user":1.62,"sys":0,"rss":65634304,"instructions":42641899295,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-before9-retention","warmup":true,"round":0,"variant":"before9","workload":"retention","wall":1.63,"user":1.61,"sys":0,"rss":65650688,"instructions":42849521292,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-after10-arrays","warmup":true,"round":0,"variant":"after10","workload":"arrays","wall":0.81,"user":0.81,"sys":0,"rss":27213824,"instructions":23862075771,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-before10-arrays","warmup":true,"round":0,"variant":"before10","workload":"arrays","wall":0.83,"user":0.82,"sys":0,"rss":27181056,"instructions":23862358867,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-after9-arrays","warmup":true,"round":0,"variant":"after9","workload":"arrays","wall":0.63,"user":0.62,"sys":0,"rss":27344896,"instructions":19274728318,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-before9-arrays","warmup":true,"round":0,"variant":"before9","workload":"arrays","wall":0.65,"user":0.64,"sys":0,"rss":27164672,"instructions":19273953694,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-after10-compiler","warmup":true,"round":0,"variant":"after10","workload":"compiler","wall":22.49,"user":22.3,"sys":0.09,"rss":554631168,"instructions":519366765727,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-before10-compiler","warmup":true,"round":0,"variant":"before10","workload":"compiler","wall":21.58,"user":21.42,"sys":0.08,"rss":553730048,"instructions":512871949854,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-after9-compiler","warmup":true,"round":0,"variant":"after9","workload":"compiler","wall":19.59,"user":19.44,"sys":0.09,"rss":554090496,"instructions":452328572543,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"0-before9-compiler","warmup":true,"round":0,"variant":"before9","workload":"compiler","wall":18.79,"user":18.63,"sys":0.11,"rss":555401216,"instructions":445948064145,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before9-retention","warmup":false,"round":1,"variant":"before9","workload":"retention","wall":1.68,"user":1.67,"sys":0.01,"rss":65617920,"instructions":42643842732,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-retention","warmup":false,"round":1,"variant":"after9","workload":"retention","wall":1.74,"user":1.72,"sys":0,"rss":65601536,"instructions":42646548145,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before10-retention","warmup":false,"round":1,"variant":"before10","workload":"retention","wall":1.98,"user":1.97,"sys":0,"rss":65650688,"instructions":54383887451,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-after10-retention","warmup":false,"round":1,"variant":"after10","workload":"retention","wall":2.03,"user":2.02,"sys":0,"rss":65650688,"instructions":54396895238,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-before9-arrays","warmup":false,"round":1,"variant":"before9","workload":"arrays","wall":0.65,"user":0.64,"sys":0,"rss":27164672,"instructions":19274130480,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-arrays","warmup":false,"round":1,"variant":"after9","workload":"arrays","wall":0.7,"user":0.7,"sys":0,"rss":27197440,"instructions":19273442940,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before10-arrays","warmup":false,"round":1,"variant":"before10","workload":"arrays","wall":0.81,"user":0.8,"sys":0,"rss":27148288,"instructions":23861036275,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-after10-arrays","warmup":false,"round":1,"variant":"after10","workload":"arrays","wall":0.83,"user":0.82,"sys":0,"rss":27279360,"instructions":23870580793,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-before9-compiler","warmup":false,"round":1,"variant":"before9","workload":"compiler","wall":18.91,"user":18.74,"sys":0.09,"rss":553779200,"instructions":445858001301,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","warmup":false,"round":1,"variant":"after9","workload":"compiler","wall":20.34,"user":20.21,"sys":0.09,"rss":555008000,"instructions":452158015395,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before10-compiler","warmup":false,"round":1,"variant":"before10","workload":"compiler","wall":21.91,"user":21.79,"sys":0.08,"rss":552615936,"instructions":512873843522,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"1-after10-compiler","warmup":false,"round":1,"variant":"after10","workload":"compiler","wall":23.1,"user":22.98,"sys":0.08,"rss":553123840,"instructions":519939025260,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after10-retention","warmup":false,"round":2,"variant":"after10","workload":"retention","wall":2,"user":1.99,"sys":0,"rss":65650688,"instructions":54401164078,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-before10-retention","warmup":false,"round":2,"variant":"before10","workload":"retention","wall":2.1,"user":2.09,"sys":0,"rss":65667072,"instructions":54766600202,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-after9-retention","warmup":false,"round":2,"variant":"after9","workload":"retention","wall":1.69,"user":1.67,"sys":0.01,"rss":65617920,"instructions":42464721333,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-retention","warmup":false,"round":2,"variant":"before9","workload":"retention","wall":1.7,"user":1.68,"sys":0.01,"rss":65699840,"instructions":42452168317,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after10-arrays","warmup":false,"round":2,"variant":"after10","workload":"arrays","wall":0.88,"user":0.88,"sys":0,"rss":27328512,"instructions":23871132238,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-before10-arrays","warmup":false,"round":2,"variant":"before10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":27279360,"instructions":23876214261,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-after9-arrays","warmup":false,"round":2,"variant":"after9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":31506432,"instructions":19296060444,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-arrays","warmup":false,"round":2,"variant":"before9","workload":"arrays","wall":0.67,"user":0.66,"sys":0,"rss":27164672,"instructions":19273235447,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after10-compiler","warmup":false,"round":2,"variant":"after10","workload":"compiler","wall":23.47,"user":23.3,"sys":0.12,"rss":550993920,"instructions":519382029608,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-before10-compiler","warmup":false,"round":2,"variant":"before10","workload":"compiler","wall":22.17,"user":22,"sys":0.12,"rss":552927232,"instructions":513270604751,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after9-compiler","warmup":false,"round":2,"variant":"after9","workload":"compiler","wall":20.66,"user":20.48,"sys":0.14,"rss":554762240,"instructions":452177907349,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","warmup":false,"round":2,"variant":"before9","workload":"compiler","wall":18.86,"user":18.67,"sys":0.11,"rss":552992768,"instructions":445949093395,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-retention","warmup":false,"round":3,"variant":"before9","workload":"retention","wall":1.66,"user":1.64,"sys":0.01,"rss":65634304,"instructions":42637070559,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-retention","warmup":false,"round":3,"variant":"after9","workload":"retention","wall":1.75,"user":1.73,"sys":0.01,"rss":65634304,"instructions":42650431663,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before10-retention","warmup":false,"round":3,"variant":"before10","workload":"retention","wall":2.06,"user":2.04,"sys":0.01,"rss":65683456,"instructions":54767465346,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-after10-retention","warmup":false,"round":3,"variant":"after10","workload":"retention","wall":2.01,"user":2,"sys":0.01,"rss":65683456,"instructions":54579374692,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-before9-arrays","warmup":false,"round":3,"variant":"before9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27099136,"instructions":19288728575,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-arrays","warmup":false,"round":3,"variant":"after9","workload":"arrays","wall":0.67,"user":0.66,"sys":0,"rss":27295744,"instructions":19274624193,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before10-arrays","warmup":false,"round":3,"variant":"before10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":28753920,"instructions":23884993837,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-after10-arrays","warmup":false,"round":3,"variant":"after10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":27328512,"instructions":23861878885,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-before9-compiler","warmup":false,"round":3,"variant":"before9","workload":"compiler","wall":18.97,"user":18.81,"sys":0.11,"rss":554221568,"instructions":445878990899,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","warmup":false,"round":3,"variant":"after9","workload":"compiler","wall":20.26,"user":20.1,"sys":0.12,"rss":554975232,"instructions":452193873937,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before10-compiler","warmup":false,"round":3,"variant":"before10","workload":"compiler","wall":22.08,"user":21.91,"sys":0.11,"rss":544948224,"instructions":512835659289,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"3-after10-compiler","warmup":false,"round":3,"variant":"after10","workload":"compiler","wall":23.39,"user":23.22,"sys":0.12,"rss":550879232,"instructions":519442537715,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after10-retention","warmup":false,"round":4,"variant":"after10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65601536,"instructions":54409851437,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-before10-retention","warmup":false,"round":4,"variant":"before10","workload":"retention","wall":2.03,"user":2.01,"sys":0.01,"rss":65732608,"instructions":54615664303,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-after9-retention","warmup":false,"round":4,"variant":"after9","workload":"retention","wall":1.69,"user":1.67,"sys":0.01,"rss":65617920,"instructions":42480717478,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-retention","warmup":false,"round":4,"variant":"before9","workload":"retention","wall":1.67,"user":1.65,"sys":0.01,"rss":65634304,"instructions":42684443593,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after10-arrays","warmup":false,"round":4,"variant":"after10","workload":"arrays","wall":0.81,"user":0.8,"sys":0,"rss":27295744,"instructions":23877206261,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-before10-arrays","warmup":false,"round":4,"variant":"before10","workload":"arrays","wall":0.86,"user":0.84,"sys":0,"rss":28753920,"instructions":23860640715,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-after9-arrays","warmup":false,"round":4,"variant":"after9","workload":"arrays","wall":0.67,"user":0.67,"sys":0,"rss":27181056,"instructions":19274068764,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-arrays","warmup":false,"round":4,"variant":"before9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":27181056,"instructions":19274681120,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after10-compiler","warmup":false,"round":4,"variant":"after10","workload":"compiler","wall":23.63,"user":23.35,"sys":0.15,"rss":550830080,"instructions":519486202514,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-before10-compiler","warmup":false,"round":4,"variant":"before10","workload":"compiler","wall":22.3,"user":22.1,"sys":0.11,"rss":544079872,"instructions":512914777130,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after9-compiler","warmup":false,"round":4,"variant":"after9","workload":"compiler","wall":20.5,"user":20.34,"sys":0.12,"rss":554909696,"instructions":453397953852,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","warmup":false,"round":4,"variant":"before9","workload":"compiler","wall":18.99,"user":18.84,"sys":0.12,"rss":554237952,"instructions":445872668527,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```


### Second variant: inlined classifier

The second variant adds a guarded always_inline annotation to the private
classifier, retaining the guarded noinline walker. This removes the classifier
calls observed in both first-variant paths; it is a distinct implementation,
not a repeat of the same benchmark. Duplication of comparison code can itself
affect instruction-cache and branch layout, so no speedup is inferred from
assembly alone. The plain-C fallback preserves semantics without promising
either code-generation boundary. Source SHA-256:
`bbb505bb9b32cf13ac3e1008bed76a0e5d56fe2c8fe01b42c11ebe0e98460b7b`.

Final VM assembly has no equality_pair symbol/calls. Its public entry reserves
0x40 (64 bytes) before endpoint checks; endpoint checks still precede identity
and kind comparisons. The private walker reserves 0x60+0x420=0x480 bytes.
The large frame remains deferred, but this is not a reduction in structural
maximum stack use. Exact inspection command:

```sh
otool -tvV build/performance-remediation/terminal-equality-inline-vm | sed -n '/^_value_equal:/,/^_copy_text:/p' > /tmp/panack-terminal-equality-v2-linked-vm.asm
```

Focused normal/ASan value-depth module and fault suites and full native module
suites passed again. Tests are unchanged from the first variant. Broader checks
remained gated on performance and were not run for this rejected variant.

Before VM SHA-256: `1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d`. Candidate VM SHA-256:
`b445052c79d8af5b4f8b98c4b7e5ed565b7ba83ddcf183ba52f4c0764842ae68`. The same fixed 12-warm-up/48-measurement protocol
and unchanged saved workloads apply; this is a separate series, not pooled
with the first variant.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.670 (1.65–1.71) | 1.655 | 62.58 | 42650386117 |
| retention | after9 | 1.720 (1.66–1.75) | 1.690 | 62.59 | 42470117319 |
| retention | before10 | 2.050 (2.04–2.09) | 2.030 | 62.66 | 54619191910.5 |
| retention | after10 | 2.015 (2.00–2.06) | 1.995 | 62.66 | 54420043518 |
| arrays | before9 | 0.700 (0.69–0.71) | 0.685 | 26.69 | 19283579700.5 |
| arrays | after9 | 0.685 (0.66–0.69) | 0.680 | 25.91 | 19281645870.5 |
| arrays | before10 | 0.840 (0.82–0.88) | 0.830 | 26.02 | 23878905227.5 |
| arrays | after10 | 0.855 (0.82–0.89) | 0.845 | 26.09 | 23860736155.5 |
| compiler | before9 | 19.075 (18.78–19.30) | 18.860 | 528.91 | 445953017284 |
| compiler | after9 | 20.170 (19.42–20.53) | 19.995 | 526.33 | 443966517842 |
| compiler | before10 | 22.120 (21.97–24.20) | 21.925 | 525.31 | 513080609908.5 |
| compiler | after10 | 23.125 (22.52–23.34) | 22.785 | 520.61 | 511175734703 |

Changes are ratios of medians. Positive means more time or instructions.

| Workload | Format | Wall change | User change | Instruction change | Paired wall deltas, s |
| --- | --- | --- | --- | --- | --- |
| retention | v9 | 2.99% | 2.11% | -0.42% | +0.04, +0.01, +0.04, +0.06 |
| retention | v10 | -1.71% | -1.72% | -0.36% | -0.05, -0.04, -0.03, -0.02 |
| arrays | v9 | -2.14% | -0.73% | -0.01% | -0.03, 0.00, -0.04, -0.01 |
| arrays | v10 | 1.79% | 1.81% | -0.08% | -0.01, 0.00, +0.07, -0.02 |
| compiler | v9 | 5.74% | 6.02% | -0.45% | +1.49, +1.45, +1.00, +0.12 |
| compiler | v10 | 4.54% | 3.92% | -0.37% | +0.42, +1.37, +0.82, -0.91 |

Exact runner, with literal binary/artifact pins:

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-terminal-equality-inline-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/direct-call-index-vm'),after=path.resolve('build/performance-remediation/terminal-equality-inline-vm');
assert.equal(hash(before),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');
assert.equal(hash(after),"b445052c79d8af5b4f8b98c4b7e5ed565b7ba83ddcf183ba52f4c0764842ae68");
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=0;round<=4;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2?['before9','after9','before10','after10']:['after10','before10','after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,warmup:round===0,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

Complete observations:

```jsonl
{"id":"0-after10-retention","warmup":true,"round":0,"variant":"after10","workload":"retention","wall":2.26,"user":1.94,"sys":0.01,"rss":65699840,"instructions":54418709158,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-before10-retention","warmup":true,"round":0,"variant":"before10","workload":"retention","wall":2.05,"user":2.02,"sys":0.01,"rss":65765376,"instructions":54810624229,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-after9-retention","warmup":true,"round":0,"variant":"after9","workload":"retention","wall":1.67,"user":1.65,"sys":0.01,"rss":65667072,"instructions":42488185518,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-before9-retention","warmup":true,"round":0,"variant":"before9","workload":"retention","wall":1.63,"user":1.62,"sys":0,"rss":65667072,"instructions":42552874130,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-after10-arrays","warmup":true,"round":0,"variant":"after10","workload":"arrays","wall":0.81,"user":0.8,"sys":0,"rss":28344320,"instructions":23876376184,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-before10-arrays","warmup":true,"round":0,"variant":"before10","workload":"arrays","wall":0.87,"user":0.86,"sys":0,"rss":27181056,"instructions":23863688474,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-after9-arrays","warmup":true,"round":0,"variant":"after9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":27164672,"instructions":19288585349,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-before9-arrays","warmup":true,"round":0,"variant":"before9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":33472512,"instructions":19279199811,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-after10-compiler","warmup":true,"round":0,"variant":"after10","workload":"compiler","wall":24.68,"user":24.42,"sys":0.14,"rss":545210368,"instructions":511276099474,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-before10-compiler","warmup":true,"round":0,"variant":"before10","workload":"compiler","wall":22.58,"user":22.4,"sys":0.1,"rss":552665088,"instructions":513032031795,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-after9-compiler","warmup":true,"round":0,"variant":"after9","workload":"compiler","wall":20.24,"user":20.07,"sys":0.08,"rss":553648128,"instructions":443794584674,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"0-before9-compiler","warmup":true,"round":0,"variant":"before9","workload":"compiler","wall":18.66,"user":18.53,"sys":0.09,"rss":555958272,"instructions":445906478293,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before9-retention","warmup":false,"round":1,"variant":"before9","workload":"retention","wall":1.65,"user":1.64,"sys":0.01,"rss":65617920,"instructions":42645585059,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-retention","warmup":false,"round":1,"variant":"after9","workload":"retention","wall":1.69,"user":1.68,"sys":0,"rss":65585152,"instructions":42481472030,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before10-retention","warmup":false,"round":1,"variant":"before10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65732608,"instructions":54611420742,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-after10-retention","warmup":false,"round":1,"variant":"after10","workload":"retention","wall":2,"user":1.98,"sys":0.01,"rss":65634304,"instructions":54417654033,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-before9-arrays","warmup":false,"round":1,"variant":"before9","workload":"arrays","wall":0.71,"user":0.69,"sys":0,"rss":28770304,"instructions":19295102214,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-arrays","warmup":false,"round":1,"variant":"after9","workload":"arrays","wall":0.68,"user":0.68,"sys":0,"rss":27164672,"instructions":19290974734,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before10-arrays","warmup":false,"round":1,"variant":"before10","workload":"arrays","wall":0.88,"user":0.87,"sys":0,"rss":27279360,"instructions":23880535034,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-after10-arrays","warmup":false,"round":1,"variant":"after10","workload":"arrays","wall":0.87,"user":0.86,"sys":0,"rss":29917184,"instructions":23868694833,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-before9-compiler","warmup":false,"round":1,"variant":"before9","workload":"compiler","wall":18.78,"user":18.64,"sys":0.1,"rss":553795584,"instructions":445929294485,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","warmup":false,"round":1,"variant":"after9","workload":"compiler","wall":20.27,"user":20.08,"sys":0.11,"rss":553631744,"instructions":443830152203,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before10-compiler","warmup":false,"round":1,"variant":"before10","workload":"compiler","wall":22.1,"user":21.98,"sys":0.09,"rss":552468480,"instructions":512962139102,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"1-after10-compiler","warmup":false,"round":1,"variant":"after10","workload":"compiler","wall":22.52,"user":22.36,"sys":0.08,"rss":545505280,"instructions":511107505487,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after10-retention","warmup":false,"round":2,"variant":"after10","workload":"retention","wall":2,"user":1.98,"sys":0.01,"rss":65716224,"instructions":54419370635,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-before10-retention","warmup":false,"round":2,"variant":"before10","workload":"retention","wall":2.04,"user":2.03,"sys":0.01,"rss":65683456,"instructions":54766992061,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-after9-retention","warmup":false,"round":2,"variant":"after9","workload":"retention","wall":1.66,"user":1.65,"sys":0,"rss":65650688,"instructions":42441457073,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-retention","warmup":false,"round":2,"variant":"before9","workload":"retention","wall":1.65,"user":1.64,"sys":0,"rss":65568768,"instructions":42472991863,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after10-arrays","warmup":false,"round":2,"variant":"after10","workload":"arrays","wall":0.84,"user":0.83,"sys":0,"rss":27328512,"instructions":23861964881,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-before10-arrays","warmup":false,"round":2,"variant":"before10","workload":"arrays","wall":0.84,"user":0.83,"sys":0,"rss":27508736,"instructions":23861559148,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-after9-arrays","warmup":false,"round":2,"variant":"after9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27164672,"instructions":19288491528,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-arrays","warmup":false,"round":2,"variant":"before9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27197440,"instructions":19273389490,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after10-compiler","warmup":false,"round":2,"variant":"after10","workload":"compiler","wall":23.34,"user":23.16,"sys":0.13,"rss":549208064,"instructions":512165910671,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-before10-compiler","warmup":false,"round":2,"variant":"before10","workload":"compiler","wall":21.97,"user":21.76,"sys":0.12,"rss":546521088,"instructions":513098176684,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after9-compiler","warmup":false,"round":2,"variant":"after9","workload":"compiler","wall":20.53,"user":20.35,"sys":0.14,"rss":555548672,"instructions":444044941138,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","warmup":false,"round":2,"variant":"before9","workload":"compiler","wall":19.08,"user":18.86,"sys":0.14,"rss":557826048,"instructions":445976740083,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-retention","warmup":false,"round":3,"variant":"before9","workload":"retention","wall":1.71,"user":1.68,"sys":0.02,"rss":65617920,"instructions":42655187175,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-retention","warmup":false,"round":3,"variant":"after9","workload":"retention","wall":1.75,"user":1.7,"sys":0.03,"rss":65617920,"instructions":42479547246,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before10-retention","warmup":false,"round":3,"variant":"before10","workload":"retention","wall":2.09,"user":2.03,"sys":0.04,"rss":65716224,"instructions":54626963079,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-after10-retention","warmup":false,"round":3,"variant":"after10","workload":"retention","wall":2.06,"user":2.02,"sys":0.02,"rss":65732608,"instructions":54422928972,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-before9-arrays","warmup":false,"round":3,"variant":"before9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":31408128,"instructions":19285360794,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-arrays","warmup":false,"round":3,"variant":"after9","workload":"arrays","wall":0.66,"user":0.65,"sys":0,"rss":27328512,"instructions":19274593976,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before10-arrays","warmup":false,"round":3,"variant":"before10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":27295744,"instructions":23879046421,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-after10-arrays","warmup":false,"round":3,"variant":"after10","workload":"arrays","wall":0.89,"user":0.88,"sys":0,"rss":27312128,"instructions":23857484611,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-before9-compiler","warmup":false,"round":3,"variant":"before9","workload":"compiler","wall":19.07,"user":18.86,"sys":0.13,"rss":554647552,"instructions":446050253072,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","warmup":false,"round":3,"variant":"after9","workload":"compiler","wall":20.07,"user":19.91,"sys":0.13,"rss":548421632,"instructions":443888094546,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before10-compiler","warmup":false,"round":3,"variant":"before10","workload":"compiler","wall":22.14,"user":21.87,"sys":0.18,"rss":549191680,"instructions":513063043133,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"3-after10-compiler","warmup":false,"round":3,"variant":"after10","workload":"compiler","wall":22.96,"user":22.65,"sys":0.21,"rss":546291712,"instructions":511111144435,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after10-retention","warmup":false,"round":4,"variant":"after10","workload":"retention","wall":2.03,"user":2.01,"sys":0.01,"rss":65683456,"instructions":54420716401,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-before10-retention","warmup":false,"round":4,"variant":"before10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65699840,"instructions":54583621892,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-after9-retention","warmup":false,"round":4,"variant":"after9","workload":"retention","wall":1.75,"user":1.72,"sys":0.02,"rss":65699840,"instructions":42460687392,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-retention","warmup":false,"round":4,"variant":"before9","workload":"retention","wall":1.69,"user":1.67,"sys":0.01,"rss":65634304,"instructions":42842408475,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after10-arrays","warmup":false,"round":4,"variant":"after10","workload":"arrays","wall":0.82,"user":0.82,"sys":0,"rss":27394048,"instructions":23859507430,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-before10-arrays","warmup":false,"round":4,"variant":"before10","workload":"arrays","wall":0.84,"user":0.83,"sys":0,"rss":27279360,"instructions":23878764034,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-after9-arrays","warmup":false,"round":4,"variant":"after9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27164672,"instructions":19274800213,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-arrays","warmup":false,"round":4,"variant":"before9","workload":"arrays","wall":0.7,"user":0.68,"sys":0.01,"rss":27131904,"instructions":19281798607,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after10-compiler","warmup":false,"round":4,"variant":"after10","workload":"compiler","wall":23.29,"user":22.92,"sys":0.19,"rss":540196864,"instructions":511240324971,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-before10-compiler","warmup":false,"round":4,"variant":"before10","workload":"compiler","wall":24.2,"user":23.93,"sys":0.16,"rss":554172416,"instructions":513183059907,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after9-compiler","warmup":false,"round":4,"variant":"after9","workload":"compiler","wall":19.42,"user":19.2,"sys":0.14,"rss":550158336,"instructions":444059771567,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","warmup":false,"round":4,"variant":"before9","workload":"compiler","wall":19.3,"user":19.13,"sys":0.14,"rss":554565632,"instructions":445928893323,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```

Reject the second variant too. Ordinary-v9 compiler wall median rises 5.74%,
with all four pairs slower. Typed compiler median rises 4.54%, with three slower
pairs and one faster pair; the 24.20-second baseline observation remains in the
record. Compiler instructions fall 0.45% and 0.37%, which does not offset worse
elapsed time. Typed trees improve, ordinary trees worsen, and array results are
mixed. These outcomes do not establish a particular hardware or layout cause.

The focused results below show substantial terminal and shallow-case gains,
but 65-level structural equality remains slower in every pair. Those narrow
gains cannot override the compiler regressions. No further variant or selective
repeat is used to seek retention. Both rejected binaries and all observations
remain separately identified.

After rejection, src/vm/value.c is restored to 76a23978. Rebuilt panack-vm
SHA-256 is exactly the retained baseline's
`1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d`.
Normal and ASan/UBSan value-depth module/fault suites pass with the retained
new tests against that restored runtime. These are restored-baseline checks;
checks described with each variant belong to that candidate. Candidate binaries,
raw observations and source patches are retained as experiment evidence.
First-variant source, normal/fault value objects and four test binaries are
also archived in /tmp/panack-terminal-equality-v1-archive; paths in the hash
records describe their state at capture, before later rebuilds. Independent
review verified both implementations, all 200 observations and the disposition.

### Second-variant reproduction patch

This applies to the retained baseline. Neither experiment patch is retained
as production code.

```diff
diff --git a/src/vm/value.c b/src/vm/value.c
index af47ac11..4112b6bf 100644
--- a/src/vm/value.c
+++ b/src/vm/value.c
@@ -572,57 +572,76 @@ typedef struct {
     size_t count, next;
 } EqualityFrame;

-/* Values are borrowed throughout. State/resources retain identity semantics;
- * no traversal mutates a value or recursively consumes the native stack. */
-ValueEquality value_equal(const Value *a, const Value *b)
-{
-    if ((a && a->worker_endpoint_contained) || (b && b->worker_endpoint_contained)) {
-        return VALUE_EQUALITY_ERROR;
+/* Pair classification does not allocate or traverse children. Identity-bearing
+ * values retain their existing semantics, including nested pointer aliases. */
+/* Avoid an out-of-line call for every visited pair. The plain-C fallback
+ * preserves semantics without promising the same call overhead. */
+#if defined(__GNUC__) || defined(__clang__)
+__attribute__((always_inline))
+#endif
+static inline ValueEquality equality_pair(const Value *a, const Value *b, EqualityFrame *children)
+{
+    children->count = 0;
+    children->next = 1;
+    if (a == b) return VALUE_EQUAL;
+    if (a->kind != b->kind) return VALUE_UNEQUAL;
+    ValueEquality result = VALUE_EQUAL;
+    switch (a->kind) {
+    case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
+        result = pn_big_compare(&a->as.integer, &b->as.integer) == 0;
+        break;
+    case V_RAT:
+        result = pn_big_compare(&a->as.rational.numerator, &b->as.rational.numerator) == 0 &&
+                 pn_big_compare(&a->as.rational.denominator, &b->as.rational.denominator) == 0;
+        break;
+    case V_DEC:
+        result = decimal_compare(&a->as.decimal, &b->as.decimal) == 0;
+        break;
+    case V_STR: case V_BYTES: case V_PATH:
+        result = a->as.bytes.length == b->as.bytes.length &&
+                 !memcmp(a->as.bytes.data, b->as.bytes.data, a->as.bytes.length);
+        break;
+    case V_BOOL:
+        result = a->as.boolean == b->as.boolean;
+        break;
+    case V_UNIT: case V_VOID:
+        break;
+    case V_ARRAY: case V_SET: case V_MAP:
+        result = a->as.sequence.count == b->as.sequence.count;
+        children->count = a->as.sequence.count;
+        children->left = a->as.sequence.items; children->right = b->as.sequence.items;
+        break;
+    case V_RECORD: case V_VARIANT: case V_CLOSURE:
+        result = !strcmp(a->as.named.name, b->as.named.name) && a->as.named.count == b->as.named.count;
+        children->count = a->as.named.count;
+        children->left = a->as.named.values; children->right = b->as.named.values;
+        break;
+    default:
+        result = VALUE_UNEQUAL; /* Distinct identity-bearing values. */
+        break;
     }
+    return result;
+}
+
+/* Values are borrowed throughout; traversal never recursively consumes the
+ * native stack. Count the root frame to retain the exact growth schedule. */
+/* Keep traversal scratch out of terminal equality. Other compilers remain
+ * correct but may merge this frame into the public entry. */
+#if defined(__GNUC__) || defined(__clang__)
+__attribute__((noinline))
+#endif
+static ValueEquality equality_walk(EqualityFrame root)
+{
     EqualityFrame inline_frames[32], *frames = inline_frames;
-    size_t used = 0, capacity = 32;
-    ValueEquality result = VALUE_EQUAL;
+    size_t used = 1, capacity = 32;
+    frames[0] = root;
+    const Value *a = root.left[0], *b = root.right[0];
+    ValueEquality result;
     for (;;) {
-        Value *const *left = NULL, *const *right = NULL;
-        size_t count = 0;
-        if (a == b) goto advance;
-        if (a->kind != b->kind) { result = VALUE_UNEQUAL; break; }
-        switch (a->kind) {
-        case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
-            result = pn_big_compare(&a->as.integer, &b->as.integer) == 0;
-            break;
-        case V_RAT:
-            result = pn_big_compare(&a->as.rational.numerator, &b->as.rational.numerator) == 0 &&
-                     pn_big_compare(&a->as.rational.denominator, &b->as.rational.denominator) == 0;
-            break;
-        case V_DEC:
-            result = decimal_compare(&a->as.decimal, &b->as.decimal) == 0;
-            break;
-        case V_STR: case V_BYTES: case V_PATH:
-            result = a->as.bytes.length == b->as.bytes.length &&
-                     !memcmp(a->as.bytes.data, b->as.bytes.data, a->as.bytes.length);
-            break;
-        case V_BOOL:
-            result = a->as.boolean == b->as.boolean;
-            break;
-        case V_UNIT: case V_VOID:
-            break;
-        case V_ARRAY: case V_SET: case V_MAP:
-            result = a->as.sequence.count == b->as.sequence.count;
-            count = a->as.sequence.count;
-            left = a->as.sequence.items; right = b->as.sequence.items;
-            break;
-        case V_RECORD: case V_VARIANT: case V_CLOSURE:
-            result = !strcmp(a->as.named.name, b->as.named.name) && a->as.named.count == b->as.named.count;
-            count = a->as.named.count;
-            left = a->as.named.values; right = b->as.named.values;
-            break;
-        default:
-            result = VALUE_UNEQUAL; /* Distinct identity-bearing values. */
-            break;
-        }
+        EqualityFrame child;
+        result = equality_pair(a, b, &child);
         if (result == VALUE_UNEQUAL) break;
-        if (count) {
+        if (child.count) {
             if (used == capacity) {
                 if (capacity > SIZE_MAX / 2 / sizeof(*frames)) { result = VALUE_EQUALITY_ERROR; break; }
                 size_t next_capacity = capacity * 2;
@@ -632,11 +651,10 @@ ValueEquality value_equal(const Value *a, const Value *b)
                 if (frames != inline_frames) free(frames);
                 frames = next; capacity = next_capacity;
             }
-            frames[used++] = (EqualityFrame){left, right, count, 1};
-            a = left[0]; b = right[0];
+            frames[used++] = child;
+            a = child.left[0]; b = child.right[0];
             continue;
         }
-advance:
         while (used && frames[used - 1].next == frames[used - 1].count) used--;
         if (!used) break;
         EqualityFrame *frame = &frames[used - 1];
@@ -646,6 +664,17 @@ advance:
     return result;
 }

+ValueEquality value_equal(const Value *a, const Value *b)
+{
+    if ((a && a->worker_endpoint_contained) || (b && b->worker_endpoint_contained)) {
+        return VALUE_EQUALITY_ERROR;
+    }
+    EqualityFrame root;
+    ValueEquality result = equality_pair(a, b, &root);
+    if (result == VALUE_UNEQUAL || !root.count) return result;
+    return equality_walk(root);
+}
+
 char *copy_text(const char *text_value)
 {
     size_t n = strlen(text_value);
```

### Second-variant check provenance

Base revision: 76a23978b275c3c49635f55c7c50727509bc642f, branch feature/typed-worker-transport.
Working directory: the core checkout.

Variant1 is archived at /tmp/panack-terminal-equality-v1-archive. Its source, objects, tests, runtime/microbenchmark binaries and measurement records were not modified. The second variant differs by five added lines in src/vm/value.c, consisting of a comment and GCC/Clang-guarded always_inline attribute on the existing private static inline equality_pair. The existing guarded noinline walker remains. Plain-C fallback preserves semantics without promising equivalent code generation. Tests are unchanged; this method records pre-measurement checks.

#### Toolchain

```
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin25.5.0
Thread model: posix
InstalledDir: /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin
```

#### Commands and results

Executed sequentially, all exit 0:

```sh
make -j4 native-module-build native-fault-build > /tmp/panack-terminal-equality-v2-build.log 2>&1
otool -tvV build/vm/test_modules | sed -n '/^_value_equal:/,/^_copy_text:/p' > /tmp/panack-terminal-equality-v2-linked-assembly.txt
nm build/vm/value.o > /tmp/panack-terminal-equality-v2-symbols.txt
build/vm/test_modules value-depth > /tmp/panack-terminal-equality-v2-normal-tests.log 2>&1
build/fault/test_faults value-depth >> /tmp/panack-terminal-equality-v2-normal-tests.log 2>&1
make -j4 BUILD_DIR=build/sanitize CFLAGS='-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined' LDFLAGS='-fsanitize=address,undefined' native-module-build native-fault-build > /tmp/panack-terminal-equality-v2-sanitize-build.log 2>&1
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/vm/test_modules value-depth > /tmp/panack-terminal-equality-v2-sanitize-tests.log 2>&1
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/fault/test_faults value-depth >> /tmp/panack-terminal-equality-v2-sanitize-tests.log 2>&1
git diff --check
```

Both normal and sanitizer logs report:

```
native value-depth contracts: ok
handler
handler
handler
handler
handler
handler
handler
typed service allocation failures: 39 checked
value-depth allocation failures: ok
```

Sanitizer log:

```
native value-depth contracts: ok
handler
handler
handler
handler
handler
handler
handler
typed service allocation failures: 39 checked
value-depth allocation failures: ok
```

No sanitizer diagnostics. Existing tests include terminal/mixed comparisons, endpoint rejection order, deep iterative traversal and exact allocation/failure schedules at31/32/33/64/65. Baseline differential was established for these unchanged tests in /tmp/panack-terminal-equality-baseline-method.md; it was not rerun in this attribute-only iteration.

#### Linked assembly observations

No equality_pair symbol is present in normal value.o and no equality_pair call or symbol appears in the linked equality functions. Both public and walker paths contain classifier code inline.

Public value_equal begins at0x100079f8c, reserves0x40, then checks root endpoint flags before pointer identity and kind. The only equality helper call is to equality_walk at0x10007a0ac, reachable for equal nonempty structural roots. Walker begins0x10007a11c and reserves0x60+0x420=0x480. Terminal comparisons therefore defer the large traversal frame; structural roots may have public and walker frames simultaneously. This is code-generation evidence, not a performance result. At this pre-measurement checkpoint, the full matrix and matching microbenchmark comparison had not yet run.

#### SHA-256 pins

Captured after checks completed and before broader native checks.

```
bbb505bb9b32cf13ac3e1008bed76a0e5d56fe2c8fe01b42c11ebe0e98460b7b  src/vm/value.c
47861607c45f3baa9d3741dec2632f719b1215a54d70977e29c13853c15b37a4  tests/unit/vm/value_depth.c
54c63927596e87067294cf32067738bdaf568b875c090401d1e5b40278ee17a9  tests/unit/vm/native_faults.c
fd52b566488a3d1ec7c1ad49d91feee56177cc0942a28ca47a8d0c19c4ecdba3  build/vm/value.o
fd738960a5441bc23db68064b2eb316aa119965325454fe9df30774c4b063fdb  build/fault/value.o
870fdd44e64ec5d6ce41069f3480308a6f7faaac8a0658230ee79aa436ebc3ef  build/sanitize/vm/value.o
956e3cda509cbccc534e7168eb4ba5a502df5ea2c3728d717868e0aae34196a6  build/sanitize/fault/value.o
2de0b6697c6f6e54c111c79b9c0ddf4af99c09fb05671af44f0b7f89f144a2c8  build/vm/test_modules
d3e6ab0ed1416084e53dbc075b8ac2cc184e172550109fc9b31073c3d318557e  build/fault/test_faults
ef60c4f5e6a87b67b09fa3ff8c244fd88a65737ecab39cff62960fdf70a101a4  build/sanitize/vm/test_modules
defcf976bc609ebf7b807e15990c3d1061adbedf3431c24edfa7f1c1280ae345  build/sanitize/fault/test_faults
66d6a9dbcb00db4a9aaeaef28d861f309ac8c8f9a24c735d45ada1f5ec7842b8  /tmp/panack-terminal-equality-v2-linked-assembly.txt
f54b93ac08c16a3a9fb43d801389369818030b6dce65c75dfe4f9e26dc9d3137  /tmp/panack-terminal-equality-v2-symbols.txt
b5a4431af512051b9514993f395f4e6377df9f8955f6e613abb05f346d872b26  /tmp/panack-terminal-equality-v1-archive/value.c
```

### Focused equality measurements

These comparisons were declared before inspecting the main matrix results.
They run separately after each matrix, with no concurrent builds or tests.
Each scenario uses equal distinct values: Bool, an empty variant with matching
text in separate name buffers, a mixed eight-child array, and independent
65-level arrays. Fixed loop counts are 50 million, 50 million, 8 million and
1 million; depth 65 requires two ordinary traversal-growth allocations.

The same separately compiled harness object and non-value VM objects are linked
without LTO. An additional equality assertion precedes every timed loop.
Construction and that assertion are outside the monotonic loop timer but inside
whole-process timing and instruction counts. Every iteration asserts and consumes
the result. Each series retains eight labelled warm-up launches and 32 measured
launches, giving four adjacent pairs per scenario with each order twice.

No results are excluded. Loop times are short; process-wall precision is
0.01 seconds, and paired variation remains visible. These equal-only synthetic
cases cannot characterise early mismatches or all equality workloads. Changes
are ratios of medians. They supplement, rather than replace, the main matrix.

#### First variant

| Scenario | Baseline loop median, s | Candidate loop median, s | Loop change | Process instruction change | Paired loop deltas, s |
| --- | --- | --- | --- | --- | --- |
| scalar | 0.113258 | 0.096218 | -15.04% | -27.06% | -0.017475, -0.017118, -0.010395, -0.024104 |
| empty-named | 0.209651 | 0.193248 | -7.82% | -13.32% | +0.010941, -0.057304, +0.035874, -0.043746 |
| shallow8 | 0.162179 | 0.199896 | 23.26% | 19.69% | +0.044485, +0.041543, +0.032194, +0.039650 |
| deep65 | 0.162396 | 0.281022 | 73.05% | 25.01% | +0.116162, +0.120399, +0.119189, +0.124150 |

Binary SHA-256 pins (the runner reads these exact JSON contents):

```json
{
  "baseline": "101d9bd9ee52ff764a270077d0295b37519083ea68e193a688d1dc78d7f1494b",
  "candidate": "8c699b0b301e050bca4f97c5a110dfe9e9b6a7df242c6a1192000aa82b159f90"
}
```

All observations, including warm-ups:

```jsonl
{"id":"0-candidate-scalar","round":0,"warmup":true,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.110325,"checksum":50000000,"wall":0.48,"user":0.11,"sys":0,"rss":6045696,"instructions":2831461439}
{"id":"0-baseline-scalar","round":0,"warmup":true,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.122204,"checksum":50000000,"wall":0.42,"user":0.12,"sys":0,"rss":6029312,"instructions":3881398573}
{"id":"0-candidate-empty-named","round":0,"warmup":true,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.181478,"checksum":50000000,"wall":0.18,"user":0.18,"sys":0,"rss":6045696,"instructions":4881057288}
{"id":"0-baseline-empty-named","round":0,"warmup":true,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.191208,"checksum":50000000,"wall":0.19,"user":0.19,"sys":0,"rss":6029312,"instructions":5630748884}
{"id":"0-candidate-shallow8","round":0,"warmup":true,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.202144,"checksum":8000000,"wall":0.2,"user":0.2,"sys":0,"rss":6045696,"instructions":5350763371}
{"id":"0-baseline-shallow8","round":0,"warmup":true,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.164615,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4471095265}
{"id":"0-candidate-deep65","round":0,"warmup":true,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.278727,"checksum":1000000,"wall":0.28,"user":0.27,"sys":0,"rss":6062080,"instructions":5487040798}
{"id":"0-baseline-deep65","round":0,"warmup":true,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.161543,"checksum":1000000,"wall":0.16,"user":0.16,"sys":0,"rss":6062080,"instructions":4446820967}
{"id":"1-baseline-scalar","round":1,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.110139,"checksum":50000000,"wall":0.11,"user":0.11,"sys":0,"rss":6029312,"instructions":3880783574}
{"id":"1-candidate-scalar","round":1,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.092664,"checksum":50000000,"wall":0.09,"user":0.09,"sys":0,"rss":6045696,"instructions":2830747505}
{"id":"1-baseline-empty-named","round":1,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.196577,"checksum":50000000,"wall":0.2,"user":0.19,"sys":0,"rss":6029312,"instructions":5630870174}
{"id":"1-candidate-empty-named","round":1,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.207518,"checksum":50000000,"wall":0.21,"user":0.2,"sys":0,"rss":6045696,"instructions":4880904191}
{"id":"1-baseline-shallow8","round":1,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.164943,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4471129177}
{"id":"1-candidate-shallow8","round":1,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.209428,"checksum":8000000,"wall":0.21,"user":0.21,"sys":0,"rss":6045696,"instructions":5351266722}
{"id":"1-baseline-deep65","round":1,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.163327,"checksum":1000000,"wall":0.16,"user":0.16,"sys":0,"rss":6062080,"instructions":4447261265}
{"id":"1-candidate-deep65","round":1,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.279489,"checksum":1000000,"wall":0.28,"user":0.28,"sys":0,"rss":6078464,"instructions":5559116415}
{"id":"2-candidate-scalar","round":2,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.099772,"checksum":50000000,"wall":0.1,"user":0.1,"sys":0,"rss":6045696,"instructions":2830730729}
{"id":"2-baseline-scalar","round":2,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.11689,"checksum":50000000,"wall":0.12,"user":0.11,"sys":0,"rss":6029312,"instructions":3880856282}
{"id":"2-candidate-empty-named","round":2,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.173548,"checksum":50000000,"wall":0.17,"user":0.17,"sys":0,"rss":6045696,"instructions":4880867303}
{"id":"2-baseline-empty-named","round":2,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.230852,"checksum":50000000,"wall":0.23,"user":0.23,"sys":0,"rss":6029312,"instructions":5630976229}
{"id":"2-candidate-shallow8","round":2,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.200957,"checksum":8000000,"wall":0.2,"user":0.2,"sys":0,"rss":6045696,"instructions":5350919439}
{"id":"2-baseline-shallow8","round":2,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.159414,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4470822847}
{"id":"2-candidate-deep65","round":2,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.282994,"checksum":1000000,"wall":0.28,"user":0.28,"sys":0,"rss":6078464,"instructions":5559058429}
{"id":"2-baseline-deep65","round":2,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.162595,"checksum":1000000,"wall":0.16,"user":0.16,"sys":0,"rss":6062080,"instructions":4447130763}
{"id":"3-baseline-scalar","round":3,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.111196,"checksum":50000000,"wall":0.11,"user":0.11,"sys":0,"rss":6029312,"instructions":3880657600}
{"id":"3-candidate-scalar","round":3,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.100801,"checksum":50000000,"wall":0.1,"user":0.1,"sys":0,"rss":6045696,"instructions":2830722427}
{"id":"3-baseline-empty-named","round":3,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.187917,"checksum":50000000,"wall":0.19,"user":0.18,"sys":0,"rss":6029312,"instructions":5630903969}
{"id":"3-candidate-empty-named","round":3,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.223791,"checksum":50000000,"wall":0.22,"user":0.22,"sys":0,"rss":6045696,"instructions":4880970760}
{"id":"3-baseline-shallow8","round":3,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.16664,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4470972244}
{"id":"3-candidate-shallow8","round":3,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.198834,"checksum":8000000,"wall":0.2,"user":0.19,"sys":0,"rss":6045696,"instructions":5352762306}
{"id":"3-baseline-deep65","round":3,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.162198,"checksum":1000000,"wall":0.16,"user":0.16,"sys":0,"rss":6045696,"instructions":4374806165}
{"id":"3-candidate-deep65","round":3,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.281387,"checksum":1000000,"wall":0.28,"user":0.28,"sys":0,"rss":6062080,"instructions":5487044488}
{"id":"4-candidate-scalar","round":4,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.091215,"checksum":50000000,"wall":0.09,"user":0.09,"sys":0,"rss":6045696,"instructions":2830679874}
{"id":"4-baseline-scalar","round":4,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.115319,"checksum":50000000,"wall":0.11,"user":0.11,"sys":0,"rss":6029312,"instructions":3880685154}
{"id":"4-candidate-empty-named","round":4,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.178979,"checksum":50000000,"wall":0.18,"user":0.17,"sys":0,"rss":6045696,"instructions":4880880125}
{"id":"4-baseline-empty-named","round":4,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.222725,"checksum":50000000,"wall":0.22,"user":0.22,"sys":0,"rss":6029312,"instructions":5630948942}
{"id":"4-candidate-shallow8","round":4,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.192217,"checksum":8000000,"wall":0.19,"user":0.19,"sys":0,"rss":6045696,"instructions":5350887956}
{"id":"4-baseline-shallow8","round":4,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.152567,"checksum":8000000,"wall":0.15,"user":0.15,"sys":0,"rss":6029312,"instructions":4470828741}
{"id":"4-candidate-deep65","round":4,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.280656,"checksum":1000000,"wall":0.28,"user":0.28,"sys":0,"rss":6078464,"instructions":5559489323}
{"id":"4-baseline-deep65","round":4,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.156506,"checksum":1000000,"wall":0.15,"user":0.15,"sys":0,"rss":6062080,"instructions":4446877852}
```

#### Second variant

| Scenario | Baseline loop median, s | Candidate loop median, s | Loop change | Process instruction change | Paired loop deltas, s |
| --- | --- | --- | --- | --- | --- |
| scalar | 0.112506 | 0.060916 | -45.86% | -45.09% | -0.046204, -0.050605, -0.058225, -0.047877 |
| empty-named | 0.191552 | 0.156805 | -18.14% | -25.77% | -0.040121, -0.043337, -0.020900, -0.036374 |
| shallow8 | 0.166979 | 0.151250 | -9.42% | -10.91% | -0.010354, -0.013686, -0.013664, -0.018429 |
| deep65 | 0.167093 | 0.180244 | 7.87% | -3.39% | +0.022328, +0.009363, +0.011410, +0.011399 |

Binary SHA-256 pins (the runner reads these exact JSON contents):

```json
{
  "baseline": "101d9bd9ee52ff764a270077d0295b37519083ea68e193a688d1dc78d7f1494b",
  "candidate": "3890f4f1bc8c7e865e5c663cbaec6d5edf8302a5ba7f628d80576840f6843c52"
}
```

All observations, including warm-ups:

```jsonl
{"id":"0-candidate-scalar","round":0,"warmup":true,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.061195,"checksum":50000000,"wall":0.35,"user":0.06,"sys":0,"rss":6029312,"instructions":2131488509}
{"id":"0-baseline-scalar","round":0,"warmup":true,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.118804,"checksum":50000000,"wall":0.12,"user":0.12,"sys":0,"rss":6029312,"instructions":3881625513}
{"id":"0-candidate-empty-named","round":0,"warmup":true,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.151027,"checksum":50000000,"wall":0.15,"user":0.15,"sys":0,"rss":6029312,"instructions":4180890376}
{"id":"0-baseline-empty-named","round":0,"warmup":true,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.190188,"checksum":50000000,"wall":0.19,"user":0.19,"sys":0,"rss":6029312,"instructions":5632093762}
{"id":"0-candidate-shallow8","round":0,"warmup":true,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.14066,"checksum":8000000,"wall":0.14,"user":0.14,"sys":0,"rss":6029312,"instructions":3983010677}
{"id":"0-baseline-shallow8","round":0,"warmup":true,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.163403,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4471164747}
{"id":"0-candidate-deep65","round":0,"warmup":true,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.179733,"checksum":1000000,"wall":0.18,"user":0.18,"sys":0,"rss":6045696,"instructions":4190354732}
{"id":"0-baseline-deep65","round":0,"warmup":true,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.162457,"checksum":1000000,"wall":0.16,"user":0.16,"sys":0,"rss":6062080,"instructions":4447035010}
{"id":"1-baseline-scalar","round":1,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.113114,"checksum":50000000,"wall":0.11,"user":0.11,"sys":0,"rss":6029312,"instructions":3880829312}
{"id":"1-candidate-scalar","round":1,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.06691,"checksum":50000000,"wall":0.07,"user":0.06,"sys":0,"rss":6029312,"instructions":2130864719}
{"id":"1-baseline-empty-named","round":1,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.226747,"checksum":50000000,"wall":0.23,"user":0.22,"sys":0,"rss":6029312,"instructions":5632769440}
{"id":"1-candidate-empty-named","round":1,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.186626,"checksum":50000000,"wall":0.19,"user":0.18,"sys":0,"rss":6029312,"instructions":4182649819}
{"id":"1-baseline-shallow8","round":1,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.169227,"checksum":8000000,"wall":0.17,"user":0.16,"sys":0,"rss":6029312,"instructions":4476706333}
{"id":"1-candidate-shallow8","round":1,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.158873,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":3988008908}
{"id":"1-baseline-deep65","round":1,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.166652,"checksum":1000000,"wall":0.17,"user":0.16,"sys":0,"rss":6062080,"instructions":4447343815}
{"id":"1-candidate-deep65","round":1,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.18898,"checksum":1000000,"wall":0.19,"user":0.18,"sys":0,"rss":6062080,"instructions":4265291683}
{"id":"2-candidate-scalar","round":2,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.061292,"checksum":50000000,"wall":0.06,"user":0.06,"sys":0,"rss":6029312,"instructions":2131033731}
{"id":"2-baseline-scalar","round":2,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.111897,"checksum":50000000,"wall":0.11,"user":0.11,"sys":0,"rss":6029312,"instructions":3880954389}
{"id":"2-candidate-empty-named","round":2,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.147791,"checksum":50000000,"wall":0.15,"user":0.14,"sys":0,"rss":6029312,"instructions":4181078379}
{"id":"2-baseline-empty-named","round":2,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.191128,"checksum":50000000,"wall":0.19,"user":0.19,"sys":0,"rss":6029312,"instructions":5631762512}
{"id":"2-candidate-shallow8","round":2,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.150562,"checksum":8000000,"wall":0.15,"user":0.15,"sys":0,"rss":6029312,"instructions":3983706489}
{"id":"2-baseline-shallow8","round":2,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.164248,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4470958316}
{"id":"2-candidate-deep65","round":2,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.181707,"checksum":1000000,"wall":0.18,"user":0.18,"sys":0,"rss":6045696,"instructions":4189995798}
{"id":"2-baseline-deep65","round":2,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.172344,"checksum":1000000,"wall":0.17,"user":0.17,"sys":0,"rss":6045696,"instructions":4374867326}
{"id":"3-baseline-scalar","round":3,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.118765,"checksum":50000000,"wall":0.12,"user":0.11,"sys":0,"rss":6029312,"instructions":3880687597}
{"id":"3-candidate-scalar","round":3,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.06054,"checksum":50000000,"wall":0.06,"user":0.06,"sys":0,"rss":6029312,"instructions":2131913054}
{"id":"3-baseline-empty-named","round":3,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.178909,"checksum":50000000,"wall":0.18,"user":0.17,"sys":0,"rss":6029312,"instructions":5634280319}
{"id":"3-candidate-empty-named","round":3,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.158009,"checksum":50000000,"wall":0.16,"user":0.15,"sys":0,"rss":6029312,"instructions":4181112235}
{"id":"3-baseline-shallow8","round":3,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.165602,"checksum":8000000,"wall":0.16,"user":0.16,"sys":0,"rss":6029312,"instructions":4470890103}
{"id":"3-candidate-shallow8","round":3,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.151938,"checksum":8000000,"wall":0.15,"user":0.15,"sys":0,"rss":6029312,"instructions":3982767126}
{"id":"3-baseline-deep65","round":3,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.166805,"checksum":1000000,"wall":0.17,"user":0.16,"sys":0,"rss":6045696,"instructions":4374983473}
{"id":"3-candidate-deep65","round":3,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.178215,"checksum":1000000,"wall":0.18,"user":0.17,"sys":0,"rss":6062080,"instructions":4261919025}
{"id":"4-candidate-scalar","round":4,"warmup":false,"variant":"candidate","scenario":"scalar","iterations":50000000,"loopSeconds":0.060064,"checksum":50000000,"wall":0.06,"user":0.06,"sys":0,"rss":6029312,"instructions":2130669060}
{"id":"4-baseline-scalar","round":4,"warmup":false,"variant":"baseline","scenario":"scalar","iterations":50000000,"loopSeconds":0.107941,"checksum":50000000,"wall":0.11,"user":0.1,"sys":0,"rss":6029312,"instructions":3880996468}
{"id":"4-candidate-empty-named","round":4,"warmup":false,"variant":"candidate","scenario":"empty-named","iterations":50000000,"loopSeconds":0.155602,"checksum":50000000,"wall":0.15,"user":0.15,"sys":0,"rss":6029312,"instructions":4180858990}
{"id":"4-baseline-empty-named","round":4,"warmup":false,"variant":"baseline","scenario":"empty-named","iterations":50000000,"loopSeconds":0.191976,"checksum":50000000,"wall":0.19,"user":0.19,"sys":0,"rss":6029312,"instructions":5630742891}
{"id":"4-candidate-shallow8","round":4,"warmup":false,"variant":"candidate","scenario":"shallow8","iterations":8000000,"loopSeconds":0.149926,"checksum":8000000,"wall":0.15,"user":0.15,"sys":0,"rss":6029312,"instructions":3982924024}
{"id":"4-baseline-shallow8","round":4,"warmup":false,"variant":"baseline","scenario":"shallow8","iterations":8000000,"loopSeconds":0.168355,"checksum":8000000,"wall":0.17,"user":0.16,"sys":0,"rss":6029312,"instructions":4470996156}
{"id":"4-candidate-deep65","round":4,"warmup":false,"variant":"candidate","scenario":"deep65","iterations":1000000,"loopSeconds":0.17878,"checksum":1000000,"wall":0.18,"user":0.18,"sys":0,"rss":6062080,"instructions":4261704227}
{"id":"4-baseline-deep65","round":4,"warmup":false,"variant":"baseline","scenario":"deep65","iterations":1000000,"loopSeconds":0.167381,"checksum":1000000,"wall":0.17,"user":0.16,"sys":0,"rss":6062080,"instructions":4447517838}
```

The first variant improves the Bool median 15.04% and empty-variant median
7.82% (mixed pair directions), but worsens shallow equality 23.26% and deep
equality 73.05%, both in every pair. The second variant improves Bool 45.86%,
empty variant 18.14% and shallow equality 9.42%, each in every pair, but deep
equality worsens 7.87% in every pair. Changed classifier calls are an observed
mechanism; these comparisons do not isolate them from all other code-layout
effects or explain the entire compiler outcome.

#### Focused reproduction

The final checkout contains the restored baseline value.c and value.o. Do not
run the candidate link scripts against that baseline object. In an isolated
checkout, prepare the common VM objects and baseline value object with the
commands above. Apply the first-variant patch and rebuild build/vm/value.o
with the recorded O2 flags before running the first micro build. Then restore
value.c to the baseline, apply the second-variant patch and rebuild only
build/vm/value.o before running the second micro build. Keep the harness,
baseline object and all non-value objects unchanged between the two builds.
The archived first-variant value.o may alternatively replace that candidate
object in the first link command. Verify the recorded source and binary hashes.

The first build compiles the shared harness and links both variants. The second
reuses that harness object and the identical baseline binary, linking only a new
candidate. Binary-pin JSON contents appear with each series above; save them
to the paths read by the respective runners. Output directories must not exist.

```c
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "value.h"
#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Borrowed stack fixtures: never retain/release these Values. Build separately
 * from value.o without LTO so each equality call remains an external call. */
static double seconds(void)
{
    struct timespec now;
    assert(clock_gettime(CLOCK_MONOTONIC, &now) == 0);
    return (double)now.tv_sec + (double)now.tv_nsec * 1e-9;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s scalar|empty-named|shallow8|deep65\n", argv[0]);
        return 2;
    }
    uint32_t left_limb = 17, right_limb = 17;
    uint8_t left_bytes[] = {'a', 0, 'b'}, right_bytes[] = {'a', 0, 'b'};
    char left_name[] = "Example.Empty", right_name[] = "Example.Empty";
    Value left[8] = {
        {.refs = 1, .kind = V_BOOL, .as.boolean = true},
        {.refs = 1, .kind = V_NAT, .as.integer = {1, 1, &left_limb}},
        {.refs = 1, .kind = V_INT, .as.integer = {-1, 1, &left_limb}},
        {.refs = 1, .kind = V_STR, .as.bytes = {.length = 3, .characters = 3, .ascii = true, .data = left_bytes}},
        {.refs = 1, .kind = V_BYTES, .as.bytes = {.length = 3, .data = left_bytes}},
        {.refs = 1, .kind = V_UNIT},
        {.refs = 1, .kind = V_ARRAY},
        {.refs = 1, .kind = V_VARIANT, .as.named = {.name = left_name}}};
    Value right[8];
    memcpy(right, left, sizeof(right));
    right[1].as.integer.limbs = &right_limb;
    right[2].as.integer.limbs = &right_limb;
    right[3].as.bytes.data = right_bytes;
    right[4].as.bytes.data = right_bytes;
    right[7].as.named.name = right_name;
    Value *left_items[8], *right_items[8];
    for (size_t i = 0; i < 8; i++) {
        left_items[i] = &left[i];
        right_items[i] = &right[i];
    }
    Value shallow_left = {.refs = 1, .kind = V_ARRAY, .as.sequence = {.count = 8, .items = left_items}};
    Value shallow_right = {.refs = 1, .kind = V_ARRAY, .as.sequence = {.count = 8, .items = right_items}};
    Value deep_left[65], deep_right[65];
    Value *left_children[65], *right_children[65];
    for (size_t i = 0; i < 65; i++) {
        left_children[i] = i ? &deep_left[i - 1] : &left[0];
        right_children[i] = i ? &deep_right[i - 1] : &right[0];
        deep_left[i] = (Value){.refs = 1, .kind = V_ARRAY, .as.sequence = {.count = 1, .items = &left_children[i]}};
        deep_right[i] = (Value){.refs = 1, .kind = V_ARRAY, .as.sequence = {.count = 1, .items = &right_children[i]}};
    }
    const Value *a, *b;
    uint64_t iterations;
    if (!strcmp(argv[1], "scalar")) {
        a = &left[0]; b = &right[0]; iterations = UINT64_C(50000000);
    } else if (!strcmp(argv[1], "empty-named")) {
        a = &left[7]; b = &right[7]; iterations = UINT64_C(50000000);
    } else if (!strcmp(argv[1], "shallow8")) {
        a = &shallow_left; b = &shallow_right; iterations = UINT64_C(8000000);
    } else if (!strcmp(argv[1], "deep65")) {
        a = &deep_left[64]; b = &deep_right[64]; iterations = UINT64_C(1000000);
    } else {
        fprintf(stderr, "unknown scenario: %s\n", argv[1]);
        return 2;
    }
    assert(a != b);
    assert(value_equal(a, b) == VALUE_EQUAL);
    uint64_t checksum = 0;
    double start = seconds();
    for (uint64_t i = 0; i < iterations; i++) {
        ValueEquality result = value_equal(a, b);
        assert(result == VALUE_EQUAL);
        checksum += (uint64_t)result;
    }
    double elapsed = seconds() - start;
    assert(checksum == iterations);
    printf("%s,%" PRIu64 ",%.9f,%" PRIu64 "\n", argv[1], iterations, elapsed, checksum);
    return 0;
}
```

```sh
#!/bin/sh
set -eu
# Run only after the fixed matrix finishes, from the core checkout. No make.
cc -O2 -std\=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -pthread -c /tmp/panack-terminal-equality-micro.c -o /tmp/panack-terminal-equality-micro.o
cc -O2 -std\=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -pthread /tmp/panack-terminal-equality-micro.o build/vm/bigint.o build/vm/buffer.o build/vm/builtins.o build/vm/builtins_collections.o build/vm/builtins_http_state.o build/vm/builtins_numeric.o build/vm/builtins_text.o build/vm/builtins_vm.o build/vm/console_read.o build/vm/console_write.o build/vm/coverage.o build/vm/coverage_session.o build/vm/decode.o build/vm/digest.o build/vm/execute.o build/vm/filesystem_stage.o build/vm/gzip_stream.o build/vm/host.o build/vm/host_capabilities.o build/vm/host_types.o build/vm/http_runtime.o build/vm/http_state.o build/vm/http_transport.o build/vm/numeric.o build/vm/process_async.o build/vm/program.o build/vm/render.o build/vm/root_read.o build/vm/schema.o build/vm/snapshot.o build/vm/state.o build/vm/tasks.o build/vm/tcp.o build/vm/tcp_server.o build/vm/typed_native.o build/vm/utf8.o /tmp/panack-terminal-equality-baseline-value.o build/vm/verify.o build/vm/worker_group.o build/vm/worker_queue.o build/vm/worker_service.o build/vm/worker_wait.o -o /tmp/panack-terminal-equality-micro-baseline -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
cc -O2 -std\=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -pthread /tmp/panack-terminal-equality-micro.o build/vm/bigint.o build/vm/buffer.o build/vm/builtins.o build/vm/builtins_collections.o build/vm/builtins_http_state.o build/vm/builtins_numeric.o build/vm/builtins_text.o build/vm/builtins_vm.o build/vm/console_read.o build/vm/console_write.o build/vm/coverage.o build/vm/coverage_session.o build/vm/decode.o build/vm/digest.o build/vm/execute.o build/vm/filesystem_stage.o build/vm/gzip_stream.o build/vm/host.o build/vm/host_capabilities.o build/vm/host_types.o build/vm/http_runtime.o build/vm/http_state.o build/vm/http_transport.o build/vm/numeric.o build/vm/process_async.o build/vm/program.o build/vm/render.o build/vm/root_read.o build/vm/schema.o build/vm/snapshot.o build/vm/state.o build/vm/tasks.o build/vm/tcp.o build/vm/tcp_server.o build/vm/typed_native.o build/vm/utf8.o build/vm/value.o build/vm/verify.o build/vm/worker_group.o build/vm/worker_queue.o build/vm/worker_service.o build/vm/worker_wait.o -o /tmp/panack-terminal-equality-micro-candidate -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a

#!/bin/sh
set -eu
cc -O2 -std\=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -pthread /tmp/panack-terminal-equality-micro.o build/vm/bigint.o build/vm/buffer.o build/vm/builtins.o build/vm/builtins_collections.o build/vm/builtins_http_state.o build/vm/builtins_numeric.o build/vm/builtins_text.o build/vm/builtins_vm.o build/vm/console_read.o build/vm/console_write.o build/vm/coverage.o build/vm/coverage_session.o build/vm/decode.o build/vm/digest.o build/vm/execute.o build/vm/filesystem_stage.o build/vm/gzip_stream.o build/vm/host.o build/vm/host_capabilities.o build/vm/host_types.o build/vm/http_runtime.o build/vm/http_state.o build/vm/http_transport.o build/vm/numeric.o build/vm/process_async.o build/vm/program.o build/vm/render.o build/vm/root_read.o build/vm/schema.o build/vm/snapshot.o build/vm/state.o build/vm/tasks.o build/vm/tcp.o build/vm/tcp_server.o build/vm/typed_native.o build/vm/utf8.o build/vm/value.o build/vm/verify.o build/vm/worker_group.o build/vm/worker_queue.o build/vm/worker_service.o build/vm/worker_wait.o -o /tmp/panack-terminal-equality-inline-micro-candidate -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
```

```javascript
const fs=require('fs'),crypto=require('crypto'),assert=require('assert/strict'),{spawnSync}=require('child_process');
const out='/tmp/panack-terminal-equality-micro-results';fs.mkdirSync(out);
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const binaries={baseline:'/tmp/panack-terminal-equality-micro-baseline',candidate:'/tmp/panack-terminal-equality-micro-candidate'};
const pins=JSON.parse(fs.readFileSync('/tmp/panack-terminal-equality-micro-binaries.json'));
for(const[v,p]of Object.entries(binaries))assert.equal(hash(p),pins[v]);
const iterations={scalar:50000000,'empty-named':50000000,shallow8:8000000,deep65:1000000};
const report={pins,rows:[],completed:false};
for(let round=0;round<=4;round++)for(const scenario of Object.keys(iterations))for(const variant of(round%2?['baseline','candidate']:['candidate','baseline'])){
 const id=`${round}-${variant}-${scenario}`;
 const r=spawnSync('/usr/bin/time',['-l',binaries[variant],scenario],{encoding:'utf8',env:{...process.env,LC_ALL:'C'},timeout:180000});
 fs.writeFileSync(`${out}/${id}.stdout`,r.stdout||'');fs.writeFileSync(`${out}/${id}.time`,r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 const fields=r.stdout.trim().split(',');assert.equal(fields[0],scenario);assert.equal(+fields[1],iterations[scenario]);assert.equal(+fields[3],iterations[scenario]);assert(Number.isFinite(+fields[2])&&+fields[2]>0);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,warmup:round===0,variant,scenario,iterations:+fields[1],loopSeconds:+fields[2],checksum:+fields[3],wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1]};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
for(const[v,p]of Object.entries(binaries))assert.equal(hash(p),pins[v]);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```javascript
const fs=require('fs'),crypto=require('crypto'),assert=require('assert/strict'),{spawnSync}=require('child_process');
const out='/tmp/panack-terminal-equality-inline-micro-results';fs.mkdirSync(out);
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const binaries={baseline:'/tmp/panack-terminal-equality-micro-baseline',candidate:'/tmp/panack-terminal-equality-inline-micro-candidate'};
const pins=JSON.parse(fs.readFileSync('/tmp/panack-terminal-equality-inline-micro-binaries.json'));
for(const[v,p]of Object.entries(binaries))assert.equal(hash(p),pins[v]);
const iterations={scalar:50000000,'empty-named':50000000,shallow8:8000000,deep65:1000000};
const report={pins,rows:[],completed:false};
for(let round=0;round<=4;round++)for(const scenario of Object.keys(iterations))for(const variant of(round%2?['baseline','candidate']:['candidate','baseline'])){
 const id=`${round}-${variant}-${scenario}`;
 const r=spawnSync('/usr/bin/time',['-l',binaries[variant],scenario],{encoding:'utf8',env:{...process.env,LC_ALL:'C'},timeout:180000});
 fs.writeFileSync(`${out}/${id}.stdout`,r.stdout||'');fs.writeFileSync(`${out}/${id}.time`,r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 const fields=r.stdout.trim().split(',');assert.equal(fields[0],scenario);assert.equal(+fields[1],iterations[scenario]);assert.equal(+fields[3],iterations[scenario]);assert(Number.isFinite(+fields[2])&&+fields[2]>0);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,warmup:round===0,variant,scenario,iterations:+fields[1],loopSeconds:+fields[2],checksum:+fields[3],wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1]};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
for(const[v,p]of Object.entries(binaries))assert.equal(hash(p),pins[v]);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

### Next diagnostic boundary

Before another equality refactor, measure the retained compiler workloads
more directly: root-kind frequencies, terminal versus structural comparisons,
visited pairs, depth and growth-allocation counts. Distinguish public root
calls from nested pairs and record terminal reasons (endpoint, identity, kind,
header, empty or scalar), structural entries and maximum simultaneous frames.
Use fixed bounded counters with explicit overflow and thread-scope treatment.
Use a separate diagnostic
build and exact emitted-byte parity. Instrumentation changes execution costs,
so these counts are attribution evidence, not timing evidence. No such probe
or subsequent optimisation is implemented by this checkpoint. Ordinary-v9
concerns, final performance acceptance and default-v10 promotion remain open.


## GI#789 call-environment validation, 10 December 2026

This experiment was rejected: the measured candidate does not improve the
workloads below. Production runtime sources are restored to a9f45d53; the new
regression tests and evidence are retained. The following describes the rejected
candidate.

Call construction already checks the generic arity and every argument's owner,
then retains the complete generic prefix before resolving parameter and result
schemas. This experiment avoids repeating those environment checks for each
resolution inside that construction. Public resolution still performs them.

The private helper retains output clearing, owner/expression/argument-vector
checks, closed-budget precedence and per-expression binder-scope checks. Graph
traversal, allocation order, reference limits, depth, quota and partial cleanup
are unchanged. The bypass is confined to the two construction call sites after
validation and successful prefix retention. Existing thread confinement and
the absence of callbacks during construction keep those facts stable. No cache,
metadata field, allocation-layout or bytecode-version change is introduced.

The preceding sampled profile includes resolution under parameter and result
construction. It motivates this audit but does not quantify redundant checks
or predict a speedup. The fixed warmed comparison below tests the whole binary.

### Validation

New tests cover 64 generic arguments and parameters, first/last aliases, invalid
final arguments, public resolver validation, output clearing and closed-budget
error precedence. Fault injection checks every allocation in call construction,
both compound parameters and the result, including complete rollback and retry.
Existing exact-budget and depth rollback assertions remain.

For the rejected candidate, focused normal and ASan/UBSan schema and schema-fault
suites pass. Both new
suites also pass when linked with the unchanged baseline resolver, independently
checking that the assertions describe existing behaviour. Full normal and
ASan/UBSan native module and fault suites pass; default sweeps each report
7,192 allocation failures, with the new preflight outside that counter. Complete
typed-execution, snapshot normal/fault, policy and browser-runtime bundle checks
pass. Full sanitizer sweeps use detect_leaks=0 and halt_on_error=1, with explicit
allocation baselines checking cleanup. Independent implementation, test and
protocol reviews found no actionable findings. Canonical full programme acceptance remains pending.

### Measurements and disposition

Baseline revision: a9f45d539d49bf7cffffebafe72b10c02c8e6a19. Its runtime is
identical to the preceding retained direct-call index checkpoint. Before VM
SHA-256: `1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d`. Candidate VM SHA-256:
`93c34535d4b181f0325a3aea05fd60845ddb0fc0cbdfe206c3d6a59cf81f8951`, retained locally as
build/performance-remediation/call-validation-vm. Product source SHA-256:
`08ad10bc76392233eb820ccb7ebed7af5d855f9aa1868863d2bf965c76e80aaf`.

The saved workloads are unchanged: the 10-body tree program, 50-body array
program and v9/v10 compiler self-compilation. Artifact hashes are checked by the
runner and recorded in each row. Compiler source and toolchain remain unchanged
from the preceding checkpoint: Apple M5 Pro, macOS 26.5, Apple Clang 21, default
O2 and the same libraries. The v10 compiler also emits the identical v9 artifact.

The fixed protocol uses 12 labelled warm-up launches, then 48 measured launches.
Each workload/format has four adjacent before/after pairs with each order twice.
No observations are excluded or pooled with earlier series. Medians average the
middle two observations. Builds and checks finish before serial timing starts.
OS activity, CPU frequency and binary placement remain uncontrolled; wall
precision is 0.01 seconds. Exact stdout and emitted compiler bytes are asserted
before each observation is recorded. Emitted copies are then deleted; runner
assertions, completion and raw logs are the retained evidence for that equality.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.680 (1.65–1.68) | 1.660 | 62.59 | 42669771431.5 |
| retention | after9 | 1.700 (1.67–1.73) | 1.680 | 62.55 | 42655751679.5 |
| retention | before10 | 2.025 (2.00–2.08) | 2.010 | 62.66 | 54780695849.5 |
| retention | after10 | 2.050 (2.02–2.05) | 2.030 | 62.61 | 54651341327.5 |
| arrays | before9 | 0.665 (0.66–0.72) | 0.660 | 26.03 | 19283258627 |
| arrays | after9 | 0.695 (0.69–0.70) | 0.685 | 27.17 | 19279602244 |
| arrays | before10 | 0.840 (0.80–0.86) | 0.830 | 26.02 | 23862321534.5 |
| arrays | after10 | 0.865 (0.82–0.88) | 0.855 | 25.91 | 23899819061 |
| compiler | before9 | 19.005 (18.95–20.16) | 18.830 | 528.05 | 445850611522 |
| compiler | after9 | 19.255 (19.16–19.44) | 19.030 | 528.89 | 446064978446 |
| compiler | before10 | 22.230 (22.10–22.30) | 22.040 | 523.73 | 512934621151 |
| compiler | after10 | 22.430 (22.33–22.63) | 22.255 | 524.00 | 513373857420 |

Changes are ratios of medians, not medians of paired effects. Positive means
more time or instructions.

| Workload | Format | Wall change | User change | Instruction change | Paired wall deltas, rounds 1–4 (s) |
| --- | --- | --- | --- | --- | --- |
| retention | v9 | 1.19% | 1.20% | -0.03% | -0.01, +0.03, +0.04, +0.05 |
| retention | v10 | 1.23% | 1.00% | -0.24% | +0.02, +0.02, +0.03, -0.03 |
| arrays | v9 | 4.51% | 3.79% | -0.02% | +0.04, -0.03, +0.04, +0.02 |
| arrays | v10 | 2.98% | 3.01% | 0.16% | -0.01, +0.02, +0.08, 0.00 |
| compiler | v9 | 1.32% | 1.06% | 0.05% | +0.21, +0.38, +0.12, -0.72 |
| compiler | v10 | 0.90% | 0.98% | 0.09% | +0.53, +0.14, +0.19, +0.10 |

Reject the runtime change. Typed compiler wall time rises 0.90%, with all four
pairs slower (+0.53, +0.14, +0.19 and +0.10 seconds), and instructions rise
0.09%. Typed tree instructions fall 0.24%, but wall time rises 1.23%; typed
array time rises 2.98%. Ordinary-v9 compiler and array medians also worsen.
There is no measured benefit to justify retaining this implementation.

The source removes repeated validation, but that does not establish less total
machine work or elapsed time. This series does not isolate helper overhead,
code placement or host conditions as causes. No rescue benchmark is used to
reverse the disposition. Earlier ordinary-v9 concerns remain open, and final
performance acceptance and default-v10 promotion remain held.

After rejection, the VM and both native test binaries were rebuilt with the
restored runtime source. Its VM SHA-256 exactly matches the before binary above.
The retained schema and schema-fault suites pass on restored normal and
ASan/UBSan builds (detect_leaks=0, halt_on_error=1). These focused checks validate
the retained tests against the restored runtime; the broad suites described
earlier exercised the rejected candidate. Independent evidence review confirmed
the measurements and disposition.

### Rejected runtime patch

This patch applies to the pinned baseline and reproduces the measured product
source. It is evidence, not part of the retained runtime.

```diff
diff --git a/src/vm/schema.c b/src/vm/schema.c
index f6a8ad5d..f93ba437 100644
--- a/src/vm/schema.c
+++ b/src/vm/schema.c
@@ -2055,6 +2055,10 @@ VMSchemaStatus vm_schema_call_resolve(VMSchemaCall *call, uint32_t expression,
                              call->types, call->generic_count, out);
 }

+static VMSchemaStatus resolve_environment(VMSchemaOwner *owner, uint32_t expression,
+    uint32_t binder, VMSchemaHandle *const *arguments, size_t count,
+    VMSchemaHandle **out, bool validated_environment);
+
 VMSchemaStatus vm_schema_call_create(VMSchemaOwner *owner, uint32_t function,
     VMSchemaHandle *const *arguments, size_t count, VMSchemaCall **out)
 {
@@ -2100,13 +2104,16 @@ VMSchemaStatus vm_schema_call_create(VMSchemaOwner *owner, uint32_t function,
         if (!vm_schema_handle_retain(arguments[i])) { status = SCHEMA_LIMIT; goto failed; }
         call->types[i] = arguments[i];
     }
+    /* The complete generic prefix is validated and retained. Thread confinement
+     * and callback-free resolution keep its owner/binder invariant stable. */
     for (size_t i = 0; i < contract->parameter_count; i++) {
         uint32_t expression = owner->functions.parameters[contract->parameter_start + i];
-        status = vm_schema_call_resolve(call, expression, &call->types[count + i]);
+        status = resolve_environment(owner, expression, contract->binder, call->types, count,
+                                     &call->types[count + i], true);
         if (status != SCHEMA_OK) goto failed;
     }
-    status = vm_schema_call_resolve(call, contract->result,
-                                    &call->types[count + contract->parameter_count]);
+    status = resolve_environment(owner, contract->result, contract->binder, call->types, count,
+                                 &call->types[count + contract->parameter_count], true);
     if (status != SCHEMA_OK) goto failed;
     /* Publish only complete environments. Shared compound handles still pass
      * every value check; identity comparisons can consume less bounded work. */
@@ -2224,9 +2231,9 @@ VMSchemaStatus vm_schema_http_response_type(VMSchemaOwner *owner, VMSchemaHandle
     return new_handle(owner, SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, NULL, 0, NULL, out);
 }

-VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
-                                 VMSchemaHandle *const *arguments, size_t count,
-                                 VMSchemaHandle **out)
+static VMSchemaStatus resolve_environment(VMSchemaOwner *owner, uint32_t expression,
+    uint32_t binder, VMSchemaHandle *const *arguments, size_t count,
+    VMSchemaHandle **out, bool validated_environment)
 {
     if (!out) {
         return SCHEMA_INVALID;
@@ -2238,16 +2245,18 @@ VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint
     if (owner->budget->closed) {
         return SCHEMA_CLOSED;
     }
-    if (binder == VM_SCHEMA_CLOSED) {
-        if (count) {
+    if (!validated_environment) {
+        if (binder == VM_SCHEMA_CLOSED) {
+            if (count) {
+                return SCHEMA_INVALID;
+            }
+        } else if (binder >= owner->tables.binder_count || count != owner->tables.binders[binder]) {
             return SCHEMA_INVALID;
         }
-    } else if (binder >= owner->tables.binder_count || count != owner->tables.binders[binder]) {
-        return SCHEMA_INVALID;
-    }
-    for (size_t i = 0; i < count; i++) {
-        if (!arguments[i] || arguments[i]->owner != owner) {
-            return SCHEMA_INVALID;
+        for (size_t i = 0; i < count; i++) {
+            if (!arguments[i] || arguments[i]->owner != owner) {
+                return SCHEMA_INVALID;
+            }
         }
     }
     const VMSchemaType *root = &owner->tables.types[expression];
@@ -2318,6 +2327,12 @@ VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint
     return status;
 }

+VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
+    VMSchemaHandle *const *arguments, size_t count, VMSchemaHandle **out)
+{
+    return resolve_environment(owner, expression, binder, arguments, count, out, false);
+}
+
 VMSchemaOwner *vm_schema_handle_owner(const VMSchemaHandle *handle)
 {
     return handle ? handle->owner : NULL;
```

### Next investigation: terminal equality

Status: design investigation only. No equality implementation or benchmark has been run. The rejected call-environment validation experiment is separate.

#### Evidence

`src/vm/value.c`, `value_equal` (line 577 in the inspected checkout), declares 32 inline `EqualityFrame` entries before its comparison loop. Each frame contains two pointers and two `size_t` fields: 32 bytes on this LP64 build, or 1,024 bytes for the array. The loop handles terminal comparisons as well as ordered structural traversal.

Inspected binary: `build/performance-remediation/call-validation-vm`.

SHA-256: `93c34535d4b181f0325a3aea05fd60845ddb0fc0cbdfe206c3d6a59cf81f8951`.

Exact read-only disassembly command, run from the core checkout:

```sh
otool -tvV build/performance-remediation/call-validation-vm | sed -n '/^_value_equal:/,/^_copy_text:/p' | head -65
```

The entry at `0x1000378a0` begins with `stp x28, x27, [sp, #-0x60]!`, saves further registers, and executes `sub sp, sp, #0x410` at `0x1000378bc`. It loads and stores the stack canary before the first endpoint check at `0x1000378d0`; pointer identity is tested at `0x100037908`. Total stack reservation is therefore `0x470`, or 1,136 bytes, before these early decisions. This proves eager setup in this binary, not its elapsed-time cost.

The preceding diagnostic profile, `/tmp/panack-direct-index-profile/sample.txt`, sampled the direct-call-index VM, not this call-validation candidate. Its 1,665 main-thread stacks include 109 collapsed top-of-stack samples in `value_equal`. One branch under `binary_value_classified` contains 96 self samples and a separate 63-sample named-comparison branch leading to `strcmp`; only four samples there lead to `memcmp`. These counts overlap the call graph and must not be added as independent totals. They motivate investigation but do not establish the frequency of terminal roots or predict a speedup.

#### Bounded proposal

Keep the public endpoint-containment check first. A private pair classifier could perform the existing identity, kind, scalar, byte and structural-header decisions. Terminal roots, including equal empty named/sequence values, could return before entering a private iterative walker. Nonempty structures would use the same traversal and allocation policy. No schema cache, value layout, equality policy or bytecode change is proposed.

Inspect candidate disassembly before claiming that terminal calls avoid the large frame: compiler inlining may recreate eager setup. Structural comparisons may also incur additional helper or classification overhead. Any later benchmark must measure the complete candidate against the retained baseline.

#### Preservation requirements

- Endpoint containment must reject before pointer identity or kind mismatch, including self-comparison. Existing propagated root flags remain the admission check; do not add nested endpoint checks as part of this refactor.
- Preserve nested pointer-identity shortcuts, exact kind matching and existing bigint, rational, decimal and byte comparison helpers. Do not introduce numeric coercion, normalisation or different negative-zero behaviour.
- Preserve named `strcmp` before count comparison, existing closure/record/variant comparison rules, and ordered array/map/set traversal. Do not add comparisons of schema metadata, record field names or closure metadata.
- Count the nonempty root as the first walker frame, with `next = 1`, before descending into its first child. Preserve capacity 32, growth to 64 and 128, overflow checks, allocation/copy/free order, early mismatch and error returns, and cleanup after every failure. Avoid recursion through public `value_equal`.
- Retain borrowed-value ownership and existing identity semantics for resources. Do not broaden the native null-input contract incidentally.

#### Proposed verification

Use differential assertions against the retained implementation, then normal and sanitizer checks. Cover endpoint self/nested/mismatched comparisons; scalar identity and kind mismatch; exact numeric representations and negative zero; byte lengths/content; empty and nonempty named/sequence values; ordered structural equality and mismatch; shared nested subgraphs; and deepest-leaf mismatches.

For independently constructed chains with 31, 32, 33, 64 and 65 nonempty structural levels, assert the exact allocation schedule and error cleanup. Include mismatches before growth, at a growth boundary and after growth. Retain the existing deep-value and allocation-failure suites; no new nesting limit should be introduced.


### Differential baseline reproduction

Working directory: the core checkout.
Baseline revision: a9f45d539d49bf7cffffebafe72b10c02c8e6a19. Branch: feature/typed-worker-transport.
Baseline schema source is exactly `git show a9f45d539d49bf7cffffebafe72b10c02c8e6a19:src/vm/schema.c`.
Candidate product/test changes are src/vm/schema.c and the two native test sources listed below; documentation does not enter these binaries.
No benchmark was run. No tracked sources or primary build outputs were replaced for the baseline comparison.

#### Toolchain

```
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin25.5.0
Thread model: posix
InstalledDir: /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin
```

#### Candidate checks

All commands exited 0, sequentially:

```sh
make -j4 native-module-build native-fault-build
build/vm/test_modules schemas
build/fault/test_faults schemas
make -j4 BUILD_DIR=build/sanitize CFLAGS='-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined' LDFLAGS='-fsanitize=address,undefined' native-module-build native-fault-build
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/vm/test_modules schemas
UBSAN_OPTIONS=halt_on_error=1 ASAN_OPTIONS=halt_on_error=1 build/sanitize/fault/test_faults schemas
```

Both normal and sanitizer executions printed `native schema contracts: ok` and `schema allocation failures: ok`, with no sanitizer diagnostics.
Build logs: /tmp/panack-call-validation-build.log and /tmp/panack-call-validation-sanitize-build.log.

#### Baseline object compilation and link generation

```sh
git show a9f45d539d49bf7cffffebafe72b10c02c8e6a19:src/vm/schema.c > /tmp/panack-call-validation-baseline-schema.c
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -c /tmp/panack-call-validation-baseline-schema.c -o /tmp/panack-call-validation-baseline-schema.o
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h -c /tmp/panack-call-validation-baseline-schema.c -o /tmp/panack-call-validation-baseline-fault-schema.o
make -n -W tests/unit/vm/schema.c native-module-build | sed 's|build/vm/schema.o|/tmp/panack-call-validation-baseline-schema.o|g; s|build/vm/test_modules|/tmp/panack-call-validation-baseline-modules|g' > /tmp/panack-call-validation-baseline-module-link.sh
make -n -W tests/unit/vm/native_faults.c native-fault-build | sed 's|build/fault/schema.o|/tmp/panack-call-validation-baseline-fault-schema.o|g; s|build/fault/test_faults|/tmp/panack-call-validation-baseline-faults|g' > /tmp/panack-call-validation-baseline-fault-link.sh
sh /tmp/panack-call-validation-baseline-module-link.sh
sh /tmp/panack-call-validation-baseline-fault-link.sh
/tmp/panack-call-validation-baseline-modules schemas
/tmp/panack-call-validation-baseline-faults schemas
```

Each generated link script contained exactly one command and was inspected before execution. The actual captured commands follow. They compile current test sources, including the new regressions, and link current other VM objects with only schema.o replaced by the baseline object. This is an isolated resolver differential, not a clean full-baseline build. No ABI or layout changes occur in this candidate. Baseline links and both tests exited 0, printing `native schema contracts: ok` and `schema allocation failures: ok`. Link log: /tmp/panack-call-validation-baseline-link.log.

#### Exact captured link commands

```sh
sh tests/profile_command.sh "native-build//tmp/panack-call-validation-baseline-modules" cc -I/opt/homebrew/opt/openssl@3/include  -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm  tests/unit/vm/native_modules.c tests/unit/vm/schema.c tests/unit/vm/schema_variants.c tests/unit/vm/decimal_format.c tests/unit/vm/value_depth.c tests/unit/vm/resumable.c tests/unit/vm/coverage.c tests/unit/vm/coverage_session.c tests/unit/vm/tasks.c tests/unit/vm/worker_execution.c tests/unit/vm/worker_service.c tests/unit/vm/worker_callable.c tests/unit/vm/worker_source.c tests/unit/vm/async.c tests/unit/vm/tcp.c tests/unit/vm/http.c tests/unit/vm/http_state.c tests/unit/vm/root_read.c tests/unit/vm/console_read.c tests/unit/vm/console_write.c tests/unit/vm/process_async.c tests/unit/vm/tcp_server.c tests/unit/vm/state.c build/vm/bigint.o build/vm/buffer.o build/vm/builtins.o build/vm/builtins_collections.o build/vm/builtins_http_state.o build/vm/builtins_numeric.o build/vm/builtins_text.o build/vm/builtins_vm.o build/vm/console_read.o build/vm/console_write.o build/vm/coverage.o build/vm/coverage_session.o build/vm/decode.o build/vm/digest.o build/vm/execute.o build/vm/filesystem_stage.o build/vm/gzip_stream.o build/vm/host.o build/vm/host_capabilities.o build/vm/host_types.o build/vm/http_runtime.o build/vm/http_state.o build/vm/http_transport.o build/vm/numeric.o build/vm/process_async.o build/vm/program.o build/vm/render.o build/vm/root_read.o /tmp/panack-call-validation-baseline-schema.o build/vm/snapshot.o build/vm/state.o build/vm/tasks.o build/vm/tcp.o build/vm/tcp_server.o build/vm/typed_native.o build/vm/utf8.o build/vm/value.o build/vm/verify.o build/vm/worker_group.o build/vm/worker_queue.o build/vm/worker_service.o build/vm/worker_wait.o -o /tmp/panack-call-validation-baseline-modules -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
sh tests/profile_command.sh "native-build//tmp/panack-call-validation-baseline-faults" cc -I/opt/homebrew/opt/openssl@3/include  -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h  tests/unit/vm/native_faults.c tests/unit/vm/root_read_faults.c tests/unit/vm/console_read_faults.c tests/unit/vm/console_write_faults.c tests/unit/vm/process_async.c build/fault/bigint.o build/fault/buffer.o build/fault/builtins.o build/fault/builtins_collections.o build/fault/builtins_http_state.o build/fault/builtins_numeric.o build/fault/builtins_text.o build/fault/builtins_vm.o build/fault/console_read.o build/fault/console_write.o build/fault/coverage.o build/fault/coverage_session.o build/fault/decode.o build/fault/digest.o build/fault/execute.o build/fault/filesystem_stage.o build/fault/gzip_stream.o build/fault/host.o build/fault/host_capabilities.o build/fault/host_types.o build/fault/http_runtime.o build/fault/http_state.o build/fault/http_transport.o build/fault/numeric.o build/fault/process_async.o build/fault/program.o build/fault/render.o build/fault/root_read.o /tmp/panack-call-validation-baseline-fault-schema.o build/fault/snapshot.o build/fault/state.o build/fault/tasks.o build/fault/tcp.o build/fault/tcp_server.o build/fault/typed_native.o build/fault/utf8.o build/fault/value.o build/fault/verify.o build/fault/worker_group.o build/fault/worker_queue.o build/fault/worker_service.o build/fault/worker_wait.o build/fault/injection.o -o /tmp/panack-call-validation-baseline-faults -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
```

#### SHA-256 provenance

Hashes captured immediately after the successful comparison, before broader checks. Other linked VM objects and all directly compiled test sources are included.

```
08ad10bc76392233eb820ccb7ebed7af5d855f9aa1868863d2bf965c76e80aaf  src/vm/schema.c
63993113b7ada066b818a0160914f82fc72d3e52a008c271bf0d04cc5874fee6  /tmp/panack-call-validation-baseline-schema.c
a363b7f83353d1ad5cc2cd44445a45ab0c0aba17bc1e473bbbc5865166600713  /tmp/panack-call-validation-baseline-schema.o
d32d589e468fbe0d638b472af3a350399f929252f777007f2865ca5251d23961  /tmp/panack-call-validation-baseline-fault-schema.o
92707a568460d3dc86184842f645b27005d3587f29f970bacbe68f811ee78173  /tmp/panack-call-validation-baseline-modules
8145bb24e0f221cf9e95b35fe310d8289be555072c2ed36cd74dd495d7a2cbb3  /tmp/panack-call-validation-baseline-faults
817181d20bb926e38877bee7d75beb866d96da7f710676b5efb90aa824f269ac  build/vm/test_modules
697f36d9f6ba535817c08649bff96b45bd44348fd424b86f92e546c75f332a4c  build/fault/test_faults
5fab1deadc5a6bdf1a07188623eadff39773046bd47319b541bf3dd92ad7900f  build/sanitize/vm/test_modules
5423e113b6bad411b71c5e2cdde289a6c35dcd30f21c7fa4cb9af4664570cf65  build/sanitize/fault/test_faults
c31914f99e933272f19bb9e02b025d6796856d0f77a2e600127136491dbabfe7  tests/unit/vm/native_modules.c
4076417027b4c6b3211226cbe2d4b4c17e3a538acc7fb27dbe6ff0b62b0b9fab  tests/unit/vm/schema.c
44233c3595528dd3cf5ae85c01876e1a5603a7ec827f295e6c5ce81826f254bc  tests/unit/vm/schema_variants.c
b7d0606ae61964e7f0108a2f5103c29f74e85c1beb85150c7eb07c16c62c7e4c  tests/unit/vm/decimal_format.c
8052a949031eb5c8edb2f0a095bae0380e030b1f36a7f32c530689351e612ff3  tests/unit/vm/value_depth.c
3a854c5386d178661b8ca7a4696c6416d2055c242f1cedab2ebfadf190503fab  tests/unit/vm/resumable.c
284fce4da29b9e5eda84205c8d2c8a3aceb735eaa08ff557416ceb48a5a6b4d0  tests/unit/vm/coverage.c
890078abf15b7ee3b5501bdebf24cb0b7683600afa01c94d549bcbf9bb5a83d3  tests/unit/vm/coverage_session.c
5cf9172cc74152a7d58894b413fef51aa46e05a06cc445f2d2bc2e8ec3f6a8d7  tests/unit/vm/tasks.c
ce1f81358b164aa8998bb33b9942b7d7c2ce9a970247cc721f16078793e0d986  tests/unit/vm/worker_execution.c
18e9d093c75bed54088e50f11d1a51796ca2a74d0f5c8682bb9551a2737fc3c0  tests/unit/vm/worker_service.c
8f63d2ca698b125c009d2cdf529b582ec225a2bda4fa1b35c22e99b1e04efb88  tests/unit/vm/worker_callable.c
db2ebf7358559b8318a74fec67f7520ada7f586bec99d8963a75cbf457c46ea8  tests/unit/vm/worker_source.c
7e5dab0f27958c0b1803bf61b39512371870219f4a42fffd05f5c773f6a2482f  tests/unit/vm/async.c
c8a0001bdb19d586dcc58a44136030f6704d42f22372e88eb17a7ec921a0ba43  tests/unit/vm/tcp.c
102427a09a55255d8890772c36c1151070fea3e0ae877189c7e73110512bdc60  tests/unit/vm/http.c
a5ab589b76b9280c7b553fb3a68796f914c7a0e444fdc41f778b2b3c96a90e17  tests/unit/vm/http_state.c
1791f8f628141442aef8adeed639250595663a2470751c95cdc23c804d24d166  tests/unit/vm/root_read.c
a4dc00c53bb4f43b2309b3600dd2af2680e4080384547f1072ace5a83185c5a1  tests/unit/vm/console_read.c
a5f6936fae6fbd3fbe7b5576b35d22c3076015e149d335b15dfb4d7ec34b56d8  tests/unit/vm/console_write.c
f17ecbecef2b34573675bfafbff6c4be7386b1b5adcec8bb72696d322c9524a3  tests/unit/vm/process_async.c
a3e2fe118111b1f22d8620bd567adeaaccd8527e980ecba69438af0d6a72d1d3  tests/unit/vm/tcp_server.c
455fbc7982f2e04c8d093da14ecea69c386d559880c26dbb68b94f8c37c817d3  tests/unit/vm/state.c
fe80dfb8cce279771035b8a356e49ba1f14dd4cc36d679b0238df2307c29cd43  tests/unit/vm/native_faults.c
aa4598104c166ae7b3890112300ce59dcc92229af805d9c60abd347d69a457b9  tests/unit/vm/root_read_faults.c
f4032d2ae0c634a84ea60d478d40bc9a0c93cc30e41070cd60e94f6eedde6aab  tests/unit/vm/console_read_faults.c
4e26651b51c084a6b965cc9105891001952c237633045dc6499e4733d7141dd5  tests/unit/vm/console_write_faults.c
9f705aee3ec90d8a3e7d2c3312383144545defa4102d54d69dd5a1beaa638bdb  build/vm/bigint.o
5d1d31817c0fc8015ecfa061615d46493f935029251edf4be5a0ac351dc13c93  build/vm/buffer.o
b46f03de1f3323a0578f0aa01a33bc8cb71b8c4a44614b2c869fb1e8676fc2ce  build/vm/builtins.o
4c8369fd0c000d3fe28b69481843ff7649f4853dc7946f3f4292d26a06ad51e6  build/vm/builtins_collections.o
b8675cbb65a6d5759d7c52538e899ba62090d236b0c8cd1e8487e467316f90b4  build/vm/builtins_http_state.o
d6ccc6c12c2a499224a59d9db398457336901991dd04f3d76703d4c43a0a3362  build/vm/builtins_numeric.o
a5bd110f18cf006c22ce1dcc04cc0daddafac3bf751e523e8b646a308dcad555  build/vm/builtins_text.o
8b7ef94d540965e39a0289c563930f054301848a7da0fc05132d2f8c801975e2  build/vm/builtins_vm.o
565fa3d21759fde8c7f62ae9d0787f6112fb0be07b09e2e12801f2262fd75946  build/vm/console_read.o
5a8fe39715d2987ec0947e44c898dcfe7eb06af6bf17c9866bfdfe25d41c3a67  build/vm/console_write.o
862610fa59394029466c1ce38c56a6510bde82f8fc576edffb40e9161cb648a6  build/vm/coverage.o
0dc9da621ecebd1340b23dc73cf63bb38c435daba4ddeadb89e484e3066f0c0f  build/vm/coverage_session.o
ff3311f1ed6d4e18aac1c098a74134936a66cff68380376b32ba3a4a6ceba424  build/vm/decode.o
e78f2d51d3c45f21778b4653c75cefa83f2ad69ad7f509a7fbbf41055ae23f7f  build/vm/digest.o
8cd53dd98bd205a3ac5b8f12a7e0880f041a82a289dbb417596f46e792b0f030  build/vm/execute.o
b590181be57a26d6c4c8757b820ee07c4a314f9e4411378fd9a6fbfff8bd6978  build/vm/filesystem_stage.o
7ac42f6c50430f69a41ff3d22aa23baf54777ef7fa7e79d010618610d972ec4b  build/vm/gzip_stream.o
dab116c177587488317eb99d76f6f503b582dba1f44f46c9ee396e161a94ba88  build/vm/host.o
ec0c5bddcf9697df43064838b81818f86b860bf7793fe7b6870d60d2bb90d41e  build/vm/host_capabilities.o
e5f5aa0f0f8e90ba6c73fdb74609889d476f941993d1205e3d4873adca2ae54c  build/vm/host_types.o
93b6ff4553889ca89d8d6855c6ce9e9a3e459420bd3209cda775f283c8f63096  build/vm/http_runtime.o
4ca122cbfb898a514a3c86572eba4d861135852b5ff938ecf4fc6e61bdcf839a  build/vm/http_state.o
8f6048d0b022a0516303f50aead3044ae363db6b1ce34ade001bd8310dd97287  build/vm/http_transport.o
d017ad425231efb143fe638576f68ea3f3fcc1fb3c3478144c19abe1061bed24  build/vm/numeric.o
f2e17f4508edb560581f4bf33977622fe53d6e32206364adf2d1beebd342e0ef  build/vm/process_async.o
b5dc3f39b653cf18d220ada4e78f3512f497b73c5d2a57a11202b0d18125497a  build/vm/program.o
325448e46dddd5d6d3ce32604202627a5ebadf03c841c1bd5d42ca64122b51fd  build/vm/render.o
30dbb9814899aa4995c7458c4c911bf53524c6b1a0547cfdf15c740d3a61cf14  build/vm/root_read.o
ee48d0409bc9d493f05ae8a79d864071f51bdf872e074e85c9e68df1d3a8be8a  build/vm/snapshot.o
fa7c3d8b2130b28d803829012cdde50b8c3b6a19c24f04ac385e225b0f7eae12  build/vm/state.o
05546c7e58b58905e4a4555b68af61b2068754f5396a4618ec20b4ff6e5b7bab  build/vm/tasks.o
14c525231628ba9be83f9f8c7ccf702d672041641415d62f5f741c9e8650754c  build/vm/tcp.o
86416bae5fda7b9825111923e6965be3c94cd71115ead9aba28e8dfb85d05142  build/vm/tcp_server.o
78e033a8be51de608cece96308220ad7dedd549f449138a12fcfdac47b3f7dba  build/vm/typed_native.o
f7c7cfb3154c098a6a304a44f1c0fcf55974dcc04935dc15a120448dec4985d6  build/vm/utf8.o
b7cc0b3b1c3cceec727692c715b604b34729e8949b5b54b7e908e0cdc60f06b5  build/vm/value.o
2d80b63b95d4ed109597f613304ee136b4dfd40a53d98cfb4fa8d5c020943d82  build/vm/verify.o
7dd9dbfb247050c97118d61252f022606e5ff9457c6ee0fb1c6beb2ddddf26a3  build/vm/worker_group.o
ca64852eac7b740e9e083b5eae9be0d2e02f4211b9ecb1c7652150c3e569d0cd  build/vm/worker_queue.o
9ea6dcdcd2d87895a39539284da5e2b7da19c1b8c475df1e52f9689da53e002f  build/vm/worker_service.o
96c41cc7008cb8210b5d0f71a3be6ce2c47e97b34a2f6f069fd177adf5d4615b  build/vm/worker_wait.o
b9135f521c2255e4e072dc157659b2b4ac66d14a60fc459484ecf4ad086c5a4d  build/fault/bigint.o
f137587cab089745883494e923d33a6049f0e0293751f0a4b77b688e0878c6e5  build/fault/buffer.o
6e13ababc6b4d5a51ac8c611752329348029bda43f1fd370b238eca4672a8d40  build/fault/builtins.o
fa2faae2b049dfefc39071143bf565b9a46f579452a40168ba6c2f388ffdf5a0  build/fault/builtins_collections.o
2c0fa0f5c09cec23ef1c617a38b9b5d898abfa047d95a49d4ec44d63e187e410  build/fault/builtins_http_state.o
689690d54f6dde4f969dc90573e7d6dbbf41fc2de6bd1dc0f0f29729386cc830  build/fault/builtins_numeric.o
d8abe57a502bbbdb3ade494c6ea5193e4664e0a79d3a906f5d37ebf917d0298b  build/fault/builtins_text.o
1feeaa21a2499ce7ebbb7ca0fae1fe25e9ed29ae0fd3ab918c0f958e0d59858d  build/fault/builtins_vm.o
6644beb1f5a3ca765a6b89dc0a7da81898eb3fbc56a007aaad5e3210b95307b4  build/fault/console_read.o
979435b5f4b97feb9cc89317c38aee7563f7cf191cfc80158e95151183cba277  build/fault/console_write.o
2fdac10ffc21f09013787266fdccad0745e3f7b4f82ed7f79db24a96082d0ea5  build/fault/coverage.o
7be3d2468fe5b76cfe4570a039c465294a1e63f02d1de31dbd9eed1337233b59  build/fault/coverage_session.o
2fdcf3f0594dea5febe4f0685a2d8405405bcd11008a9a39116396635491b2a3  build/fault/decode.o
13220fbd98150330a169591eba7e7a6f407186a2f01f3b23c63edff9d568faa9  build/fault/digest.o
b7b31fc43e2d68c284cefb6aa2488b07a4c1dc78abf94312fce1ceb9b9c9d93b  build/fault/execute.o
7ba5651388d7f58f56a1a83ad2ce9d9251dd056a6f108f452dabf65e7ec07b1a  build/fault/filesystem_stage.o
90b7bc399fd7d8991eef194184ea29d0630935e5dd34f6446e9771a968e2a574  build/fault/gzip_stream.o
5435f3992b5a8ab2fcf5d91330bb0ba20aea1b33ad3a0c27a8a9a9b4e0e2ee83  build/fault/host.o
6628cca96b62058b2238ea73229c029f147248fb7db0ecfe6b6ffd53ada0ce78  build/fault/host_capabilities.o
551e7c811859f152d940ce0795c7967000ee7b1212a539540b305b2871c43a4e  build/fault/host_types.o
5d53df149d96ebfa9143c99c62b993004d5d7aef51f8f8157f59d025bea48e51  build/fault/http_runtime.o
909e879255673c9ffdaf760511ed2d6e1dc1a6aa824021ed0a9d4ef04c0e168b  build/fault/http_state.o
e606f49b5cf46af232c4f885d9fddd8503bbdff1447dcffb9bf99fb8c62f8299  build/fault/http_transport.o
d017ad425231efb143fe638576f68ea3f3fcc1fb3c3478144c19abe1061bed24  build/fault/numeric.o
e21cb90012b3d75ae8fcb21c09fe544106d6cc65c879f52a6905d89e7f6c503a  build/fault/process_async.o
afb5e07be5362500064c14a383f69f1dc98e8b775b2d4c9e243fb849542b4b35  build/fault/program.o
7e70dff7212f5b7ed890a0c34252212e32ca0578939687095bdf2e42cd9ea8e5  build/fault/render.o
31a1f0791821011938711d2b5bd49828474b9a7271fbc9d1b002d8cd2a5163ff  build/fault/root_read.o
b6ad3fb0cb458b3aea5178fc5c7e5fd5fd65ab9effc332bab326005eeb5a1416  build/fault/snapshot.o
fa7c3d8b2130b28d803829012cdde50b8c3b6a19c24f04ac385e225b0f7eae12  build/fault/state.o
1dee35cffb857198409987cebf4fbfaaef112c9c3e2b7c3f24895d267d4667ca  build/fault/tasks.o
d734d3de5c4477af7341168487b9b1abb589d0acad2e2c6a31c0ed3c3ad9ce36  build/fault/tcp.o
30301cb067a347e1c894784ffff7160e24aa47a86fef3fa294592840889dd99a  build/fault/tcp_server.o
6c772c702a274560ed459bcf9edd83eb46901a65ad8eba0480c5beee2094645d  build/fault/typed_native.o
f7c7cfb3154c098a6a304a44f1c0fcf55974dcc04935dc15a120448dec4985d6  build/fault/utf8.o
051c5f4780728ba6ca78e2d911053e0c5fb67d4f87c77a3f462cfcecdc1b8240  build/fault/value.o
f1a903b1ca67943b370abb83320a2f76c436b7d2b933b4e336df254b469623aa  build/fault/verify.o
09d067a1a0828efe9f8b3269d7e3f6eff0ef88e78e443b69f20dc8e513dec5d0  build/fault/worker_group.o
3aa6d1f98d487c98bc43271b4981323ef7fc55a90ac8825843a9571d7189a4c0  build/fault/worker_queue.o
1ae5babc185114a83c5b8596eb573ef7084ad6986fe98cc8a90964aa9f146d5a  build/fault/worker_service.o
efb91f4f951ef27467a705f2be7cdf1ace2a9949c723edeb29323e32712d7094  build/fault/worker_wait.o
8ddd5186419b5a12bfa16db6bd7f46552bcb707005d36141f10bfd26c8dbe72d  build/fault/injection.o
```


### Exact timing runner and complete observations

Run from the core checkout with pinned binaries/artifacts present. The output
directory must not exist. Local raw timing logs and report.json remain under
/tmp/panack-call-validation-pairs. Runner SHA-256:
`83282c7800562ac88d3238a244a76b7456732263d5da4a26d94bc937e05e53ff`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-call-validation-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/direct-call-index-vm'),after=path.resolve('build/performance-remediation/call-validation-vm');
assert.equal(hash(before),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');
assert.equal(hash(after),"93c34535d4b181f0325a3aea05fd60845ddb0fc0cbdfe206c3d6a59cf81f8951");
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=0;round<=4;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2?['before9','after9','before10','after10']:['after10','before10','after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,warmup:round===0,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"0-after10-retention","warmup":true,"round":0,"variant":"after10","workload":"retention","wall":2.15,"user":1.96,"sys":0.01,"rss":65634304,"instructions":54706424369,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-before10-retention","warmup":true,"round":0,"variant":"before10","workload":"retention","wall":2.04,"user":2.02,"sys":0.01,"rss":65748992,"instructions":54640206754,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-after9-retention","warmup":true,"round":0,"variant":"after9","workload":"retention","wall":1.67,"user":1.65,"sys":0.01,"rss":65568768,"instructions":42722536027,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-before9-retention","warmup":true,"round":0,"variant":"before9","workload":"retention","wall":1.62,"user":1.61,"sys":0.01,"rss":65650688,"instructions":42873510420,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-after10-arrays","warmup":true,"round":0,"variant":"after10","workload":"arrays","wall":0.89,"user":0.88,"sys":0,"rss":27279360,"instructions":23906677794,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-before10-arrays","warmup":true,"round":0,"variant":"before10","workload":"arrays","wall":0.81,"user":0.8,"sys":0,"rss":27181056,"instructions":23862581887,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-after9-arrays","warmup":true,"round":0,"variant":"after9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27230208,"instructions":19303079321,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-before9-arrays","warmup":true,"round":0,"variant":"before9","workload":"arrays","wall":0.67,"user":0.67,"sys":0,"rss":27131904,"instructions":19274347829,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-after10-compiler","warmup":true,"round":0,"variant":"after10","workload":"compiler","wall":22.1,"user":21.87,"sys":0.13,"rss":550453248,"instructions":513214449647,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-before10-compiler","warmup":true,"round":0,"variant":"before10","workload":"compiler","wall":22.04,"user":21.83,"sys":0.14,"rss":553254912,"instructions":512987960882,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-after9-compiler","warmup":true,"round":0,"variant":"after9","workload":"compiler","wall":19.47,"user":19.23,"sys":0.14,"rss":560463872,"instructions":446132038268,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"0-before9-compiler","warmup":true,"round":0,"variant":"before9","workload":"compiler","wall":18.96,"user":18.75,"sys":0.13,"rss":555270144,"instructions":445962747160,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before9-retention","warmup":false,"round":1,"variant":"before9","workload":"retention","wall":1.68,"user":1.66,"sys":0.01,"rss":65716224,"instructions":42688304769,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-retention","warmup":false,"round":1,"variant":"after9","workload":"retention","wall":1.67,"user":1.65,"sys":0.01,"rss":65552384,"instructions":42530072924,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before10-retention","warmup":false,"round":1,"variant":"before10","workload":"retention","wall":2,"user":1.98,"sys":0.01,"rss":65667072,"instructions":54794185414,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-after10-retention","warmup":false,"round":1,"variant":"after10","workload":"retention","wall":2.02,"user":2,"sys":0.01,"rss":65617920,"instructions":54592709285,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-before9-arrays","warmup":false,"round":1,"variant":"before9","workload":"arrays","wall":0.66,"user":0.66,"sys":0,"rss":27181056,"instructions":19277099768,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-arrays","warmup":false,"round":1,"variant":"after9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":27344896,"instructions":19281155475,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before10-arrays","warmup":false,"round":1,"variant":"before10","workload":"arrays","wall":0.83,"user":0.82,"sys":0,"rss":27230208,"instructions":23866319266,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-after10-arrays","warmup":false,"round":1,"variant":"after10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":27148288,"instructions":23900400622,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-before9-compiler","warmup":false,"round":1,"variant":"before9","workload":"compiler","wall":18.95,"user":18.79,"sys":0.11,"rss":554975232,"instructions":446012257997,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","warmup":false,"round":1,"variant":"after9","workload":"compiler","wall":19.16,"user":18.94,"sys":0.13,"rss":554975232,"instructions":446045573987,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before10-compiler","warmup":false,"round":1,"variant":"before10","workload":"compiler","wall":22.1,"user":21.89,"sys":0.11,"rss":549224448,"instructions":512985478052,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"1-after10-compiler","warmup":false,"round":1,"variant":"after10","workload":"compiler","wall":22.63,"user":22.49,"sys":0.11,"rss":549404672,"instructions":513513083989,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after10-retention","warmup":false,"round":2,"variant":"after10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65650688,"instructions":54510333395,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-before10-retention","warmup":false,"round":2,"variant":"before10","workload":"retention","wall":2.03,"user":2.02,"sys":0.01,"rss":65699840,"instructions":54767206285,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-after9-retention","warmup":false,"round":2,"variant":"after9","workload":"retention","wall":1.71,"user":1.69,"sys":0.01,"rss":65568768,"instructions":42708459438,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-retention","warmup":false,"round":2,"variant":"before9","workload":"retention","wall":1.68,"user":1.66,"sys":0.01,"rss":65634304,"instructions":42668843906,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after10-arrays","warmup":false,"round":2,"variant":"after10","workload":"arrays","wall":0.87,"user":0.86,"sys":0,"rss":27181056,"instructions":23898512025,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-before10-arrays","warmup":false,"round":2,"variant":"before10","workload":"arrays","wall":0.85,"user":0.84,"sys":0,"rss":27213824,"instructions":23863086471,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-after9-arrays","warmup":false,"round":2,"variant":"after9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":31375360,"instructions":19291374070,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-arrays","warmup":false,"round":2,"variant":"before9","workload":"arrays","wall":0.72,"user":0.7,"sys":0,"rss":33488896,"instructions":19304566636,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after10-compiler","warmup":false,"round":2,"variant":"after10","workload":"compiler","wall":22.33,"user":22.15,"sys":0.11,"rss":549666816,"instructions":513545436238,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-before10-compiler","warmup":false,"round":2,"variant":"before10","workload":"compiler","wall":22.19,"user":22.02,"sys":0.13,"rss":544194560,"instructions":512956736515,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after9-compiler","warmup":false,"round":2,"variant":"after9","workload":"compiler","wall":19.33,"user":19.11,"sys":0.14,"rss":553697280,"instructions":446078672992,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","warmup":false,"round":2,"variant":"before9","workload":"compiler","wall":18.95,"user":18.75,"sys":0.11,"rss":553615360,"instructions":445814783094,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-retention","warmup":false,"round":3,"variant":"before9","workload":"retention","wall":1.65,"user":1.64,"sys":0.01,"rss":65617920,"instructions":42670698957,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-retention","warmup":false,"round":3,"variant":"after9","workload":"retention","wall":1.69,"user":1.67,"sys":0.01,"rss":65601536,"instructions":42603043921,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before10-retention","warmup":false,"round":3,"variant":"before10","workload":"retention","wall":2.02,"user":2,"sys":0.01,"rss":65732608,"instructions":54394388001,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-after10-retention","warmup":false,"round":3,"variant":"after10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65650688,"instructions":54710466575,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-before9-arrays","warmup":false,"round":3,"variant":"before9","workload":"arrays","wall":0.66,"user":0.65,"sys":0,"rss":27312128,"instructions":19277848619,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-arrays","warmup":false,"round":3,"variant":"after9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":29638656,"instructions":19278049013,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before10-arrays","warmup":false,"round":3,"variant":"before10","workload":"arrays","wall":0.8,"user":0.79,"sys":0,"rss":27344896,"instructions":23857808231,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-after10-arrays","warmup":false,"round":3,"variant":"after10","workload":"arrays","wall":0.88,"user":0.88,"sys":0,"rss":27262976,"instructions":23899237500,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-before9-compiler","warmup":false,"round":3,"variant":"before9","workload":"compiler","wall":19.06,"user":18.87,"sys":0.14,"rss":553779200,"instructions":445886439950,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","warmup":false,"round":3,"variant":"after9","workload":"compiler","wall":19.18,"user":18.95,"sys":0.14,"rss":554762240,"instructions":446051283900,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before10-compiler","warmup":false,"round":3,"variant":"before10","workload":"compiler","wall":22.27,"user":22.06,"sys":0.11,"rss":552960000,"instructions":512891633737,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"3-after10-compiler","warmup":false,"round":3,"variant":"after10","workload":"compiler","wall":22.46,"user":22.31,"sys":0.12,"rss":549208064,"instructions":513234630851,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after10-retention","warmup":false,"round":4,"variant":"after10","workload":"retention","wall":2.05,"user":2.04,"sys":0.01,"rss":65650688,"instructions":54709973370,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-before10-retention","warmup":false,"round":4,"variant":"before10","workload":"retention","wall":2.08,"user":2.06,"sys":0.01,"rss":65699840,"instructions":54819148532,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-after9-retention","warmup":false,"round":4,"variant":"after9","workload":"retention","wall":1.73,"user":1.71,"sys":0.01,"rss":65601536,"instructions":42722993400,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-retention","warmup":false,"round":4,"variant":"before9","workload":"retention","wall":1.68,"user":1.66,"sys":0.01,"rss":65617920,"instructions":42650279481,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after10-arrays","warmup":false,"round":4,"variant":"after10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":27099136,"instructions":23921559836,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-before10-arrays","warmup":false,"round":4,"variant":"before10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":27328512,"instructions":23861556598,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-after9-arrays","warmup":false,"round":4,"variant":"after9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27099136,"instructions":19274973572,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-arrays","warmup":false,"round":4,"variant":"before9","workload":"arrays","wall":0.67,"user":0.66,"sys":0,"rss":27279360,"instructions":19288668635,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after10-compiler","warmup":false,"round":4,"variant":"after10","workload":"compiler","wall":22.4,"user":22.2,"sys":0.1,"rss":549502976,"instructions":513189627402,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-before10-compiler","warmup":false,"round":4,"variant":"before10","workload":"compiler","wall":22.3,"user":22.16,"sys":0.11,"rss":549126144,"instructions":512912505787,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after9-compiler","warmup":false,"round":4,"variant":"after9","workload":"compiler","wall":19.44,"user":19.26,"sys":0.13,"rss":554401792,"instructions":446160417775,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","warmup":false,"round":4,"variant":"before9","workload":"compiler","wall":20.16,"user":19.99,"sys":0.12,"rss":550928384,"instructions":445800388198,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```



## GI#789 schema fast paths, 10 December 2026

This experiment removed scratch preparation from three common schema operations.
It was rejected after the warmed comparison below. Production runtime sources
are restored to 2e74d161; only regression tests and evidence are retained.
The following describes the rejected candidate.
Identical-handle comparison returns before writing the comparison workspace,
while retaining exactly one work charge and the original limit-before-increment
behaviour. Root scalar structural validation uses its scalar predicate directly,
retaining both separate post-increment limit checks, including failed increments
and unsigned wrap at SIZE_MAX. Collection preflight and nested Void rejection
remain on their existing paths.

A non-guard expression with at most eight direct leaf arguments prepares its
dependency order without the general graph walk or full states-array clear.
Eligibility is checked before preparing order. Expression IDs are deduplicated
in first-occurrence order, followed by the root. Distinct IDs remain distinct
temporary resolutions even when their handles alias. The existing resolution
and prefix-cleanup loop is unchanged, preserving allocation order, binder failure
precedence, retains, depth and quota checks. Parameter substitutions can still
be deep or guarded; their existing checks remain. Guards, nested dependencies
and larger arities use the original graph walker. No persistent cache, field,
allocation-layout or bytecode-version change is added.

The preceding typed compiler profile identifies structural validation, comparison
and graph resolution as costs worth investigating. It does not establish the
frequency of every eligible case or predict this batch's speedup. All three
changes are measured together; results cannot be attributed to one fast path.

### Validation

New native tests cover identical-handle and scalar work at exact limits and
SIZE_MAX; duplicate IDs versus distinct expressions with aliasing handles;
eight/nine-argument boundaries; foreign arguments, closed owners, depth and exact
quotas; allocation failure before a later binder error; and allocation-free
comparison/validation. Guarded/nested and aggregate-work assertions remain intact.
The same new schema and schema-fault assertions also pass against an isolated
build using baseline 2e74d161's schema.c, independently checking that these
expectations describe existing behaviour.

For the rejected candidate, focused normal and ASan/UBSan schema and schema-fault tests pass. Full normal and
sanitizer native module suites and fault sweeps pass; each default sweep reports
7,192 allocation failures, with separately invoked schema preflights outside that
counter. Complete typed-execution-check, snapshot normal/fault, policy and
browser-runtime bundle checks pass. Full sanitizer sweeps use detect_leaks=0 and
halt_on_error=1, with allocation baselines checking cleanup. Independent code,
regression and design review found no actionable findings. Independent evidence review confirms the measurements and rejection.

### Measurements

Base revision: 2e74d161. Before VM SHA-256:
`1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d`. After VM SHA-256:
`961715d7b2adfa21844dc59f599908f265931061a3aac81a02b4889585c82347`, retained as
build/performance-remediation/schema-fastpaths-vm. Source SHA-256 pins:

- schema.c: `e62db2097b7186d2b815155a975f75df4148e55faf5d675f0d0d92c388d66980`
- schema tests: `220c48e5a3fe995262ead72aae77a398808217404a91f8a81994c2373d66429d`
- fault tests: `2d3cecd3fb7f096bec98313a94ef51337fcf20fdfd5fcb9dd266158fb58f67c1`

The unchanged saved workloads are the 10-body tree program, 50-body array
program and v9/v10 compiler self-compilation. Compiler sources and artifact hashes
are pinned as in the preceding checkpoint. The runner asserts exact runtime
stdout and compiler-byte equality before publishing each observation; emitted
compiler copies are then removed, so retrospective evidence comprises the runner,
raw timing logs and hashes rather than retained emitted files.

Twelve initial warm-up launches are separately labelled and retained. Four
measured rounds then compare adjacent before/after pairs for each workload and
format, with each order twice: 48 measured observations, 60 launches in total.
No measured result is excluded or pooled with an earlier series. This warmed
protocol differs from earlier un-warmed matrices; comparisons below are within
this series. Medians of four observations average the middle two values.

All project builds/checks finish before serial timing begins. Hardware/toolchain
remain Apple M5 Pro, macOS26.5, AppleClang21, default-O2 and the same libraries.
OS activity, CPU frequency and binary placement are uncontrolled. Wall precision
is 0.01s.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.705 (1.69–1.73) | 1.685 | 62.59 | 42710745650 |
| retention | after9 | 1.705 (1.68–1.72) | 1.685 | 62.54 | 42472192901 |
| retention | before10 | 2.010 (2.01–2.05) | 1.990 | 62.70 | 54584382594.5 |
| retention | after10 | 1.995 (1.97–2.06) | 1.980 | 62.62 | 54038188698 |
| arrays | before9 | 0.680 (0.68–0.71) | 0.670 | 25.88 | 19277074525.5 |
| arrays | after9 | 0.690 (0.67–0.71) | 0.675 | 26.02 | 19277837504.5 |
| arrays | before10 | 0.850 (0.82–0.86) | 0.840 | 25.98 | 23870536650 |
| arrays | after10 | 0.840 (0.83–0.88) | 0.830 | 26.94 | 23731812112.5 |
| compiler | before9 | 19.140 (18.88–19.28) | 18.915 | 526.27 | 446044930141.5 |
| compiler | after9 | 19.900 (19.26–20.01) | 19.715 | 523.26 | 445849481091 |
| compiler | before10 | 22.375 (22.24–22.60) | 22.155 | 524.56 | 512951255139 |
| compiler | after10 | 22.280 (22.12–22.82) | 22.070 | 520.25 | 506149878933 |

Changes are ratios of medians, not medians of paired effects. Positive means
more time or instructions.

| Workload | Format | Wall change | User change | Instruction change | Paired wall deltas, rounds 1–4 (s) |
| --- | --- | --- | --- | --- | --- |
| retention | v9 | 0.00% | 0.00% | -0.56% | +0.02, -0.01, -0.03, 0.00 |
| retention | v10 | -0.75% | -0.50% | -1.00% | -0.04, +0.05, -0.05, -0.02 |
| arrays | v9 | 1.47% | 0.75% | 0.00% | -0.01, 0.00, +0.01, +0.01 |
| arrays | v10 | -1.18% | -1.19% | -0.58% | +0.02, +0.01, -0.01, -0.01 |
| compiler | v9 | 3.97% | 4.23% | -0.04% | +0.56, +0.79, +0.38, +0.90 |
| compiler | v10 | -0.42% | -0.38% | -1.33% | -0.12, -0.39, +0.08, +0.34 |

The combined candidate is rejected. Ordinary-v9 compilation is slower in all
four balanced warmed pairs, with median wall time up 3.97% and user time up
4.23%. Typed compiler instructions fall 1.33%, but wall time improves only
0.42%, with two faster and two slower pairs. The small, mixed typed timing gains
do not justify retaining the observed ordinary-v9 slowdown. No further rescue
measurement is needed to make this disposition.

These observations do not establish a cause: code placement and host conditions
remain uncontrolled. Earlier ordinary-v9 concerns remain open. Performance
acceptance, final full checks and default-v10 promotion remain held. The next
bounded audit can examine repeated generic-environment validation during call
construction; this record does not implement or predict gains from that idea.

After rejection, the normal VM and native test binaries were rebuilt with the
restored source. The VM SHA-256 exactly matches the before binary above.
The retained schema and schema-fault suites pass on both the restored normal
build and ASan/UBSan build (detect_leaks=0, halt_on_error=1). These are
restored-baseline checks; the broader suites above exercised the rejected
candidate. Canonical full validation remains pending for programme acceptance.

### Rejected runtime patch

The patch below applies to the pinned baseline and reproduces the measured
production source. It is evidence, not part of the retained runtime.

```diff
diff --git a/src/vm/schema.c b/src/vm/schema.c
index f6a8ad5d..9c9a0364 100644
--- a/src/vm/schema.c
+++ b/src/vm/schema.c
@@ -1298,6 +1298,13 @@ static VMSchemaStatus structural_check(const VMSchemaHandle *type,
     if (!matches) return SCHEMA_INVALID;
     *matches = false;
     if (!type || !value) return SCHEMA_INVALID;
+    if (type->kind == SCHEMA_CORE) {
+        /* Preserve the schema visit and value visit, including failed increments. */
+        if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
+        if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
+        *matches = vm_schema_scalar_accepts(type, value);
+        return SCHEMA_OK;
+    }
     /* Validate the whole schema first: an empty value cannot hide an unsupported
      * element contract. Collection arity is at most two and handle depth <=32. */
     const VMSchemaHandle *pending[VM_SCHEMA_MAX_DEPTH + 1];
@@ -2224,6 +2231,30 @@ VMSchemaStatus vm_schema_http_response_type(VMSchemaOwner *owner, VMSchemaHandle
     return new_handle(owner, SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, NULL, 0, NULL, out);
 }

+/* Small shallow graphs need only their distinct leaves, in first-use order,
+ * followed by the root. Keep larger and guarded graphs on the general walker. */
+static bool shallow_schema_order(const VMSchemaOwner *owner, uint32_t expression,
+                                 uint32_t *order, size_t *count)
+{
+    const VMSchemaType *root = &owner->tables.types[expression];
+    if (root->kind == SCHEMA_GUARD || root->argument_count > 8) return false;
+    for (size_t i = 0; i < root->argument_count; i++) {
+        uint32_t child = owner->tables.arguments[root->argument_start + i];
+        const VMSchemaType *type = &owner->tables.types[child];
+        if (type->kind == SCHEMA_GUARD ||
+            (type->kind != SCHEMA_PARAMETER && type->argument_count)) return false;
+    }
+    *count = 0;
+    for (size_t i = 0; i < root->argument_count; i++) {
+        uint32_t child = owner->tables.arguments[root->argument_start + i];
+        size_t previous = 0;
+        while (previous < *count && order[previous] != child) previous++;
+        if (previous == *count) order[(*count)++] = child;
+    }
+    order[(*count)++] = expression;
+    return true;
+}
+
 VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
                                  VMSchemaHandle *const *arguments, size_t count,
                                  VMSchemaHandle **out)
@@ -2269,8 +2300,9 @@ VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint

     SchemaWorkspace *workspace = &owner->budget->workspace;
     size_t ordered = 0;
-    VMSchemaStatus status =
-        schema_graph_order(&owner->tables, NULL, owner, expression, workspace, &ordered);
+    VMSchemaStatus status = SCHEMA_OK;
+    if (!shallow_schema_order(owner, expression, workspace->resolution.order, &ordered))
+        status = schema_graph_order(&owner->tables, NULL, owner, expression, workspace, &ordered);
     if (status != SCHEMA_OK) {
         return status;
     }
@@ -2353,6 +2385,12 @@ static VMSchemaStatus handle_equal_work(const VMSchemaHandle *left, const VMSche
     if (!left || !right) {
         return SCHEMA_INVALID;
     }
+    if (left == right) {
+        if (*work >= limit) return SCHEMA_LIMIT;
+        (*work)++;
+        *equal = true;
+        return SCHEMA_OK;
+    }

     SchemaPair *pairs = left->owner->budget->workspace.pairs;
     size_t count = 1;
```

### Differential baseline reproduction

#### Purpose and scope

The new schema and fault assertions were run against both the candidate implementation and the preceding implementation of `src/vm/schema.c`. The baseline comparison replaced only the schema object at link time. It reused the current normal or fault VM objects for all other components and compiled the current test sources, including the new assertions.

Both baseline suites passed. This establishes that the asserted exact work counts, shallow-expression deduplication, quota boundaries and allocation/binder error ordering already held before the optimisation. It is not a performance comparison or a complete baseline rebuild.

Working directory: the core checkout.

Baseline revision: `2e74d161c557f261c350d33bcccca8bc5fd1db23`.
At extraction, this was `HEAD`. The only candidate production change was `src/vm/schema.c`; its public ABI and layouts were unchanged. The changed test translation units were `tests/unit/vm/schema.c` and `tests/unit/vm/native_faults.c`. Other linked test sources and VM implementation sources were unchanged from that revision. Documentation edits did not enter the binaries.

#### Toolchain and flags

`cc` reported:

```text
Apple clang version 21.0.0 (clang-2100.1.1.101)
Target: arm64-apple-darwin25.5.0
Thread model: posix
InstalledDir: /Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin
```

Baseline schema objects used `-O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm`. The fault object additionally used `-DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h`.

The reused objects came from the current normal/fault Make build. The captured link commands below preserve the exact object lists, test source lists, include paths, flags and libraries. Normal and fault objects remain separate. Neither baseline binary used sanitizer instrumentation. Candidate ASan/UBSan checks were separate and passed; they are not the differential baseline evidence described here.

Per-object hashes for reused non-schema objects were not captured at link time. Their provenance is the unchanged sources and existing Make outputs identified below, rather than an independently archived full toolchain/build tree. Subsequent broader checks reused those shared build directories.

#### Extraction, compilation and command capture

These commands were executed in the working directory above:

```sh
git show HEAD:src/vm/schema.c > /tmp/gi789-fast-path-baseline-schema.c
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -c /tmp/gi789-fast-path-baseline-schema.c -o /tmp/gi789-fast-path-baseline-schema.o
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h -c /tmp/gi789-fast-path-baseline-schema.c -o /tmp/gi789-fast-path-baseline-schema-fault.o
make -n -W tests/unit/vm/schema.c native-module-build | sed 's|build/vm/schema.o|/tmp/gi789-fast-path-baseline-schema.o|g; s|build/vm/test_modules|/tmp/gi789-fast-path-baseline-modules|g' > /tmp/gi789-fast-path-baseline-modules-link.sh
make -n -W tests/unit/vm/native_faults.c native-fault-build | sed 's|build/fault/schema.o|/tmp/gi789-fast-path-baseline-schema-fault.o|g; s|build/fault/test_faults|/tmp/gi789-fast-path-baseline-faults|g' > /tmp/gi789-fast-path-baseline-faults-link.sh
```

For reproduction, replace `HEAD` in the extraction command with the full baseline revision above and supply the test revisions matching the hashes below. The `make -n` commands only printed commands. Each captured script contained exactly one compile/link command, which was inspected before execution. No tracked source or normal/sanitizer build output was replaced.

The captured scripts were then executed:

```sh
sh /tmp/gi789-fast-path-baseline-modules-link.sh > /tmp/gi789-fast-path-baseline-modules-link.log 2>&1
sh /tmp/gi789-fast-path-baseline-faults-link.sh > /tmp/gi789-fast-path-baseline-faults-link.log 2>&1
```

Both binaries linked successfully. Both redirected link logs were empty.

#### Test commands and observed results

```sh
/tmp/gi789-fast-path-baseline-modules schemas
/tmp/gi789-fast-path-baseline-faults schemas
```

Observed output:

```text
native schema contracts: ok
schema allocation failures: ok
```

Both suites completed successfully without assertion failures. The new assertions exercised scalar/identity exact work boundaries, repeated versus distinct shallow leaf expressions, aliasing parameter expressions, the eight/nine-argument boundary, foreign/closed/deep/quota cases, and allocation-failure precedence over a later invalid binder. Existing schema assertions, including guarded and nested resolution, also ran.

#### SHA-256 evidence

Hashes were collected from the retained baseline artifacts and current test sources after the successful runs:

```text
63993113b7ada066b818a0160914f82fc72d3e52a008c271bf0d04cc5874fee6  /tmp/gi789-fast-path-baseline-schema.c
a363b7f83353d1ad5cc2cd44445a45ab0c0aba17bc1e473bbbc5865166600713  /tmp/gi789-fast-path-baseline-schema.o
d32d589e468fbe0d638b472af3a350399f929252f777007f2865ca5251d23961  /tmp/gi789-fast-path-baseline-schema-fault.o
56504f88d30f6b2ffcc42e6096fdec7450c31b87b485a715c6edcf32c18fb146  /tmp/gi789-fast-path-baseline-modules
29714e53dc408be20a9d0d0df9ec2f212a8d1a101439d106e108f07964b27f37  /tmp/gi789-fast-path-baseline-faults
220c48e5a3fe995262ead72aae77a398808217404a91f8a81994c2373d66429d  tests/unit/vm/schema.c
2d3cecd3fb7f096bec98313a94ef51337fcf20fdfd5fcb9dd266158fb58f67c1  tests/unit/vm/native_faults.c
```

#### Exact captured compile/link commands

The following commands identify every linked VM object, test source and library. Their output paths are isolated under `/tmp`.

### Normal

```sh
sh tests/profile_command.sh "native-build//tmp/gi789-fast-path-baseline-modules" cc -I/opt/homebrew/opt/openssl@3/include  -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm  tests/unit/vm/native_modules.c tests/unit/vm/schema.c tests/unit/vm/schema_variants.c tests/unit/vm/decimal_format.c tests/unit/vm/value_depth.c tests/unit/vm/resumable.c tests/unit/vm/coverage.c tests/unit/vm/coverage_session.c tests/unit/vm/tasks.c tests/unit/vm/worker_execution.c tests/unit/vm/worker_service.c tests/unit/vm/worker_callable.c tests/unit/vm/worker_source.c tests/unit/vm/async.c tests/unit/vm/tcp.c tests/unit/vm/http.c tests/unit/vm/http_state.c tests/unit/vm/root_read.c tests/unit/vm/console_read.c tests/unit/vm/console_write.c tests/unit/vm/process_async.c tests/unit/vm/tcp_server.c tests/unit/vm/state.c build/vm/bigint.o build/vm/buffer.o build/vm/builtins.o build/vm/builtins_collections.o build/vm/builtins_http_state.o build/vm/builtins_numeric.o build/vm/builtins_text.o build/vm/builtins_vm.o build/vm/console_read.o build/vm/console_write.o build/vm/coverage.o build/vm/coverage_session.o build/vm/decode.o build/vm/digest.o build/vm/execute.o build/vm/filesystem_stage.o build/vm/gzip_stream.o build/vm/host.o build/vm/host_capabilities.o build/vm/host_types.o build/vm/http_runtime.o build/vm/http_state.o build/vm/http_transport.o build/vm/numeric.o build/vm/process_async.o build/vm/program.o build/vm/render.o build/vm/root_read.o /tmp/gi789-fast-path-baseline-schema.o build/vm/snapshot.o build/vm/state.o build/vm/tasks.o build/vm/tcp.o build/vm/tcp_server.o build/vm/typed_native.o build/vm/utf8.o build/vm/value.o build/vm/verify.o build/vm/worker_group.o build/vm/worker_queue.o build/vm/worker_service.o build/vm/worker_wait.o -o /tmp/gi789-fast-path-baseline-modules -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
```

### Fault injection

```sh
sh tests/profile_command.sh "native-build//tmp/gi789-fast-path-baseline-faults" cc -I/opt/homebrew/opt/openssl@3/include  -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm -DPANACK_TEST_INJECT -include tests/unit/vm/fault_injection.h  tests/unit/vm/native_faults.c tests/unit/vm/root_read_faults.c tests/unit/vm/console_read_faults.c tests/unit/vm/console_write_faults.c tests/unit/vm/process_async.c build/fault/bigint.o build/fault/buffer.o build/fault/builtins.o build/fault/builtins_collections.o build/fault/builtins_http_state.o build/fault/builtins_numeric.o build/fault/builtins_text.o build/fault/builtins_vm.o build/fault/console_read.o build/fault/console_write.o build/fault/coverage.o build/fault/coverage_session.o build/fault/decode.o build/fault/digest.o build/fault/execute.o build/fault/filesystem_stage.o build/fault/gzip_stream.o build/fault/host.o build/fault/host_capabilities.o build/fault/host_types.o build/fault/http_runtime.o build/fault/http_state.o build/fault/http_transport.o build/fault/numeric.o build/fault/process_async.o build/fault/program.o build/fault/render.o build/fault/root_read.o /tmp/gi789-fast-path-baseline-schema-fault.o build/fault/snapshot.o build/fault/state.o build/fault/tasks.o build/fault/tcp.o build/fault/tcp_server.o build/fault/typed_native.o build/fault/utf8.o build/fault/value.o build/fault/verify.o build/fault/worker_group.o build/fault/worker_queue.o build/fault/worker_service.o build/fault/worker_wait.o build/fault/injection.o -o /tmp/gi789-fast-path-baseline-faults -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a
```


### Exact timing runner and complete observations

Run from the core checkout with pinned binaries/artifacts present; the output
directory must not exist. Local raw timing logs and report.json remain under
/tmp/panack-schema-fastpaths-pairs. Runner SHA-256:
`5b56d732eb74bcf4b6f78e07f57ff3eb5a2d7e6fff1f1bb140df09e52ef611e8`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-schema-fastpaths-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/direct-call-index-vm'),after=path.resolve('build/performance-remediation/schema-fastpaths-vm');
assert.equal(hash(before),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');
assert.equal(hash(after),'961715d7b2adfa21844dc59f599908f265931061a3aac81a02b4889585c82347');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=0;round<=4;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2?['before9','after9','before10','after10']:['after10','before10','after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,warmup:round===0,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"0-after10-retention","warmup":true,"round":0,"variant":"after10","workload":"retention","wall":2.11,"user":1.95,"sys":0.01,"rss":65667072,"instructions":54014869498,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-before10-retention","warmup":true,"round":0,"variant":"before10","workload":"retention","wall":2.03,"user":2.01,"sys":0,"rss":65667072,"instructions":54767855981,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"0-after9-retention","warmup":true,"round":0,"variant":"after9","workload":"retention","wall":1.63,"user":1.62,"sys":0,"rss":65552384,"instructions":42453884327,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-before9-retention","warmup":true,"round":0,"variant":"before9","workload":"retention","wall":1.68,"user":1.66,"sys":0.01,"rss":65634304,"instructions":42635764933,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-after10-arrays","warmup":true,"round":0,"variant":"after10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":31637504,"instructions":23730244542,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-before10-arrays","warmup":true,"round":0,"variant":"before10","workload":"arrays","wall":0.83,"user":0.82,"sys":0,"rss":27328512,"instructions":23860970079,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"0-after9-arrays","warmup":true,"round":0,"variant":"after9","workload":"arrays","wall":0.69,"user":0.69,"sys":0,"rss":27279360,"instructions":19273465860,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-before9-arrays","warmup":true,"round":0,"variant":"before9","workload":"arrays","wall":0.67,"user":0.66,"sys":0,"rss":27312128,"instructions":19288438515,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-after10-compiler","warmup":true,"round":0,"variant":"after10","workload":"compiler","wall":22.6,"user":22.37,"sys":0.12,"rss":544800768,"instructions":506196074300,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-before10-compiler","warmup":true,"round":0,"variant":"before10","workload":"compiler","wall":22.13,"user":21.89,"sys":0.14,"rss":544882688,"instructions":512930137697,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"0-after9-compiler","warmup":true,"round":0,"variant":"after9","workload":"compiler","wall":19.32,"user":19.1,"sys":0.14,"rss":549437440,"instructions":446010447281,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"0-before9-compiler","warmup":true,"round":0,"variant":"before9","workload":"compiler","wall":19.13,"user":18.84,"sys":0.2,"rss":556253184,"instructions":446109092433,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before9-retention","warmup":false,"round":1,"variant":"before9","workload":"retention","wall":1.69,"user":1.67,"sys":0.01,"rss":65650688,"instructions":42736495182,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-retention","warmup":false,"round":1,"variant":"after9","workload":"retention","wall":1.71,"user":1.69,"sys":0.01,"rss":65650688,"instructions":42473932228,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before10-retention","warmup":false,"round":1,"variant":"before10","workload":"retention","wall":2.01,"user":1.99,"sys":0.01,"rss":65748992,"instructions":54574148674,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-after10-retention","warmup":false,"round":1,"variant":"after10","workload":"retention","wall":1.97,"user":1.96,"sys":0.01,"rss":65683456,"instructions":54021015243,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-before9-arrays","warmup":false,"round":1,"variant":"before9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":27312128,"instructions":19274807812,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-arrays","warmup":false,"round":1,"variant":"after9","workload":"arrays","wall":0.67,"user":0.67,"sys":0,"rss":27279360,"instructions":19273849232,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before10-arrays","warmup":false,"round":1,"variant":"before10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":27295744,"instructions":23877204451,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-after10-arrays","warmup":false,"round":1,"variant":"after10","workload":"arrays","wall":0.88,"user":0.87,"sys":0,"rss":27295744,"instructions":23729135338,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-before9-compiler","warmup":false,"round":1,"variant":"before9","workload":"compiler","wall":19.28,"user":19.07,"sys":0.13,"rss":547618816,"instructions":446154609444,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","warmup":false,"round":1,"variant":"after9","workload":"compiler","wall":19.84,"user":19.67,"sys":0.12,"rss":548765696,"instructions":445837148009,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before10-compiler","warmup":false,"round":1,"variant":"before10","workload":"compiler","wall":22.24,"user":22.08,"sys":0.11,"rss":549208064,"instructions":512978552453,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"1-after10-compiler","warmup":false,"round":1,"variant":"after10","workload":"compiler","wall":22.12,"user":21.95,"sys":0.12,"rss":544587776,"instructions":506149986424,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after10-retention","warmup":false,"round":2,"variant":"after10","workload":"retention","wall":2.06,"user":2.02,"sys":0.02,"rss":65617920,"instructions":54047073976,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-before10-retention","warmup":false,"round":2,"variant":"before10","workload":"retention","wall":2.01,"user":1.99,"sys":0.01,"rss":65765376,"instructions":54584229151,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-after9-retention","warmup":false,"round":2,"variant":"after9","workload":"retention","wall":1.68,"user":1.66,"sys":0.01,"rss":65552384,"instructions":42468914863,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-retention","warmup":false,"round":2,"variant":"before9","workload":"retention","wall":1.69,"user":1.67,"sys":0.01,"rss":65617920,"instructions":42673497091,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after10-arrays","warmup":false,"round":2,"variant":"after10","workload":"arrays","wall":0.83,"user":0.83,"sys":0,"rss":27131904,"instructions":23727684496,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-before10-arrays","warmup":false,"round":2,"variant":"before10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":27197440,"instructions":23875690352,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-after9-arrays","warmup":false,"round":2,"variant":"after9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27295744,"instructions":19277642875,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-arrays","warmup":false,"round":2,"variant":"before9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27115520,"instructions":19276653952,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after10-compiler","warmup":false,"round":2,"variant":"after10","workload":"compiler","wall":22.21,"user":22.02,"sys":0.13,"rss":546455552,"instructions":506149771442,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-before10-compiler","warmup":false,"round":2,"variant":"before10","workload":"compiler","wall":22.6,"user":22.35,"sys":0.13,"rss":549175296,"instructions":513005378453,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after9-compiler","warmup":false,"round":2,"variant":"after9","workload":"compiler","wall":19.96,"user":19.76,"sys":0.12,"rss":548716544,"instructions":445783429645,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","warmup":false,"round":2,"variant":"before9","workload":"compiler","wall":19.17,"user":18.99,"sys":0.14,"rss":561938432,"instructions":446175569559,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-retention","warmup":false,"round":3,"variant":"before9","workload":"retention","wall":1.73,"user":1.71,"sys":0.01,"rss":65617920,"instructions":42684996118,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-retention","warmup":false,"round":3,"variant":"after9","workload":"retention","wall":1.7,"user":1.68,"sys":0.01,"rss":65585152,"instructions":42484549906,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before10-retention","warmup":false,"round":3,"variant":"before10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65699840,"instructions":54632730164,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-after10-retention","warmup":false,"round":3,"variant":"after10","workload":"retention","wall":2,"user":1.99,"sys":0.01,"rss":65634304,"instructions":54029303420,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-before9-arrays","warmup":false,"round":3,"variant":"before9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":27131904,"instructions":19277495099,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-arrays","warmup":false,"round":3,"variant":"after9","workload":"arrays","wall":0.69,"user":0.67,"sys":0,"rss":27279360,"instructions":19294829347,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before10-arrays","warmup":false,"round":3,"variant":"before10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":29769728,"instructions":23863743905,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-after10-arrays","warmup":false,"round":3,"variant":"after10","workload":"arrays","wall":0.85,"user":0.83,"sys":0,"rss":31932416,"instructions":23734488887,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-before9-compiler","warmup":false,"round":3,"variant":"before9","workload":"compiler","wall":18.88,"user":18.69,"sys":0.12,"rss":550191104,"instructions":445863152028,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","warmup":false,"round":3,"variant":"after9","workload":"compiler","wall":19.26,"user":19.1,"sys":0.11,"rss":548487168,"instructions":445861814173,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before10-compiler","warmup":false,"round":3,"variant":"before10","workload":"compiler","wall":22.27,"user":22.03,"sys":0.14,"rss":562806784,"instructions":512903773930,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"3-after10-compiler","warmup":false,"round":3,"variant":"after10","workload":"compiler","wall":22.35,"user":22.12,"sys":0.11,"rss":543686656,"instructions":506126237171,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after10-retention","warmup":false,"round":4,"variant":"after10","workload":"retention","wall":1.99,"user":1.97,"sys":0.01,"rss":65699840,"instructions":54047329841,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-before10-retention","warmup":false,"round":4,"variant":"before10","workload":"retention","wall":2.01,"user":1.99,"sys":0.01,"rss":65732608,"instructions":54584536038,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-after9-retention","warmup":false,"round":4,"variant":"after9","workload":"retention","wall":1.72,"user":1.7,"sys":0.01,"rss":65568768,"instructions":42470453574,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-retention","warmup":false,"round":4,"variant":"before9","workload":"retention","wall":1.72,"user":1.7,"sys":0.01,"rss":65667072,"instructions":42848285732,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after10-arrays","warmup":false,"round":4,"variant":"after10","workload":"arrays","wall":0.83,"user":0.82,"sys":0,"rss":29196288,"instructions":23734549273,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-before10-arrays","warmup":false,"round":4,"variant":"before10","workload":"arrays","wall":0.84,"user":0.83,"sys":0,"rss":27197440,"instructions":23865382948,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-after9-arrays","warmup":false,"round":4,"variant":"after9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27295744,"instructions":19278032134,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-arrays","warmup":false,"round":4,"variant":"before9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":27131904,"instructions":19295001399,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after10-compiler","warmup":false,"round":4,"variant":"after10","workload":"compiler","wall":22.82,"user":22.6,"sys":0.13,"rss":550158336,"instructions":506272120856,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-before10-compiler","warmup":false,"round":4,"variant":"before10","workload":"compiler","wall":22.48,"user":22.23,"sys":0.14,"rss":550879232,"instructions":512923957825,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after9-compiler","warmup":false,"round":4,"variant":"after9","workload":"compiler","wall":20.01,"user":19.81,"sys":0.13,"rss":548634624,"instructions":445933110376,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","warmup":false,"round":4,"variant":"before9","workload":"compiler","wall":19.11,"user":18.84,"sys":0.17,"rss":553484288,"instructions":445935250839,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```



## GI#789 verified direct-call indices, 10 December 2026

Verified typed direct calls now reuse their function-table index during frame
admission. The preceding experiment replaced a membership scan with another name
lookup and was rejected. This change instead carries forward the index from
verification, avoiding both repeated searches on the hot direct-call path.

CALL, AWAIT_CALL, TYPED_CALL and TYPED_AWAIT_CALL user targets reuse the existing
Instruction.target field. Those call forms do not serialize that field. Builtin
result-schema caching retains its separate meaning. Verification derives the
index from its own successful table lookup, within the typed function-count bound,
and publishes resolved_calls only after all checks succeed. Dispatch checks
index bounds and exact pointer identity before accessing the cached callee's
signature or effects. Indexed frame admission repeats membership checks and
retains owner, generic, argument and result validation. External entry retains
its scan; unresolved direct calls retain the preceding path. No field, allocation,
instruction-size or bytecode-version change is introduced.

### Validation

New native schema tests cover all four call opcodes at first/last table entries,
out-of-range and mismatched indices, foreign/null/one-past cached pointers,
unpublished stale caches, argument mismatch, re-verification, failure flags,
and native-result-schema/user-index transitions. Schema budgets return to their
baseline after failures. Existing external-entry, closure and callable tests
remain in place.

Focused normal and ASan/UBSan schema, closure and callable checks pass. Full
normal and sanitizer native module suites and fault sweeps pass; each default
fault sweep reports 7,192 allocation failures plus the existing separate
call-sharing preflight. Complete typed-execution-check, snapshot normal/fault,
policy and browser-runtime bundle checks pass. Full sanitizer sweeps use
detect_leaks=0 and halt_on_error=1, with injected allocator baselines checking
cleanup. Independent product/regression and final evidence reviews found no
actionable issues. Documentation and local-link checks pass.

### Measurements

The base checkout is 7bc0d00d; its runtime matches 1d8bcb45. Before VM SHA-256:
`94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80`. After VM SHA-256:
`1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d`, retained as
build/performance-remediation/direct-call-index-vm. Source SHA-256 pins:

- execute.c: `c5ed47348326d7376ce695fae2d22fedd5de2446af387e585001051f81be1ba1`
- verify.c: `fc88f9a0ddaa40e0454188c02f4559f2f3bd54245eb733735f7d8899c1c3c631`
- program.h: `b96ddcd155e9839633a5651459165f7c796a3a0bb71508eed83db60103663eae`
- schema tests: `6cad7070ceda07ebb6ef36e7848a4ea3429f38b25356dddf17513728ac7e5d53`

The same saved 10-body tree and 50-body array programs and v9/v10 compiler
artifacts are hash-pinned. Compiler sources are unchanged; every emitted compiler
is byte-identical to the validated candidate. All runtime stdout matches. Compiler output files are removed after the runner
asserts equality; raw timing logs and hashes remain, rather than a second copy
of each emitted compiler. Four
rounds contain adjacent before/after pairs, with each ordering twice per workload
and bytecode format: 48 observations, no excluded warm-ups or other exclusions.
The first launch of every variant remains included.

All project builds/checks finished before serial timing began. Hardware and
toolchain remain Apple M5 Pro, macOS26.5, AppleClang21, default-O2 and the same
libraries. OS activity, CPU frequency and binary placement remain uncontrolled.
Wall precision is 0.01s; four-observation medians average the middle two values.
These results are separate from all earlier series, including the warmed v9
follow-up and the partial layout control.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.735 (1.68–1.77) | 1.715 | 62.55 | 42638158522.5 |
| retention | after9 | 1.775 (1.66–1.90) | 1.715 | 62.59 | 42682445613 |
| retention | before10 | 2.095 (2.03–2.28) | 2.070 | 62.61 | 54775590780 |
| retention | after10 | 2.070 (2.03–2.13) | 2.050 | 62.64 | 54522696571 |
| arrays | before9 | 0.685 (0.66–0.83) | 0.680 | 26.00 | 19272938486 |
| arrays | after9 | 0.690 (0.68–0.74) | 0.690 | 26.06 | 19283943315.5 |
| arrays | before10 | 0.865 (0.82–0.90) | 0.855 | 28.83 | 23862088780 |
| arrays | after10 | 0.865 (0.82–0.89) | 0.855 | 27.23 | 23867045075 |
| compiler | before9 | 19.320 (18.65–21.13) | 19.050 | 530.52 | 446345481920 |
| compiler | after9 | 20.510 (18.90–21.01) | 20.060 | 528.20 | 446113503075 |
| compiler | before10 | 23.555 (22.84–23.68) | 23.210 | 524.95 | 517080720423 |
| compiler | after10 | 22.670 (22.35–24.35) | 22.400 | 526.35 | 513028627131 |

Changes are ratios of medians, not medians of paired effects. Positive means
more time or instructions.

| Workload | Format | Wall change | User change | Instruction change | Paired wall deltas, rounds 1–4 (s) |
| --- | --- | --- | --- | --- | --- |
| retention | v9 | 2.31% | 0.00% | 0.10% | +0.18, -0.02, +0.06, -0.03 |
| retention | v10 | -1.19% | -0.97% | -0.46% | 0.00, -0.05, -0.19, +0.04 |
| arrays | v9 | 0.73% | 1.47% | 0.06% | -0.01, +0.02, +0.02, -0.09 |
| arrays | v10 | 0.00% | 0.00% | 0.02% | +0.05, -0.02, +0.04, -0.08 |
| compiler | v9 | 6.16% | 5.30% | -0.05% | +2.29, +0.25, -0.12, +0.09 |
| compiler | v10 | -3.76% | -3.49% | -0.78% | -1.27, -0.43, -0.75, +0.86 |

Typed compiler wall/user medians improve 3.76%/3.49%, with retired instructions
down 0.78%; three of four wall pairs improve. Typed trees improve 1.19% in wall
time with instructions down 0.46%, while typed arrays have unchanged wall/user
medians. Ranges overlap and paired directions are not uniform, so these results
do not establish a universal speedup or a statistical significance claim.

Ordinary-v9 compiler wall/user medians worsen 6.16%/5.30% in this matrix, with
three of four wall pairs slower despite near-unchanged instructions. Tree/array
v9 wall medians worsen 2.31%/0.73%; paired directions are mixed. Those concerns
are retained. A separate focused compiler follow-up below tests repeatability,
without replacing or pooling this series.

The proposed disposition is to retain the reviewed index reuse on the development
branch, supported by the typed instruction/time reductions, while withholding
performance acceptance and default-v10 promotion. The delivery maintainer owns
ordinary-v9 follow-up at the final comparable workload acceptance, including all
earlier timing concerns. The next product investigation will audit residual
typed value-validation and metadata work, using the updated profile below.
Canonical bootstrap/full acceptance remains pending. Language syntax, emitted
bytecode and public APIs are unchanged; there is no website or release impact.

### Focused ordinary-v9 compiler follow-up

The initial compiler median concern justified this separate, predeclared series:
six adjacent pairs, three in each order, after two separately retained warm-ups.
All 12 measured observations and both warm-ups remain recorded. Binaries, compiler
artifact and sources are the same pinned inputs as above. The series ran serially
after the diagnostic profile, with no concurrent project builds/tests/benchmarks.
All emitted compiler bytes passed the runner's equality assertion. No observations
are pooled with the original matrix or excluded after seeing their result.
Six-observation medians average the third and fourth values.

| VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- |
| before9 | 18.870 (18.63–18.98) | 18.630 | 526.11 | 446282415115.5 |
| after9 | 18.820 (18.62–19.11) | 18.625 | 525.72 | 445821817795.5 |

The ratio of wall medians improves 0.26%, user medians improve 0.03%, and
instruction medians improve 0.10%. Wall paired deltas are +0.14, +0.08, -0.11,
+0.07, 0.00 and -0.20 seconds: three slower, two faster and one tied. User deltas
are +0.09, +0.11, -0.09, +0.10, +0.02 and -0.19 seconds. Ranges overlap and
RSS medians remain close. The earlier 6.16% median slowdown did not repeat here;
this does not identify its cause, prove no regression, or close ordinary-v9
acceptance. Warm-up treatment differs from the first matrix and is explicit.

Exact follow-up runner SHA-256:
`00f108e22550364254af26932a37e4e25c578a4f438d2bb69ecc3e4cf3cbea47`.
Local raw logs/report remain in /tmp/panack-index-v9-compiler.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-index-v9-compiler';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/call-sharing-vm'),after=path.resolve('build/performance-remediation/direct-call-index-vm');
assert.equal(hash(before),'94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80');
assert.equal(hash(after),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=0;round<=6;round++)for(const workload of ['compiler'])for(const variant of (round%2===0?['before9','after9']:['after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,warmup:round===0,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"0-before9-compiler","warmup":true,"round":0,"variant":"before9","workload":"compiler","wall":18.87,"user":18.64,"sys":0.12,"rss":554139648,"instructions":446152973718,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"0-after9-compiler","warmup":true,"round":0,"variant":"after9","workload":"compiler","wall":18.99,"user":18.82,"sys":0.12,"rss":550944768,"instructions":446109799057,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","warmup":false,"round":1,"variant":"after9","workload":"compiler","wall":19.11,"user":18.87,"sys":0.17,"rss":553238528,"instructions":445827337598,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before9-compiler","warmup":false,"round":1,"variant":"before9","workload":"compiler","wall":18.97,"user":18.78,"sys":0.11,"rss":549158912,"instructions":446309317252,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","warmup":false,"round":2,"variant":"before9","workload":"compiler","wall":18.98,"user":18.77,"sys":0.13,"rss":548880384,"instructions":446225452623,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-after9-compiler","warmup":false,"round":2,"variant":"after9","workload":"compiler","wall":19.06,"user":18.88,"sys":0.14,"rss":558284800,"instructions":445935917885,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","warmup":false,"round":3,"variant":"after9","workload":"compiler","wall":18.81,"user":18.58,"sys":0.15,"rss":553680896,"instructions":445946381033,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-compiler","warmup":false,"round":3,"variant":"before9","workload":"compiler","wall":18.92,"user":18.67,"sys":0.16,"rss":555188224,"instructions":446575687364,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","warmup":false,"round":4,"variant":"before9","workload":"compiler","wall":18.76,"user":18.57,"sys":0.13,"rss":548995072,"instructions":446255512979,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-after9-compiler","warmup":false,"round":4,"variant":"after9","workload":"compiler","wall":18.83,"user":18.67,"sys":0.14,"rss":548782080,"instructions":445798290695,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"5-after9-compiler","warmup":false,"round":5,"variant":"after9","workload":"compiler","wall":18.63,"user":18.42,"sys":0.13,"rss":548814848,"instructions":445791349591,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"5-before9-compiler","warmup":false,"round":5,"variant":"before9","workload":"compiler","wall":18.63,"user":18.4,"sys":0.14,"rss":554926080,"instructions":446540551694,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"6-before9-compiler","warmup":false,"round":6,"variant":"before9","workload":"compiler","wall":18.82,"user":18.59,"sys":0.14,"rss":554172416,"instructions":446128115483,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"6-after9-compiler","warmup":false,"round":6,"variant":"after9","workload":"compiler","wall":18.62,"user":18.4,"sys":0.14,"rss":549273600,"instructions":445816297993,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```

### Updated typed compiler diagnostic

A separate execution after the 48-run matrix and before the v9 follow-up sampled
the pinned candidate every 10 ms, starting three seconds after launch and
requesting 30 seconds. It completed normally, with emitted compiler bytes equal
to the validated candidate. The sampler exited successfully. This partial-run
profile is diagnostic only; it is not a before/after timing comparison.

There are 1,665 sampled main-thread stacks. Collapsed top-of-stack counts include
381 in vm_execution_advance, 155 in release, 109 in value_equal, 37 in
vm_schema_resolve, 33 in new_handle and 26 in structural_check. These do not
quantify a speedup or establish which costs are specific to typed execution.
Dispatch, equality/allocation and schema validation remain useful investigation
areas. The next code audit should identify redundant work there before proposing
a new optimisation, preserving exact value semantics and resource checks.

Raw profile: /tmp/panack-direct-index-profile/sample.txt, SHA-256
`e29bfcb320ccc84d64d433ebbe00f51afb708b4561988b740f36d7cc3491339b`.
Provenance is retained alongside it. Exact diagnostic runner:

```javascript
const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto'),{spawn}=require('child_process');
const root=process.cwd(),out='/tmp/panack-direct-index-profile';fs.mkdirSync(out);
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const vm=root+'/build/performance-remediation/direct-call-index-vm',artifact=root+'/build/probes/production-typed-compiler.bc';
assert.equal(hash(vm),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');assert.equal(hash(artifact),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];Object.assign(env,{PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root});
const child=spawn(vm,['run',artifact,'compile','src/compiler/main.panack','-o',out+'/profile.bc'],{env,stdio:['ignore','pipe','pipe']});let stdout='',stderr='',samplerDone;
child.stdout.on('data',d=>stdout+=d);child.stderr.on('data',d=>stderr+=d);
const timer=setTimeout(()=>{const sampler=spawn('/usr/bin/sample',[String(child.pid),'30','10','-file',out+'/sample.txt'],{stdio:['ignore','pipe','pipe']});let log='';sampler.stdout.on('data',d=>log+=d);sampler.stderr.on('data',d=>log+=d);samplerDone=new Promise(resolve=>sampler.on('close',code=>{fs.writeFileSync(out+'/sampler.log',log);resolve(code);}));},3000);
child.on('close',async code=>{clearTimeout(timer);assert.equal(code,0,stderr);assert.equal(stdout,`wrote ${out}/profile.bc\n`);assert(fs.readFileSync(out+'/profile.bc').equals(fs.readFileSync(root+'/build/compiler/candidate.bc')));assert(samplerDone);const sampleExit=await samplerDone;fs.writeFileSync(out+'/provenance.json',JSON.stringify({vmSha256:hash(vm),artifactSha256:hash(artifact),outputSha256:hash(out+'/profile.bc'),sampleExit},null,2));fs.unlinkSync(out+'/profile.bc');console.log('Profile complete; compiler output identical; sample exit '+sampleExit);});
```

### Exact runner and complete observations

Run from the core checkout with the pinned binaries and saved artifacts available;
the output directory must not exist. Local raw time logs and report.json remain
in /tmp/panack-direct-call-index-pairs. Exact runner SHA-256:
`b465f84becb6aca026a64ebd98ef2fb78e860fa3d5f78c0080f43b9c1c31164b`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-direct-call-index-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/call-sharing-vm'),after=path.resolve('build/performance-remediation/direct-call-index-vm');
assert.equal(hash(before),'94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80');
assert.equal(hash(after),'1c86d24b8c7c3e7cfbc722ce882c2c9866dd4ebce04555f2dd57074607b2592d');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=1;round<=4;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2?['before9','after9','before10','after10']:['after10','before10','after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"1-before9-retention","round":1,"variant":"before9","workload":"retention","wall":1.72,"user":1.69,"sys":0.01,"rss":65585152,"instructions":42478751734,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-retention","round":1,"variant":"after9","workload":"retention","wall":1.9,"user":1.71,"sys":0.01,"rss":65667072,"instructions":42869705153,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before10-retention","round":1,"variant":"before10","workload":"retention","wall":2.03,"user":2.01,"sys":0.01,"rss":65667072,"instructions":54569171522,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-after10-retention","round":1,"variant":"after10","workload":"retention","wall":2.03,"user":2.02,"sys":0.01,"rss":65650688,"instructions":54440166523,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-before9-arrays","round":1,"variant":"before9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27115520,"instructions":19262379343,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-arrays","round":1,"variant":"after9","workload":"arrays","wall":0.7,"user":0.7,"sys":0,"rss":27328512,"instructions":19278932014,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before10-arrays","round":1,"variant":"before10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":27295744,"instructions":23862251807,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-after10-arrays","round":1,"variant":"after10","workload":"arrays","wall":0.87,"user":0.86,"sys":0,"rss":30851072,"instructions":23868479503,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-before9-compiler","round":1,"variant":"before9","workload":"compiler","wall":18.72,"user":18.54,"sys":0.13,"rss":555188224,"instructions":446375100244,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","round":1,"variant":"after9","workload":"compiler","wall":21.01,"user":20.48,"sys":0.2,"rss":549306368,"instructions":446169597618,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before10-compiler","round":1,"variant":"before10","workload":"compiler","wall":23.62,"user":23.26,"sys":0.2,"rss":547012608,"instructions":517113851707,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"1-after10-compiler","round":1,"variant":"after10","workload":"compiler","wall":22.35,"user":22.12,"sys":0.14,"rss":550830080,"instructions":513007030469,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after10-retention","round":2,"variant":"after10","workload":"retention","wall":2.05,"user":2.03,"sys":0.01,"rss":65683456,"instructions":54581963186,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-before10-retention","round":2,"variant":"before10","workload":"retention","wall":2.1,"user":2.08,"sys":0.01,"rss":65683456,"instructions":54566441540,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-after9-retention","round":2,"variant":"after9","workload":"retention","wall":1.66,"user":1.64,"sys":0.01,"rss":65617920,"instructions":42637031341,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-retention","round":2,"variant":"before9","workload":"retention","wall":1.68,"user":1.66,"sys":0.01,"rss":65552384,"instructions":42462349256,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after10-arrays","round":2,"variant":"after10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":27148288,"instructions":23862072451,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-before10-arrays","round":2,"variant":"before10","workload":"arrays","wall":0.88,"user":0.87,"sys":0,"rss":33488896,"instructions":23842061688,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-after9-arrays","round":2,"variant":"after9","workload":"arrays","wall":0.68,"user":0.68,"sys":0,"rss":27115520,"instructions":19288954617,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-arrays","round":2,"variant":"before9","workload":"arrays","wall":0.66,"user":0.65,"sys":0,"rss":27262976,"instructions":19271248899,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after10-compiler","round":2,"variant":"after10","workload":"compiler","wall":22.41,"user":22.21,"sys":0.13,"rss":545292288,"instructions":512895252516,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-before10-compiler","round":2,"variant":"before10","workload":"compiler","wall":22.84,"user":22.62,"sys":0.13,"rss":549863424,"instructions":516880764968,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after9-compiler","round":2,"variant":"after9","workload":"compiler","wall":18.9,"user":18.7,"sys":0.12,"rss":555991040,"instructions":445924446234,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","round":2,"variant":"before9","workload":"compiler","wall":18.65,"user":18.48,"sys":0.14,"rss":557383680,"instructions":446315863596,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-retention","round":3,"variant":"before9","workload":"retention","wall":1.75,"user":1.74,"sys":0.01,"rss":65585152,"instructions":42797565311,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-retention","round":3,"variant":"after9","workload":"retention","wall":1.81,"user":1.79,"sys":0.01,"rss":65634304,"instructions":42681138860,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before10-retention","round":3,"variant":"before10","workload":"retention","wall":2.28,"user":2.19,"sys":0.03,"rss":65634304,"instructions":55028494799,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-after10-retention","round":3,"variant":"after10","workload":"retention","wall":2.09,"user":2.07,"sys":0.01,"rss":65683456,"instructions":54463429956,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-before9-arrays","round":3,"variant":"before9","workload":"arrays","wall":0.66,"user":0.66,"sys":0,"rss":27262976,"instructions":19274628073,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-arrays","round":3,"variant":"after9","workload":"arrays","wall":0.68,"user":0.67,"sys":0,"rss":27328512,"instructions":19276622460,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before10-arrays","round":3,"variant":"before10","workload":"arrays","wall":0.85,"user":0.84,"sys":0,"rss":27328512,"instructions":23861925753,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-after10-arrays","round":3,"variant":"after10","workload":"arrays","wall":0.89,"user":0.88,"sys":0,"rss":27181056,"instructions":23865610647,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-before9-compiler","round":3,"variant":"before9","workload":"compiler","wall":21.13,"user":20.48,"sys":0.26,"rss":545587200,"instructions":446699837518,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","round":3,"variant":"after9","workload":"compiler","wall":21.01,"user":20.49,"sys":0.27,"rss":553779200,"instructions":446162384672,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before10-compiler","round":3,"variant":"before10","workload":"compiler","wall":23.68,"user":23.28,"sys":0.21,"rss":552517632,"instructions":517047589139,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"3-after10-compiler","round":3,"variant":"after10","workload":"compiler","wall":22.93,"user":22.59,"sys":0.18,"rss":553009152,"instructions":513050223793,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after10-retention","round":4,"variant":"after10","workload":"retention","wall":2.13,"user":2.11,"sys":0.01,"rss":65683456,"instructions":54776469838,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-before10-retention","round":4,"variant":"before10","workload":"retention","wall":2.09,"user":2.06,"sys":0.01,"rss":65617920,"instructions":54982010038,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-after9-retention","round":4,"variant":"after9","workload":"retention","wall":1.74,"user":1.72,"sys":0.01,"rss":65634304,"instructions":42683752366,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-retention","round":4,"variant":"before9","workload":"retention","wall":1.77,"user":1.74,"sys":0.01,"rss":65617920,"instructions":42873557553,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after10-arrays","round":4,"variant":"after10","workload":"arrays","wall":0.82,"user":0.81,"sys":0,"rss":29917184,"instructions":23868570206,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-before10-arrays","round":4,"variant":"before10","workload":"arrays","wall":0.9,"user":0.88,"sys":0.01,"rss":33128448,"instructions":23879601943,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-after9-arrays","round":4,"variant":"after9","workload":"arrays","wall":0.74,"user":0.71,"sys":0.01,"rss":33619968,"instructions":19306998934,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-arrays","round":4,"variant":"before9","workload":"arrays","wall":0.83,"user":0.77,"sys":0.02,"rss":34242560,"instructions":19309701726,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after10-compiler","round":4,"variant":"after10","workload":"compiler","wall":24.35,"user":23.78,"sys":0.21,"rss":555171840,"instructions":513164954562,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-before10-compiler","round":4,"variant":"before10","workload":"compiler","wall":23.49,"user":23.16,"sys":0.19,"rss":551043072,"instructions":517373155289,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after9-compiler","round":4,"variant":"after9","workload":"compiler","wall":20.01,"user":19.64,"sys":0.22,"rss":553943040,"instructions":446064621478,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","round":4,"variant":"before9","workload":"compiler","wall":19.92,"user":19.56,"sys":0.21,"rss":559939584,"instructions":446310501124,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```

## GI#789 typed function lookup, 10 December 2026

The rejected experiment used the verified function-name order to locate a
function during typed frame admission, then required exact pointer identity
with the returned table member. The baseline scans until it finds that pointer.
The trial replaced O(N) pointer comparisons with O(log N) name comparisons.
Unverified ordering and null names retained the original linear fallback. Index
subtraction occurred only after membership was established; a same-name foreign
Function was rejected. The owner/contract identity check in frame_push_closed,
argument/result checks, generic checks and cleanup were unchanged. Ordinary v9
entry still bypassed typed admission. No allocation or metadata field was added.

Native regressions cover first/last members, foreign functions with matching,
unknown and null names, unsorted unverified tables, null-name member fallback,
direct generic and async entry, exact rejection diagnostics and budget restoration.
On the experimental candidate, focused normal and ASan/UBSan schema, closure
and callable tests passed, as did full normal/sanitizer native module and fault
suites. Each default fault sweep reports
7,192 allocation failures, plus the existing separately counted call-sharing
preflight. The complete typed-execution-check, snapshot normal/fault, policy and
browser-runtime bundle checks passed on that candidate. Full sanitizer sweeps use detect_leaks=0 and
halt_on_error=1, with injected allocator baselines checking cleanup.

Independent product review found no correctness findings. Performance results
below did not support retaining the runtime change, so execute.c is restored to
the preceding baseline. The new regression cases remain useful for later work.
After restoration, the new schema regression cases pass normally and under
ASan/UBSan. Rebuilt panack-vm is byte-identical to the retained preceding VM
(94b5f9fd). No product-source diff remains. Final evidence review covers both
series and the disposition. This is an investigation checkpoint; canonical
bootstrap/full acceptance and performance acceptance remain
open. No seed, default-v10 promotion, release or website change occurs here.

### Product comparison

The before VM is the preceding call-sharing candidate at 1d8bcb45, SHA-256
`94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80`. The after VM is
`6626f536d1b854b6a49f929c79d50f2972b35cf9ce9c5e3d285363ee5c20bd48`, retained as
build/performance-remediation/function-lookup-vm. The reviewed execute.c SHA-256
is `4c0b02706bc60cbb8f850f2cb06866c10c91012092847306adc38b421c04ca77`.
Only the 12-line frame lookup experiment affected product code during measurement.
Compiler sources and
saved v9/v10 artifacts are unchanged and hash-pinned in the runner.

Four rounds compare adjacent before/after pairs for each workload and bytecode
format, with each ordering twice: 48 observations, no excluded warm-ups or other
exclusions. All runtime output and compiler bytes match the expected output.
Saved tree/array programs retain 10/50 in-process repeats. Measurements run
serially after all project checks and diagnostic builds finish, on the same
Apple M5 Pro, macOS26.5, AppleClang21 default-O2 configuration as the preceding
checkpoint. OS activity, CPU frequency and code placement remain uncontrolled.
Wall precision is 0.01s; four-observation medians average the middle two values.
Do not pool these results with the earlier warmed v9 series.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.770 (1.74–1.86) | 1.740 | 62.58 | 42512769120.5 |
| retention | after9 | 1.730 (1.70–2.02) | 1.700 | 62.63 | 42593797969.5 |
| retention | before10 | 2.130 (2.09–2.17) | 2.085 | 62.62 | 54757568511 |
| retention | after10 | 2.135 (2.06–2.26) | 2.110 | 62.68 | 55425938155 |
| arrays | before9 | 0.885 (0.71–0.97) | 0.810 | 29.75 | 19338255953.5 |
| arrays | after9 | 0.775 (0.69–0.84) | 0.750 | 27.77 | 19271910160.5 |
| arrays | before10 | 0.895 (0.86–0.97) | 0.870 | 26.88 | 23879601666.5 |
| arrays | after10 | 0.910 (0.88–1.07) | 0.895 | 26.27 | 23853411786 |
| compiler | before9 | 20.945 (19.66–22.00) | 20.480 | 526.60 | 446463563147.5 |
| compiler | after9 | 20.745 (20.30–23.11) | 20.310 | 527.46 | 446872683579.5 |
| compiler | before10 | 25.090 (23.72–26.51) | 24.550 | 521.23 | 517335302406 |
| compiler | after10 | 26.625 (24.92–28.29) | 25.850 | 520.22 | 519827118831 |

These changes are ratios of medians, not medians of paired effects. Positive
means more time or instructions.

| Workload | Format | Wall change | User change | Instruction change | Paired wall deltas, rounds1–4 (s) |
| --- | --- | --- | --- | --- | --- |
| retention | v9 | -2.26% | -2.30% | 0.19% | +0.16, -0.02, -0.06, -0.04 |
| retention | v10 | 0.23% | 1.20% | 1.22% | +0.09, -0.02, +0.03, -0.03 |
| arrays | v9 | -12.43% | -7.41% | -0.34% | +0.01, -0.14, -0.02, -0.22 |
| arrays | v10 | 1.68% | 2.87% | -0.11% | +0.10, +0.03, -0.02, +0.04 |
| compiler | v9 | -0.95% | -0.83% | 0.09% | +1.11, +0.64, -0.97, +0.57 |
| compiler | v10 | 6.12% | 5.30% | 0.48% | +2.25, +4.23, +0.78, -1.21 |

The typed workloads do not demonstrate a benefit: tree and array wall medians
worsen 0.23%/1.68%, and compilation worsens 6.12%. Compiler user time increases
5.30% and instruction count 0.48%; three of four compiler pairs are slower.
Tree instruction count rises 1.22%. This small series does not establish exact
causality or a stable regression magnitude, but supplies no case for retaining
the change. The runtime experiment is rejected, not promoted as an optimisation.

Ordinary-v9 ratios of wall medians improve, but this does not establish a general
speedup: three of four compiler pairs are slower even though its ratio of medians
improves. Array wall/user divergence and broad ranges also show timing variation.
No ordinary-v9 concern is closed by this series. The preceding call-sharing
benefit remains separately evidenced; these observations are not pooled with it.

The delivery maintainer will next investigate carrying an already validated
function-table index from direct-call resolution into private frame setup. That
should avoid repeating both name and membership searches, while retaining the
external-entry scan and bounds/identity/owner checks. Reusing instruction fields
needs an opcode-field audit; adding or trusting a cache index needs verifier and
mutation coverage. No unvalidated pointer subtraction is authorised by this
direction. Performance acceptance and default-v10 promotion remain held.

Rejected product patch, applied to 564065fd to reproduce the measured candidate:

```diff
diff --git a/src/vm/execute.c b/src/vm/execute.c
index 410341ff..0a685424 100644
--- a/src/vm/execute.c
+++ b/src/vm/execute.c
@@ -368,8 +368,16 @@ static bool frame_push_typed(VMExecution *execution, Function *function, Value *
         execution->vm->error = "VM trap: typed artifact execution is not implemented";
         return false;
     }
-    size_t index = 0;
-    while (index < program->count && &program->functions[index] != function) index++;
+    size_t index = program->count;
+    if (program->verified_function_order && function->name) {
+        Function *found = program_function(program, function->name);
+        if (found == function) {
+            index = (size_t)(found - program->functions);
+        }
+    } else {
+        index = 0;
+        while (index < program->count && &program->functions[index] != function) index++;
+    }
     VMSchemaCall *call = NULL;
     VMSchemaStatus status = index == program->count ? SCHEMA_INVALID :
         vm_schema_call_create(program->schema_owner, (uint32_t)index, types, type_count, &call);
```

### Product timing reproduction and observations

Run from the core checkout with the pinned saved artifacts and binaries available;
the output directory must not exist. Local raw time logs and report.json remain
in /tmp/panack-function-lookup-pairs. Exact runner SHA-256:
`ff62f344eb22e19c627387430948d604d3ce0bc2c1b3a3aefb4e8cc66916e911`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-function-lookup-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/call-sharing-vm'),after=path.resolve('build/performance-remediation/function-lookup-vm');
assert.equal(hash(before),'94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80');
assert.equal(hash(after),'6626f536d1b854b6a49f929c79d50f2972b35cf9ce9c5e3d285363ee5c20bd48');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=1;round<=4;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2?['before9','after9','before10','after10']:['after10','before10','after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"1-before9-retention","round":1,"variant":"before9","workload":"retention","wall":1.86,"user":1.78,"sys":0.03,"rss":65601536,"instructions":42532723486,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-retention","round":1,"variant":"after9","workload":"retention","wall":2.02,"user":1.77,"sys":0.04,"rss":65634304,"instructions":42675210180,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before10-retention","round":1,"variant":"before10","workload":"retention","wall":2.17,"user":2.1,"sys":0.04,"rss":65667072,"instructions":54618485924,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-after10-retention","round":1,"variant":"after10","workload":"retention","wall":2.26,"user":2.15,"sys":0.05,"rss":65748992,"instructions":55452073333,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"1-before9-arrays","round":1,"variant":"before9","workload":"arrays","wall":0.83,"user":0.78,"sys":0.02,"rss":29900800,"instructions":19338470787,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-arrays","round":1,"variant":"after9","workload":"arrays","wall":0.84,"user":0.76,"sys":0.03,"rss":30883840,"instructions":19321442180,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before10-arrays","round":1,"variant":"before10","workload":"arrays","wall":0.97,"user":0.92,"sys":0.02,"rss":30769152,"instructions":23909295182,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-after10-arrays","round":1,"variant":"after10","workload":"arrays","wall":1.07,"user":0.99,"sys":0.03,"rss":31342592,"instructions":23901048921,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"1-before9-compiler","round":1,"variant":"before9","workload":"compiler","wall":22,"user":21.25,"sys":0.32,"rss":560021504,"instructions":446986365728,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-compiler","round":1,"variant":"after9","workload":"compiler","wall":23.11,"user":22.34,"sys":0.33,"rss":552157184,"instructions":446983678172,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before10-compiler","round":1,"variant":"before10","workload":"compiler","wall":26.04,"user":25.37,"sys":0.31,"rss":546603008,"instructions":517409176899,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"1-after10-compiler","round":1,"variant":"after10","workload":"compiler","wall":28.29,"user":27.39,"sys":0.38,"rss":545308672,"instructions":520119283755,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after10-retention","round":2,"variant":"after10","workload":"retention","wall":2.15,"user":2.12,"sys":0.01,"rss":65699840,"instructions":55449175659,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-before10-retention","round":2,"variant":"before10","workload":"retention","wall":2.17,"user":2.11,"sys":0.03,"rss":65650688,"instructions":54929278039,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"2-after9-retention","round":2,"variant":"after9","workload":"retention","wall":1.74,"user":1.71,"sys":0.02,"rss":65699840,"instructions":42573287470,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-retention","round":2,"variant":"before9","workload":"retention","wall":1.76,"user":1.72,"sys":0.02,"rss":65634304,"instructions":42492814755,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after10-arrays","round":2,"variant":"after10","workload":"arrays","wall":0.92,"user":0.9,"sys":0.01,"rss":27541504,"instructions":23860604832,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-before10-arrays","round":2,"variant":"before10","workload":"arrays","wall":0.89,"user":0.86,"sys":0.01,"rss":28966912,"instructions":23883231809,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"2-after9-arrays","round":2,"variant":"after9","workload":"arrays","wall":0.8,"user":0.77,"sys":0.01,"rss":27361280,"instructions":19280450004,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-arrays","round":2,"variant":"before9","workload":"arrays","wall":0.94,"user":0.85,"sys":0.03,"rss":32489472,"instructions":19338041120,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after10-compiler","round":2,"variant":"after10","workload":"compiler","wall":27.95,"user":26.86,"sys":0.46,"rss":550617088,"instructions":520166654333,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-before10-compiler","round":2,"variant":"before10","workload":"compiler","wall":23.72,"user":23.36,"sys":0.19,"rss":548913152,"instructions":517186474516,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"2-after9-compiler","round":2,"variant":"after9","workload":"compiler","wall":20.3,"user":19.98,"sys":0.19,"rss":556302336,"instructions":446474892382,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-compiler","round":2,"variant":"before9","workload":"compiler","wall":19.66,"user":19.34,"sys":0.2,"rss":550453248,"instructions":446256636851,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-retention","round":3,"variant":"before9","workload":"retention","wall":1.78,"user":1.76,"sys":0.01,"rss":65617920,"instructions":42791880299,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-retention","round":3,"variant":"after9","workload":"retention","wall":1.72,"user":1.69,"sys":0.01,"rss":65667072,"instructions":42614308469,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before10-retention","round":3,"variant":"before10","workload":"retention","wall":2.09,"user":2.07,"sys":0.01,"rss":65667072,"instructions":54896651098,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-after10-retention","round":3,"variant":"after10","workload":"retention","wall":2.12,"user":2.1,"sys":0.01,"rss":65683456,"instructions":55400262379,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"3-before9-arrays","round":3,"variant":"before9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27164672,"instructions":19257752685,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-arrays","round":3,"variant":"after9","workload":"arrays","wall":0.69,"user":0.69,"sys":0,"rss":27295744,"instructions":19256799037,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before10-arrays","round":3,"variant":"before10","workload":"arrays","wall":0.9,"user":0.88,"sys":0.01,"rss":27410432,"instructions":23875971524,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-after10-arrays","round":3,"variant":"after10","workload":"arrays","wall":0.88,"user":0.86,"sys":0,"rss":27557888,"instructions":23841785323,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"3-before9-compiler","round":3,"variant":"before9","workload":"compiler","wall":21.49,"user":20.9,"sys":0.25,"rss":543621120,"instructions":446577821719,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-compiler","round":3,"variant":"after9","workload":"compiler","wall":20.52,"user":20.24,"sys":0.16,"rss":554008576,"instructions":446801733132,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before10-compiler","round":3,"variant":"before10","workload":"compiler","wall":24.14,"user":23.73,"sys":0.19,"rss":546504704,"instructions":517261427913,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"3-after10-compiler","round":3,"variant":"after10","workload":"compiler","wall":24.92,"user":24.5,"sys":0.18,"rss":540016640,"instructions":519485991103,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after10-retention","round":4,"variant":"after10","workload":"retention","wall":2.06,"user":2.03,"sys":0.01,"rss":65748992,"instructions":55402700651,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-before10-retention","round":4,"variant":"before10","workload":"retention","wall":2.09,"user":2.07,"sys":0.01,"rss":65634304,"instructions":54569870806,"artifactSha256":"632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f"}
{"id":"4-after9-retention","round":4,"variant":"after9","workload":"retention","wall":1.7,"user":1.67,"sys":0.01,"rss":65667072,"instructions":42568332441,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-retention","round":4,"variant":"before9","workload":"retention","wall":1.74,"user":1.71,"sys":0.01,"rss":65617920,"instructions":42478198310,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after10-arrays","round":4,"variant":"after10","workload":"arrays","wall":0.9,"user":0.89,"sys":0,"rss":27475968,"instructions":23846218740,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-before10-arrays","round":4,"variant":"before10","workload":"arrays","wall":0.86,"user":0.85,"sys":0,"rss":27312128,"instructions":23859948046,"artifactSha256":"e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38"}
{"id":"4-after9-arrays","round":4,"variant":"after9","workload":"arrays","wall":0.75,"user":0.74,"sys":0,"rss":32489472,"instructions":19263370317,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-arrays","round":4,"variant":"before9","workload":"arrays","wall":0.97,"user":0.84,"sys":0.04,"rss":34734080,"instructions":19376422750,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after10-compiler","round":4,"variant":"after10","workload":"compiler","wall":25.3,"user":24.84,"sys":0.24,"rss":545669120,"instructions":519534953907,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-before10-compiler","round":4,"variant":"before10","workload":"compiler","wall":26.51,"user":25.75,"sys":0.28,"rss":544079872,"instructions":517872575853,"artifactSha256":"fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8"}
{"id":"4-after9-compiler","round":4,"variant":"after9","workload":"compiler","wall":20.97,"user":20.38,"sys":0.29,"rss":542785536,"instructions":446943634027,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-compiler","round":4,"variant":"before9","workload":"compiler","wall":20.4,"user":20.06,"sys":0.19,"rss":553910272,"instructions":446349304576,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```

### Call-sharing partial layout control

This diagnostic comparison holds non-schema executable placement stable while
comparing call-contract sharing. It is a **partial layout control**, not a pair
of byte-identical executables. No performance conclusion follows from its
construction or static verification.

All shared source comes from `564065fd8169ed1a2d064b1b165348b844704616`.
The before schema comes from
`a5de5b9c04286bea4d4e735ae2493ea4368d9438`; the after schema is
`1d8bcb45ae151cccdb12c743bddcf84c3858da54`, unchanged in the archived revision.
The product-source difference between those two schema revisions is confined to
`src/vm/schema.c`. Both diagnostic links reuse the same compiled non-schema
objects, independently of subsequent edits in the working checkout.

#### Construction

Run these commands from the checkout, using a new control directory:

```sh
mkdir -p build/performance-remediation/call-layout-control/source
mkdir -p build/performance-remediation/call-layout-control/before
git archive 564065fd8169ed1a2d064b1b165348b844704616 |
    tar -x -C build/performance-remediation/call-layout-control/source
git show a5de5b9c04286bea4d4e735ae2493ea4368d9438:src/vm/schema.c > \
    build/performance-remediation/call-layout-control/before/schema.c
cd build/performance-remediation/call-layout-control
```

Write the following as `control.mk`. Recipe indentation is a literal tab.
Schema is linked **after** the shared project objects and libraries, including
static libcrypto; the ordinary Makefile still supplies compilation rules and
flags.

```make
NON_SCHEMA_OBJECTS := $(filter-out $(BUILD_DIR)/vm/schema.o,$(VM_OBJECTS))
.PHONY: layout-controls
layout-controls: ../before-vm ../after-vm
../before/schema.o: ../before/schema.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -MMD -MP -c $< -o $@
../before-vm: $(NON_SCHEMA_OBJECTS) ../before/schema.o
	$(CC) $(CFLAGS) $(LDFLAGS) $(NON_SCHEMA_OBJECTS) $(LDLIBS) ../before/schema.o -Wl,-map,../before-link.map -o $@
../after-vm: $(NON_SCHEMA_OBJECTS) $(BUILD_DIR)/vm/schema.o
	$(CC) $(CFLAGS) $(LDFLAGS) $(NON_SCHEMA_OBJECTS) $(LDLIBS) $(BUILD_DIR)/vm/schema.o -Wl,-map,../after-link.map -o $@
../before-padding.o: ../before-padding.s
	$(CC) -c $< -o $@
../before-padded-vm: $(NON_SCHEMA_OBJECTS) ../before/schema.o ../before-padding.o
	$(CC) $(CFLAGS) $(LDFLAGS) $(NON_SCHEMA_OBJECTS) $(LDLIBS) ../before/schema.o ../before-padding.o -Wl,-map,../before-padded-link.map -o $@
```

Write `before-padding.s`:

```asm
.section __TEXT,__text,regular,pure_instructions
.space 320, 0
```

Then build:

```sh
make -C source -f Makefile -f ../control.mk -j4 layout-controls > build.log 2>&1
make -C source -f Makefile -f ../control.mk ../before-padded-vm >> build.log 2>&1
nm -n before-padded-vm > before-padded-nm.txt
nm -n after-vm > after-nm.txt
otool -l before-padded-vm > before-padded-load-commands.txt
otool -l after-vm > after-load-commands.txt
```

The recorded builds used Apple clang 21.0.0 (`clang-2100.1.1.101`), arm64,
`-O2`, `-std=c11 -Wall -Wextra -Werror -pedantic`, the Makefile's OpenSSL include
path and `-pthread`. Link libraries were `-lcurl -pthread -lz` and the detected
static `libcrypto.a`. `build.log` and `provenance.json` retain exact flags and
object/library hashes. The 320-byte padding is specific to these objects and
this toolchain: the unpadded before text was 320 bytes shorter. Recheck section
layouts when reproducing on another toolchain; do not assume this padding is
portable.

#### Pins and static verification

SHA-256:

| Artifact | Digest |
| --- | --- |
| Product before, `constructor-shared-vm` | `585c80c5b7626ade190adcfd782fad5fe60159c2e3befa7a61b327508028323c` |
| Product after, `call-sharing-vm` | `94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80` |
| Diagnostic before, `before-padded-vm` | `009324f5e2af8b3f55be458b0949f55ed230db29ec1736d95f087114dc78dcc0` |
| Diagnostic after, `after-vm` | `ab58a59022f6861e77205183ddff3444be6630b5c33c2896251d003e670b8ae8` |
| `control.mk` | `852834bb8eeb2c31d04693425c2827f16209c3d452bfd55fc92390b3ae2c4f66` |
| `before-padding.s` | `8d02ba2b30922ef928f0887b1adf3e959f9e68e0ffc729fb74a04d85628cd079` |
| `provenance.json` | `2472b9ce3c5dcc8e9768166a08994c697c7cf2baf4eb4cab9d059cfc13bd59b3` |
| Timing runner, `/tmp/panack-v9-call-layout-control.cjs` | `88852105b45b2ef8ccfebf0427deff99bf0925b1c0da8267f48d02dc3136aa4d` |

Static verification established:

- All 2,618 archived files match the pinned Git blobs.
- All runtime sections have identical addresses, sizes and file offsets.
- All 12,516 shared text-symbol ranges have identical addresses and sizes.
- Imported-call stub bytes are identical.
- Ninety-four shared functions contain 496 differing ARM64 instruction words.
  Every difference is a `B` or `BL` relocation to the same named schema function
  at its changed address; no other shared-text instruction differences were found.

`record-provenance.cjs` checks archived Git blob hashes, Mach-O section layouts,
link-map symbol ranges and shared-text bytes. `inspect-branch-differences.cjs`
decodes differing branch immediates and checks their targets against the schema
symbols in each link map. Both are retained beside the diagnostic builds.

Matching layout does **not** mean matching all section bytes. Schema code and
schema-function placement differ. In particular, `vm_schema_value_release`
moves from `0x100214690` to `0x10021475c`, and `vm_schema_call_release` from
`0x1002146d8` to `0x1002147a4`, both shifts of 204 bytes. Ordinary v9 execution
can still call null-taking schema cleanup helpers, so their placement and the
changed branch displacements remain possible timing influences. The
`__TEXT,__unwind_info` bytes also differ, despite matching section layout.
`__LINKEDIT` function-start metadata differs by eight bytes; UUID and signature
metadata differ as well. This control cannot isolate every code-placement or
metadata effect.

#### Measurements

After other builds and checks are idle, run from the checkout:

```sh
node /tmp/panack-v9-call-layout-control.cjs
```

The runner schedules four adjacent before/after pairs per workload, with
AB, BA, AB, BA order. Workloads are saved v9 arrays repeated 50 times and v9
compiler self-compilation: 16 measured executions, no warmups and no excluded
samples. Every saved-program stdout must match the prepared fixture; every
compiler output must match the validated compiler byte for byte. Compiler
source and stdlib come from the pinned archive, not the mutable checkout.

The runner pins the saved-fixture manifest
`b751aa0ece81dfef8de6f6027cc85601471c2f63235c73328e2cdca1f79d22b0`, the arrays
artifact `dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad`,
and compiler artifact
`dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`.
It records raw stdout and `/usr/bin/time -l` logs, wall/user/system time, peak
RSS, retired instructions, execution order and artifact hashes under
`/tmp/panack-v9-call-layout-control`. All 16 measured runs completed and passed their output checks.

This separate series ran after the 48-run product experiment. It does not test
the rejected lookup change: both control executables use the earlier execute.c.
No results are pooled with product timings or earlier warmed measurements.
Medians average the middle two observations; wall precision is 0.01 seconds.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| arrays | before | 0.700 (0.68–1.05) | 0.690 | 25.96 | 19347396445 |
| arrays | after | 0.690 (0.68–0.98) | 0.680 | 26.03 | 19345719402 |
| compiler | before | 20.015 (19.38–20.86) | 19.735 | 523.45 | 447419299632.5 |
| compiler | after | 19.805 (19.21–20.56) | 19.545 | 523.28 | 447366933146 |

Array/compiler wall medians improve 1.43%/1.05%, user medians improve
1.45%/0.96%, and instruction medians differ by less than 0.02%. Array paired
wall deltas are -0.07, -0.01, -0.01 and 0.00 seconds; compiler deltas are
+0.11, -0.73, -0.17 and -0.10 seconds. Ranges overlap, with visible wall/user
divergence in the first array pair. These are ratios of medians, not median
paired changes.

The slower ordinary-v9 medians from the preceding product-layout comparison
did not repeat under this partial control. That weakens a claim of a consistent
slowdown caused by call sharing, but does not isolate binary placement as the
cause or establish absence of regression. Schema helper placement, unwind data,
OS activity and CPU frequency remain uncontrolled. No build-layout change is
proposed from this small diagnostic series. The ordinary-v9 concern remains open
for comparable final candidate acceptance rather than repeating this exact series
without a new hypothesis. The delivery maintainer retains that follow-up while
prioritising the larger typed execution overhead.

#### Exact control runner and observations

The runner below uses the pinned local provenance.json created with the control
build. Its recorded hashes and verification results are described above; output
logs retain the full command arguments. The embedded rows omit only those
redundant machine-local argument paths.

```javascript
'use strict';
// Run from the checkout only after all builds/tests are idle. No warmups or exclusions.
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),cp=require('child_process');
const root=process.cwd(),control=path.join(root,'build/performance-remediation/call-layout-control');
const out='/tmp/panack-v9-call-layout-control';
const hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const expectedPins={before:'009324f5e2af8b3f55be458b0949f55ed230db29ec1736d95f087114dc78dcc0',after:'ab58a59022f6861e77205183ddff3444be6630b5c33c2896251d003e670b8ae8',compiler:'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8',provenance:'2472b9ce3c5dcc8e9768166a08994c697c7cf2baf4eb4cab9d059cfc13bd59b3',saved:'b751aa0ece81dfef8de6f6027cc85601471c2f63235c73328e2cdca1f79d22b0'};
const files={before:path.join(control,'before-padded-vm'),after:path.join(control,'after-vm'),compiler:path.join(root,'build/compiler/candidate.bc'),provenance:path.join(control,'provenance.json'),saved:'/tmp/panack-saved-repeated-comparison/provenance.json'};
function verifyPins(){for(const [name,file]of Object.entries(files))assert.equal(hash(file),expectedPins[name],`${name} pin changed`);}
verifyPins();
const provenance=JSON.parse(fs.readFileSync(files.provenance)),saved=JSON.parse(fs.readFileSync(files.saved));
const arrays=saved.fixtures.arrays;
assert.equal(arrays.repetitions,50);assert.equal(arrays.artifacts.v9.sha256,'dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad');
assert.equal(hash(arrays.artifacts.v9.file),arrays.artifacts.v9.sha256);
assert.equal(provenance.sourceRevision,'564065fd8169ed1a2d064b1b165348b844704616');
assert.equal(provenance.sharedTextAddressMismatches.length,0);assert.equal(provenance.sharedTextOnlySchemaBranchRelocations,true);
function verifySources(){
 const tree=cp.execFileSync('git',['-C',root,'ls-tree','-r','--full-tree',provenance.sourceRevision],{encoding:'utf8',maxBuffer:16*1024*1024});
 for(const line of tree.trim().split('\n')){const m=line.match(/^(\d+) blob ([a-f0-9]+)\t(.+)$/);assert(m);const p=path.join(control,'source',m[3]);const data=m[1]==='120000'?Buffer.from(fs.readlinkSync(p)):fs.readFileSync(p);assert.equal(crypto.createHash('sha1').update(`blob ${data.length}\0`).update(data).digest('hex'),m[2],`Pinned source changed: ${m[3]}`);}
}
verifySources();
fs.mkdirSync(out,{mode:0o700});
const report={kind:'partial-layout-control',sourceRevision:provenance.sourceRevision,pins:expectedPins,files,runnerSha256:hash(__filename),
 diagnosticBuildProvenance:provenance,rows:[],completed:false,rounds:4,warmups:0,excludedSamples:0,
 schedule:[['before','after'],['after','before'],['before','after'],['after','before']],
 limitations:provenance.limitations.filter(x=>!x.startsWith('No workload execution'))};
const save=()=>fs.writeFileSync(path.join(out,'report.json'),JSON.stringify(report,null,2)+'\n');save();
const env={...process.env,LC_ALL:'C'};for(const key of Object.keys(env))if(key.startsWith('PANACKELTY_')||key.startsWith('PANACK_PROBE_')||key.startsWith('VALIDATION_PROFILE_'))delete env[key];
const expectedCompiler=fs.readFileSync(files.compiler),sourceRoot=path.join(control,'source');
try{
 for(let round=1;round<=4;round++)for(const workload of ['arrays','compiler'])for(const variant of report.schedule[round-1]){
  verifyPins();assert.equal(hash(arrays.artifacts.v9.file),arrays.artifacts.v9.sha256);
  const id=`round-${round}-${workload}-${variant}`,output=path.join(out,id+'.bc');
  const artifact=workload==='compiler'?files.compiler:arrays.artifacts.v9.file;
  const args=['-l',files[variant],'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
  const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:path.join(sourceRoot,'src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:sourceRoot}:env;
  const r=cp.spawnSync('/usr/bin/time',args,{cwd:sourceRoot,env:runEnv,encoding:'utf8',timeout:300000,maxBuffer:32*1024*1024});
  fs.writeFileSync(path.join(out,id+'.stdout'),r.stdout||'');fs.writeFileSync(path.join(out,id+'.time'),r.stderr||'');
  assert.ifError(r.error);assert.equal(r.status,0,`${id}: ${r.stderr}`);
  if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler),`${id}: compiler output bytes differ`);}
  else assert.equal(r.stdout,arrays.expected,`${id}: saved arrays output differs`);
  const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins,`${id}: missing metrics`);
  const row={id,round,workload,variant,order:report.rows.length+1,wall:+t[1],user:+t[2],sys:+t[3],rssBytes:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact),outputSha256:workload==='compiler'?hash(output):crypto.createHash('sha256').update(r.stdout).digest('hex'),args};
  report.rows.push(row);save();console.log(JSON.stringify(row));
 }
 assert.equal(report.rows.length,16);verifyPins();verifySources();report.completed=true;save();
}catch(error){report.failure={message:error.message,stack:error.stack};save();throw error;}
```

```jsonl
{"id":"round-1-arrays-before","round":1,"workload":"arrays","variant":"before","order":1,"wall":1.05,"user":0.71,"sys":0,"rssBytes":28049408,"instructions":19344498255,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-1-arrays-after","round":1,"workload":"arrays","variant":"after","order":2,"wall":0.98,"user":0.71,"sys":0,"rssBytes":28262400,"instructions":19340311122,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-1-compiler-before","round":1,"workload":"compiler","variant":"before","order":3,"wall":20.45,"user":20.1,"sys":0.16,"rssBytes":547520512,"instructions":447513239862,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-1-compiler-after","round":1,"workload":"compiler","variant":"after","order":4,"wall":20.56,"user":20.19,"sys":0.18,"rssBytes":548929536,"instructions":447548397107,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-2-arrays-after","round":2,"workload":"arrays","variant":"after","order":5,"wall":0.69,"user":0.68,"sys":0,"rssBytes":27475968,"instructions":19355212141,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-2-arrays-before","round":2,"workload":"arrays","variant":"before","order":6,"wall":0.7,"user":0.69,"sys":0,"rssBytes":27279360,"instructions":19355168980,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-2-compiler-after","round":2,"workload":"compiler","variant":"after","order":7,"wall":20.13,"user":19.8,"sys":0.21,"rssBytes":548356096,"instructions":447421653592,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-2-compiler-before","round":2,"workload":"compiler","variant":"before","order":8,"wall":20.86,"user":20.41,"sys":0.17,"rssBytes":550912000,"instructions":447476986302,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-3-arrays-before","round":3,"workload":"arrays","variant":"before","order":9,"wall":0.7,"user":0.69,"sys":0,"rssBytes":27066368,"instructions":19335433459,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-3-arrays-after","round":3,"workload":"arrays","variant":"after","order":10,"wall":0.69,"user":0.68,"sys":0,"rssBytes":27082752,"instructions":19351127682,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-3-compiler-before","round":3,"workload":"compiler","variant":"before","order":11,"wall":19.38,"user":19.21,"sys":0.1,"rssBytes":548782080,"instructions":447296641640,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-3-compiler-after","round":3,"workload":"compiler","variant":"after","order":12,"wall":19.21,"user":19.07,"sys":0.1,"rssBytes":548470784,"instructions":447258422444,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-4-arrays-after","round":4,"workload":"arrays","variant":"after","order":13,"wall":0.68,"user":0.67,"sys":0,"rssBytes":27115520,"instructions":19335568827,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-4-arrays-before","round":4,"workload":"arrays","variant":"before","order":14,"wall":0.68,"user":0.67,"sys":0,"rssBytes":27164672,"instructions":19350294635,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad","outputSha256":"88919a326464477cc583cec0462b34aaea0ee6c36b91f0f9d82b80d136ebef0d"}
{"id":"round-4-compiler-after","round":4,"workload":"compiler","variant":"after","order":15,"wall":19.48,"user":19.29,"sys":0.12,"rssBytes":550502400,"instructions":447312212700,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"round-4-compiler-before","round":4,"workload":"compiler","variant":"before","order":16,"wall":19.58,"user":19.37,"sys":0.13,"rssBytes":548962304,"instructions":447361612963,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8","outputSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```

## GI#789 controlled v9 follow-up, 10 December 2026

This follow-up checks whether the ordinary-v9 timing concern from the
[live call-contract checkpoint](#gi789-live-call-contract-sharing-10-december-2026)
repeats with more balanced, adjacent pairs. Product code is unchanged at
1d8bcb45. The delivery maintainer retains responsibility for the unresolved
performance concern and its disposition.

The exact before/after binaries, saved artifacts, compiler source and build
configuration are unchanged from that checkpoint. Before SHA-256 is
`585c80c5b7626ade190adcfd782fad5fe60159c2e3befa7a61b327508028323c`; after is
`94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80`. The runner asserts both pins and all input hashes.
Eight measured rounds alternate after/before and before/after, four of each,
with each workload pair adjacent. Six initial warm-ups are checked and recorded
separately from the 48 measured observations. No observations are discarded.
All runtime stdout and emitted compiler bytes match their expected output.

Measurements run serially without concurrent project builds, tests or other
benchmarks. OS activity, CPU frequency and binary code placement remain
uncontrolled. Wall time has 0.01-second precision. The tree and array workloads
retain their original 10/50 in-process repeats. There is no historical arm or
v10 measurement in this follow-up, and these observations are not pooled with
the preceding series. Medians for eight observations average the middle two.

| Workload | VM | Wall median (range), s | User median, s | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.755 (1.70–1.80) | 1.730 | 62.55 | 42454985425.5 |
| retention | after9 | 1.715 (1.61–1.78) | 1.695 | 62.55 | 42490835480 |
| arrays | before9 | 0.700 (0.65–0.74) | 0.690 | 25.97 | 19273357591 |
| arrays | after9 | 0.710 (0.67–0.79) | 0.700 | 26.01 | 19268945575.5 |
| compiler | before9 | 19.555 (19.18–20.18) | 19.295 | 524.02 | 446436534185.5 |
| compiler | after9 | 19.770 (18.65–20.72) | 19.470 | 523.55 | 446396741413.5 |

Changes below are ratios of medians, not medians of paired changes. Positive
means the candidate is slower or uses more instructions.

| Workload | Wall change | User change | Instruction change | Paired wall deltas, rounds 1–8 (s) |
| --- | --- | --- | --- | --- |
| retention | -2.28% | -2.02% | 0.08% | -0.10, -0.05, -0.08, 0.00, -0.05, +0.01, -0.02, +0.03 |
| arrays | 1.43% | 1.45% | -0.02% | +0.02, +0.01, 0.00, -0.02, -0.01, +0.07, +0.01, +0.03 |
| compiler | 1.10% | 0.91% | -0.01% | -0.90, +1.29, +0.01, -0.47, -0.67, +0.61, +0.75, +0.65 |

The earlier tree slowdown did not repeat: five pairs improve, two worsen and
one ties. Arrays worsen in five pairs, improve in two and tie in one; compiler
pairs worsen in five and improve in three. Array and compiler slower medians
therefore remain a concern, despite overlapping ranges and mixed pair directions.
Instruction medians differ by less than 0.1% and RSS medians remain close; neither
establishes that elapsed-time changes are harmless. This is not a statistical
significance result or evidence of a particular cause.

Ordinary v9 calls bypass call-contract creation, but that does not rule out an
effect from changed binary placement. The proposed disposition remains to retain
the reviewed optimisation on the development branch while withholding performance
acceptance and default-v10 promotion. The next v9 investigation should separate
run-to-run variation from binary placement using a matched-layout control, before
assigning the difference to call sharing or dismissing it. Updated typed profiles
will guide the next product experiment. Canonical full acceptance remains pending.
This evidence-only update changes no product behaviour or website claim.

### Updated typed compiler diagnostic

After all timing runs completed, a separate execution of the pinned v10 compiler
under the candidate VM was sampled every 10 ms, starting three seconds after
launch and requesting 30 seconds. The process completed normally and emitted
compiler bytes identical to the validated v9 candidate. This is a partial-run
diagnostic, not timing evidence or a directly comparable before/after profile.

The report contains 1,628 main-thread sampled stacks. Collapsed top-of-stack
counts include 403 in vm_execution_advance, 161 in release, 38 in new_handle,
31 in vm_schema_resolve, 24 in frame_push_typed, 24 in structural_check and
21 in schema_graph_order. These counts do not predict an optimisation's speedup.
The main interpreter and value/allocation paths remain material; typed function
lookup is a bounded candidate rather than an explanation of the whole gap.

Source inspection confirms that frame_push_typed linearly finds a supplied
Function pointer in the program table. An experiment can use the existing
verified-name lookup, require exact pointer identity with the returned member,
and retain the existing fallback when ordering is unverified. Never subtract an
unvalidated incoming pointer. The O(1) contract identity check in frame_push_closed
protects ownership and should remain. Any experiment needs foreign-pointer,
unknown-name, table-boundary, generic, closure and async coverage plus paired
measurements. No such product change is part of this checkpoint.

Raw profile: /tmp/panack-current-typed-profile/sample.txt, SHA-256
`9a1a7a67e4d01c09557c1d1ec57184be383d62ffe0a81934e8dd11faeda59be7`.
Profile provenance is retained alongside it. Exact diagnostic runner:

```javascript
const fs=require('fs'),assert=require('assert/strict'),crypto=require('crypto'),{spawn}=require('child_process');
const root=process.cwd(),out='/tmp/panack-current-typed-profile';fs.mkdirSync(out);
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const vm=root+'/build/performance-remediation/call-sharing-vm',artifact=root+'/build/probes/production-typed-compiler.bc';
assert.equal(hash(vm),'94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80');assert.equal(hash(artifact),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];Object.assign(env,{PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root});
const child=spawn(vm,['run',artifact,'compile','src/compiler/main.panack','-o',out+'/profile.bc'],{env,stdio:['ignore','pipe','pipe']});let stdout='',stderr='',samplerDone;
child.stdout.on('data',d=>stdout+=d);child.stderr.on('data',d=>stderr+=d);
const timer=setTimeout(()=>{const sampler=spawn('/usr/bin/sample',[String(child.pid),'30','10','-file',out+'/sample.txt'],{stdio:['ignore','pipe','pipe']});let log='';sampler.stdout.on('data',d=>log+=d);sampler.stderr.on('data',d=>log+=d);samplerDone=new Promise(resolve=>sampler.on('close',code=>{fs.writeFileSync(out+'/sampler.log',log);resolve(code);}));},3000);
child.on('close',async code=>{clearTimeout(timer);assert.equal(code,0,stderr);assert.equal(stdout,`wrote ${out}/profile.bc\n`);assert(fs.readFileSync(out+'/profile.bc').equals(fs.readFileSync(root+'/build/compiler/candidate.bc')));assert(samplerDone);const sampleExit=await samplerDone;fs.writeFileSync(out+'/provenance.json',JSON.stringify({vmSha256:hash(vm),artifactSha256:hash(artifact),outputSha256:hash(out+'/profile.bc'),sampleExit},null,2));fs.unlinkSync(out+'/profile.bc');console.log('Profile complete; compiler output identical; sample exit '+sampleExit);});
```

### Reproduction and complete observations

Run the following saved runner from the core checkout with the pinned binaries
and artifacts available. The output directory must not exist. Local raw time
logs and JSON are retained in /tmp/panack-v9-call-sharing-control. The embedded
rows preserve wall/user/system time, RSS, instructions and artifact hashes for
all 54 launches, including warm-ups.

Runner SHA-256: `7f861dcd4f622bc43e910e25a9af47c12e434fe25c4041d94cc1ba4ec2f03cdb`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-v9-call-sharing-control';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/constructor-shared-vm'),after=path.resolve('build/performance-remediation/call-sharing-vm');
assert.equal(hash(before),'585c80c5b7626ade190adcfd782fad5fe60159c2e3befa7a61b327508028323c');
assert.equal(hash(after),'94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=0;round<=8;round++)for(const workload of ['retention','arrays','compiler'])for(const variant of (round%2===0?['before9','after9']:['after9','before9'])){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,warmup:round===0,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

```jsonl
{"id":"0-before9-retention","warmup":true,"round":0,"variant":"before9","workload":"retention","wall":1.67,"user":1.63,"sys":0.01,"rss":65585152,"instructions":42449408078,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-after9-retention","warmup":true,"round":0,"variant":"after9","workload":"retention","wall":1.67,"user":1.65,"sys":0.01,"rss":65552384,"instructions":42472407260,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"0-before9-arrays","warmup":true,"round":0,"variant":"before9","workload":"arrays","wall":0.65,"user":0.64,"sys":0,"rss":31768576,"instructions":19278131398,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-after9-arrays","warmup":true,"round":0,"variant":"after9","workload":"arrays","wall":0.7,"user":0.68,"sys":0,"rss":33390592,"instructions":19285977389,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"0-before9-compiler","warmup":true,"round":0,"variant":"before9","workload":"compiler","wall":18.36,"user":18.12,"sys":0.14,"rss":545914880,"instructions":446309215961,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"0-after9-compiler","warmup":true,"round":0,"variant":"after9","workload":"compiler","wall":18.71,"user":18.43,"sys":0.14,"rss":541425664,"instructions":446475546669,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-after9-retention","warmup":false,"round":1,"variant":"after9","workload":"retention","wall":1.61,"user":1.6,"sys":0.01,"rss":65552384,"instructions":42462045078,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-before9-retention","warmup":false,"round":1,"variant":"before9","workload":"retention","wall":1.71,"user":1.69,"sys":0.01,"rss":65568768,"instructions":42435920654,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"1-after9-arrays","warmup":false,"round":1,"variant":"after9","workload":"arrays","wall":0.67,"user":0.66,"sys":0,"rss":27262976,"instructions":19272003479,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-before9-arrays","warmup":false,"round":1,"variant":"before9","workload":"arrays","wall":0.65,"user":0.65,"sys":0,"rss":27115520,"instructions":19271108203,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"1-after9-compiler","warmup":false,"round":1,"variant":"after9","workload":"compiler","wall":18.65,"user":18.4,"sys":0.15,"rss":554287104,"instructions":446203054942,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"1-before9-compiler","warmup":false,"round":1,"variant":"before9","workload":"compiler","wall":19.55,"user":19.31,"sys":0.14,"rss":549666816,"instructions":446463815893,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-before9-retention","warmup":false,"round":2,"variant":"before9","workload":"retention","wall":1.75,"user":1.73,"sys":0.01,"rss":65585152,"instructions":42618451717,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-after9-retention","warmup":false,"round":2,"variant":"after9","workload":"retention","wall":1.7,"user":1.68,"sys":0,"rss":65552384,"instructions":42462447839,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"2-before9-arrays","warmup":false,"round":2,"variant":"before9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":27115520,"instructions":19271115164,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-after9-arrays","warmup":false,"round":2,"variant":"after9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27279360,"instructions":19270390495,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"2-before9-compiler","warmup":false,"round":2,"variant":"before9","workload":"compiler","wall":19.43,"user":19.19,"sys":0.15,"rss":557056000,"instructions":446444700892,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"2-after9-compiler","warmup":false,"round":2,"variant":"after9","workload":"compiler","wall":20.72,"user":19.99,"sys":0.26,"rss":553861120,"instructions":446878637746,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-after9-retention","warmup":false,"round":3,"variant":"after9","workload":"retention","wall":1.72,"user":1.7,"sys":0.01,"rss":65585152,"instructions":42477161940,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-before9-retention","warmup":false,"round":3,"variant":"before9","workload":"retention","wall":1.8,"user":1.76,"sys":0.02,"rss":65617920,"instructions":42459328051,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"3-after9-arrays","warmup":false,"round":3,"variant":"after9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":27262976,"instructions":19277806068,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-before9-arrays","warmup":false,"round":3,"variant":"before9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":27574272,"instructions":19263775499,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"3-after9-compiler","warmup":false,"round":3,"variant":"after9","workload":"compiler","wall":19.57,"user":19.12,"sys":0.18,"rss":547667968,"instructions":446324214721,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"3-before9-compiler","warmup":false,"round":3,"variant":"before9","workload":"compiler","wall":19.56,"user":19.28,"sys":0.18,"rss":549273600,"instructions":446441681206,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-before9-retention","warmup":false,"round":4,"variant":"before9","workload":"retention","wall":1.71,"user":1.69,"sys":0.01,"rss":65601536,"instructions":42628666124,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-after9-retention","warmup":false,"round":4,"variant":"after9","workload":"retention","wall":1.71,"user":1.68,"sys":0.02,"rss":65568768,"instructions":42874993253,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"4-before9-arrays","warmup":false,"round":4,"variant":"before9","workload":"arrays","wall":0.74,"user":0.72,"sys":0,"rss":27115520,"instructions":19277851196,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-after9-arrays","warmup":false,"round":4,"variant":"after9","workload":"arrays","wall":0.72,"user":0.71,"sys":0,"rss":27394048,"instructions":19291047489,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"4-before9-compiler","warmup":false,"round":4,"variant":"before9","workload":"compiler","wall":20.18,"user":19.79,"sys":0.22,"rss":546275328,"instructions":446431387165,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"4-after9-compiler","warmup":false,"round":4,"variant":"after9","workload":"compiler","wall":19.71,"user":19.42,"sys":0.18,"rss":548945920,"instructions":446310822084,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"5-after9-retention","warmup":false,"round":5,"variant":"after9","workload":"retention","wall":1.71,"user":1.69,"sys":0.01,"rss":65585152,"instructions":42479827314,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"5-before9-retention","warmup":false,"round":5,"variant":"before9","workload":"retention","wall":1.76,"user":1.73,"sys":0.01,"rss":65585152,"instructions":42598083035,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"5-after9-arrays","warmup":false,"round":5,"variant":"after9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27279360,"instructions":19261438045,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"5-before9-arrays","warmup":false,"round":5,"variant":"before9","workload":"arrays","wall":0.72,"user":0.71,"sys":0,"rss":31752192,"instructions":19281153490,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"5-after9-compiler","warmup":false,"round":5,"variant":"after9","workload":"compiler","wall":19.38,"user":19.09,"sys":0.19,"rss":544079872,"instructions":446547666239,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"5-before9-compiler","warmup":false,"round":5,"variant":"before9","workload":"compiler","wall":20.05,"user":19.63,"sys":0.22,"rss":543997952,"instructions":446426858438,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"6-before9-retention","warmup":false,"round":6,"variant":"before9","workload":"retention","wall":1.76,"user":1.74,"sys":0.01,"rss":65552384,"instructions":42448625885,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"6-after9-retention","warmup":false,"round":6,"variant":"after9","workload":"retention","wall":1.77,"user":1.72,"sys":0.02,"rss":65585152,"instructions":42501843646,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"6-before9-arrays","warmup":false,"round":6,"variant":"before9","workload":"arrays","wall":0.72,"user":0.7,"sys":0.01,"rss":27492352,"instructions":19286976597,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"6-after9-arrays","warmup":false,"round":6,"variant":"after9","workload":"arrays","wall":0.79,"user":0.79,"sys":0,"rss":27262976,"instructions":19262027197,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"6-before9-compiler","warmup":false,"round":6,"variant":"before9","workload":"compiler","wall":20,"user":19.68,"sys":0.19,"rss":548831232,"instructions":446542725616,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"6-after9-compiler","warmup":false,"round":6,"variant":"after9","workload":"compiler","wall":20.61,"user":20.2,"sys":0.22,"rss":552566784,"instructions":446469268106,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"7-after9-retention","warmup":false,"round":7,"variant":"after9","workload":"retention","wall":1.78,"user":1.75,"sys":0.02,"rss":65601536,"instructions":42888646758,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"7-before9-retention","warmup":false,"round":7,"variant":"before9","workload":"retention","wall":1.8,"user":1.77,"sys":0.01,"rss":65585152,"instructions":42450642800,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"7-after9-arrays","warmup":false,"round":7,"variant":"after9","workload":"arrays","wall":0.71,"user":0.7,"sys":0,"rss":27099136,"instructions":19261621108,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"7-before9-arrays","warmup":false,"round":7,"variant":"before9","workload":"arrays","wall":0.7,"user":0.69,"sys":0,"rss":27115520,"instructions":19275600018,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"7-after9-compiler","warmup":false,"round":7,"variant":"after9","workload":"compiler","wall":20.04,"user":19.69,"sys":0.18,"rss":547962880,"instructions":446511551109,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"7-before9-compiler","warmup":false,"round":7,"variant":"before9","workload":"compiler","wall":19.29,"user":19.05,"sys":0.14,"rss":552992768,"instructions":446219173415,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"8-before9-retention","warmup":false,"round":8,"variant":"before9","workload":"retention","wall":1.7,"user":1.68,"sys":0.01,"rss":65568768,"instructions":42428662696,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"8-after9-retention","warmup":false,"round":8,"variant":"after9","workload":"retention","wall":1.73,"user":1.71,"sys":0.01,"rss":65617920,"instructions":42810232773,"artifactSha256":"78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797"}
{"id":"8-before9-arrays","warmup":false,"round":8,"variant":"before9","workload":"arrays","wall":0.69,"user":0.68,"sys":0,"rss":27344896,"instructions":19261505432,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"8-after9-arrays","warmup":false,"round":8,"variant":"after9","workload":"arrays","wall":0.72,"user":0.71,"sys":0,"rss":27344896,"instructions":19267500656,"artifactSha256":"dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad"}
{"id":"8-before9-compiler","warmup":false,"round":8,"variant":"before9","workload":"compiler","wall":19.18,"user":18.87,"sys":0.15,"rss":553435136,"instructions":446427179971,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
{"id":"8-after9-compiler","warmup":false,"round":8,"variant":"after9","workload":"compiler","wall":19.83,"user":19.52,"sys":0.17,"rss":549011456,"instructions":446292354578,"artifactSha256":"dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8"}
```

## GI#789 live call-contract sharing, 10 December 2026

Nongeneric call environments now share an existing immutable instance while a
frame or closure retains it. Recursive calls previously allocated and resolved
the same parameter/result metadata repeatedly. The owner holds only weak lookup
slots, so no call stays alive solely for future reuse. A sequential call without
an overlapping frame or closure still constructs a fresh environment.

The slot key is the validated function-table position, not its potentially sparse
executable ID. Creation retains the original output, owner, closed-budget,
function, binder-count and argument-owner checks before looking for a live call.
A hit uses saturating call retain and adds no owner/type reference or metadata
charge. Publication happens only after every parameter and result resolves.
Final release clears the slot only if it still identifies that call, before
releasing child handles and the owner. Partial failure therefore cannot publish
a usable environment or clear another live one. Generic calls are unchanged.

VMSchemaCall contains immutable contract/type metadata and a reference count;
invocation values remain in frames and closures. Argument, capture and result
checks still execute on every relevant call. Existing schema pointer-identity
shortcuts can avoid comparison work for shared compound types, so a former
work-limit failure may now succeed by doing less work. Configured limits and
actual value, collection, guard and ownership checks are unchanged. Existing
aggregate-work test fixtures and assertions did not need adjustment.

The owning-thread requirement is unchanged; there is no global or cross-owner
cache and no new synchronisation. On this arm64 build the owner grows from 360
to 368 bytes, alignment 8 unchanged, plus 8 bytes per function-table slot in its
existing charged allocation. At 4,096 functions the slots occupy 32 KiB.
Even zero-function owners include the additional pointer. No allocation is added
for the index itself, and VMSchemaCall and Value layouts are unchanged. This is
a bounded metadata-cost trade-off, not a claim that every owner uses less memory.

### Validation and evidence scope

New schema cases cover sparse IDs 7/257/4095, separate functions and owners,
unchanged distinct generic calls, validation before warm reuse, closed-budget
rejection, overlapping references, owner-first teardown, final-release eviction
and recreation. Every quota byte from one below owner admission through complete
call construction is checked, including a successful hit at an exhausted quota.
The allocation preflight sweeps construction of both compound parameters and the
result, checks owner-only rollback, retries on the same owner, verifies that warm
hits make no allocation attempt, and restores the allocator baseline after release.
Reference-count saturation follows the existing checked retain helper and was
inspected; it was not stress-tested with SIZE_MAX live references.

Normal and ASan/UBSan schema checks, full native module suites and the default
fault sweeps pass. Each default sweep reports 7,192 allocation failures; the new
call-sharing preflight additionally exercises every call/parameter/result
allocation site and its retry path. Native snapshot normal/fault checks, the
complete make typed-execution-check target, policy and browser-runtime bundle
checks also pass. Existing snapshots, closures, queues, async calls and source-free
worker execution retain their regression coverage. Full sanitizer sweeps use
detect_leaks=0 and halt_on_error=1, with injected allocator baselines checking
cleanup. Independent design, code and regression reviews found no actionable
issues. Final evidence review verified all 36 observations, calculations, hashes,
reproduction commands and programme consistency with no outstanding findings.
Documentation and local-link checks pass. Canonical bootstrap/full acceptance and explicit performance
acceptance remain open; no seed, release or default-v10 promotion occurs here.
There is no website impact because this changes internal metadata reuse only.

The earlier retained-tree diagnostic profile and a caller audit identify repeated
call setup as a concrete source of work. Those sampled stacks use the older
core-sharing binary and are not timing evidence for this candidate. This series
instead compares the immediately preceding constructor-shared VM at a5de5b9c,
SHA-256 `585c80c5b7626ade190adcfd782fad5fe60159c2e3befa7a61b327508028323c`, with the new VM retained as
build/performance-remediation/call-sharing-vm, SHA-256
`94b5f9fdd78072a892a98e86be3b7d060f3c6f9fe7f8fef5612ee9bb60d38a80`.

### Paired measurements

The saved 10-body retention and 50-body array programs are unchanged from the
[earlier workload report](#gi789-cached-builds-and-saved-workloads-10-december-2026),
including its source/artifact hashes and exact output checks. They are in-process
workloads with shared allocator/schema-owner lifetimes, not independent launches.
The same saved v9 and v10 compilers run full self-compilation; both emit identical
v9 output equal byte for byte to the validated candidate. Compiler source and
artifacts are unchanged. Three rotated rounds compare before9/after9/before10/
after10 for each workload: 36 observations, including 12 checked compiler outputs.

Hardware, default-O2 build, libraries and toolchain are unchanged. All checks
finish before the serial measurements start; no other project tests, builds or
benchmarks run alongside them. OS caches, CPU frequency and desktop activity are
uncontrolled. There is no application compilation cache or historical arm in
this series. Three observations support exploratory local comparisons, not
statistical confidence, portable guarantees or a causal explanation for every
change. Ordinary v9 never executes the new call-sharing path; code placement and
measurement effects may change its timing independently.

| Workload | Variant | Wall median (range), seconds | User median | Peak RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.67 (1.67–1.74) | 1.66 | 62.52 | 42438736347 |
| retention | after9 | 1.71 (1.66–1.98) | 1.68 | 62.53 | 42851426835 |
| retention | before10 | 2.34 (2.32–2.35) | 2.32 | 62.64 | 62406426707 |
| retention | after10 | 2.06 (2.03–2.10) | 2.04 | 62.61 | 54875477844 |
| arrays | before9 | 0.69 (0.67–0.70) | 0.68 | 26.05 | 19272204448 |
| arrays | after9 | 0.70 (0.68–0.73) | 0.69 | 26.00 | 19261900219 |
| arrays | before10 | 0.84 (0.84–0.86) | 0.84 | 26.09 | 23848154821 |
| arrays | after10 | 0.84 (0.84–0.85) | 0.83 | 26.08 | 23850541143 |
| compiler | before9 | 19.27 (18.73–19.86) | 19.02 | 520.13 | 446452387858 |
| compiler | after9 | 19.64 (18.91–19.82) | 19.28 | 520.58 | 446439367125 |
| compiler | before10 | 23.67 (23.21–24.08) | 23.43 | 519.55 | 526457742673 |
| compiler | after10 | 23.38 (22.77–23.62) | 23.11 | 520.27 | 517181060762 |

Typed retained-tree median wall time falls from 2.34 to 2.06s (12.0%), with
user time and retired instructions each down 12.1%. All three typed tree pairs
improve and their wall ranges do not overlap. Compiler v10 median time falls
23.67 to 23.38s (1.2%), user time falls 1.4% and instructions fall 1.8%; all
three pairs improve, but the aggregate wall ranges overlap. Typed arrays retain
a 0.84s median and near-identical instructions. This supports the overlapping-call
mechanism without suggesting that all calls or applications benefit equally.

Ordinary-v9 wall medians rise 2.4% for trees, 1.4% for arrays and 1.9% for the
compiler, with overlapping ranges. Tree and compiler pairs move in both
directions; array pairs are slower or tied. V9 tree instructions rise 1.0%,
while array/compiler instruction counts are near unchanged. These results
are retained as an unresolved concern; the fact that v9 skips sharing does not
establish that the whole candidate has no v9 performance effect. RSS medians
remain close in this series, without a general memory-improvement claim.

Current typed execution still takes 20.5% longer than v9 for these repeated trees,
20.0% for arrays and 19.0% for compiler self-compilation. Earlier historical and
candidate series remain separate evidence, not a pooled cumulative speedup.
The delivery maintainer retains GI#789/RM#123 ownership of ordinary-v9 time/RSS
attribution and remaining typed costs. The next action is controlled ordinary-v9
comparison and updated profiles of residual call setup, validation and allocation.
The proposed disposition is to retain the reviewed live-contract reuse on the
development branch, while withholding performance acceptance and promotion.
Broader application/cache and worker-scaling acceptance, final canonical bootstrap/
full checks and the owner's explicit acceptance remain required.

### Raw observations and reproduction

Rows preserve execution order. Times are seconds; RSS is bytes. Peak RSS is never
divided by the in-process repetition count. The exact runner pins the inputs,
checks all outputs and records the VM hashes before and after the series.

```csv
id,wall,user,sys,rss,instructions,artifactSha256
1-before9-retention,1.67,1.64,0.01,65617920,42598658438,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
1-before9-arrays,0.69,0.68,0,28360704,19280014241,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
1-before9-compiler,19.27,19.02,0.13,546881536,446274201903,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
1-after9-retention,1.98,1.75,0.01,65568768,42869668654,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
1-after9-arrays,0.73,0.73,0,27279360,19261900219,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
1-after9-compiler,19.82,19.54,0.2,547586048,446439367125,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
1-before10-retention,2.35,2.32,0.02,65716224,62412948491,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
1-before10-arrays,0.84,0.83,0,27492352,23846692738,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
1-before10-compiler,24.08,23.74,0.19,552534016,526457742673,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
1-after10-retention,2.06,2.04,0.01,65683456,54575767460,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
1-after10-arrays,0.84,0.83,0,27639808,23863867663,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
1-after10-compiler,23.62,23.25,0.23,544915456,517181060762,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
2-after10-retention,2.1,2.08,0.01,65650688,55067110917,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
2-after10-arrays,0.85,0.84,0,27344896,23850541143,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
2-after10-compiler,23.38,23.11,0.19,546406400,517145558193,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
2-before10-retention,2.34,2.32,0.01,65650688,62258555231,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
2-before10-arrays,0.86,0.85,0,27361280,23848154821,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
2-before10-compiler,23.67,23.43,0.15,543391744,526641816324,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
2-after9-retention,1.71,1.68,0.01,65585152,42480270633,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
2-after9-arrays,0.68,0.67,0,27262976,19276947553,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
2-after9-compiler,19.64,19.28,0.21,545865728,446776717466,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
2-before9-retention,1.74,1.72,0.01,65552384,42438736347,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
2-before9-arrays,0.67,0.67,0,27312128,19260728082,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
2-before9-compiler,19.86,19.43,0.21,544915456,446456937121,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
3-before10-retention,2.32,2.31,0.01,65683456,62406426707,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
3-before10-arrays,0.84,0.84,0,27148288,23859668547,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
3-before10-compiler,23.21,22.97,0.15,544784384,526175039931,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
3-after10-retention,2.03,2.01,0.01,65650688,54875477844,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
3-after10-arrays,0.84,0.83,0,27328512,23843850410,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
3-after10-compiler,22.77,22.5,0.15,545538048,517222628128,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
3-after9-retention,1.66,1.65,0,65568768,42851426835,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
3-after9-arrays,0.7,0.69,0,27115520,19256688941,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
3-after9-compiler,18.91,18.7,0.13,542212096,446195089980,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
3-before9-retention,1.67,1.66,0.01,65552384,42435237879,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
3-before9-arrays,0.7,0.69,0,27131904,19272204448,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
3-before9-compiler,18.73,18.53,0.12,545390592,446452387858,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
```

Save the runner as /tmp/panack-call-sharing-pairs.cjs and run it from the checkout
with the pinned inputs and a fresh output directory. It reuses the prepared
saved-program provenance from the earlier workload report. This is informational
reproduction evidence, not a new test-suite entry point.

Runner SHA-256: `09608e882e6dd57b52d6cce6b84334026164cc75bb95d1c68699bd521af439c2`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-call-sharing-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/constructor-shared-vm'),after=path.resolve('build/performance-remediation/call-sharing-vm');
assert.equal(hash(before),'585c80c5b7626ade190adcfd782fad5fe60159c2e3befa7a61b327508028323c');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=1;round<=3;round++)for(const variant of [['before9','after9','before10','after10'],['after10','before10','after9','before9'],['before10','after10','after9','before9']][round-1])for(const workload of ['retention','arrays','compiler']){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

## GI#789 constructor operand scratch, 10 December 2026

Record and variant construction now uses a fixed eight-pointer local operand
buffer, retaining the existing calloc path above eight members. Both typed and
legacy constructors benefit. Each operand is assigned in the original reverse
pop order, including NULL on underflow, before any read. Constructors still
validate and retain/copy members into their own storage synchronously; the local
array never escapes. Child release is unchanged and only heap scratch is freed.
Zero-member construction reads no scratch slots and needs no temporary allocation.
All four opcodes share the construction block; the legacy variant branch keeps
its original error precedence after operand underflow.

This removes one temporary allocation/free pair per small construction. It does
not change retained Value layout, schema validation, accounting, work limits,
field/payload ordering or bytecode. The buffer is bounded at 64 bytes on this
arm64 host and is local to dispatch, not a new heap cache or per-value field.
No variable-length array or borrowed frame-stack storage is introduced.

### Diagnostic evidence and checks

Four source-free diagnostic runs use the prior core-sharing binary, with exact
output checks. They derive from the same pinned fixtures as the [earlier workload report](#gi789-cached-builds-and-saved-workloads-10-december-2026), repeating the complete retention body 100 times and the array
body 1,000 times in one process. This changes process/schema-owner and allocator
lifetimes and amortises startup. These longer programs are used only for sampling,
not substituted into the before/after timing series.

/usr/bin/sample starts 500ms after process launch, requests 30 seconds at 10ms,
and finishes when each process exits. The table gives main-thread stack counts
and selected top-of-stack counts for _xzm_xzone_malloc_tiny, _xzm_free and
vm_execution_advance. Different execution windows mean these counts
are not directly comparable elapsed-time measurements. Allocation and release
are prominent in both formats; the audit identifies the removable constructor
scratch specifically, without attributing every allocator sample to that scratch.

| Workload/format | Sampled stacks | Tiny allocation | Allocator free | Dispatch |
| --- | --- | --- | --- | --- |
| retention/v9 | 1564 | 190 | 265 | 309 |
| retention/v10 | 2182 | 251 | 335 | 338 |
| arrays/v9 | 1430 | 208 | 296 | 102 |
| arrays/v10 | 1668 | 237 | 301 | 134 |

The new native fault cases cover all four constructor kinds at 0, 1, 8, 9 and
16 members, plus runtime underflow at every nonzero size: 36 configurations.
They verify order, field names, schema stamps, retained references, allocation
rollback and complete schema-budget restoration. The focused constructors mode
is also part of the default suite. It passes normally and under ASan/UBSan.
The complete native module suite and all 7,192 reached allocation failures pass;
the full failure sweep also passes under ASan/UBSan. The earlier 6,239-site total
is not directly comparable because this batch adds constructor cases while
removing allocations. No existing failure assertion or validation is weakened.

The first candidate (49e9984a...) passed the complete make typed-execution-check
target, native modules, both full fault sweeps, policy and browser-bundle checks.
After consolidating dispatch, the final candidate (585c80c5...) again passed the
native module suite, both complete 7,192-failure sweeps, focused constructors
normally and under ASan/UBSan, and saved-program constructor, variant, retained-tree
and large-array checks, plus the browser bundle. Existing complete typed-suite
results are reused for paths unaffected by consolidation. Sanitizer full sweeps
use detect_leaks=0 and halt_on_error=1; injected allocator baselines check cleanup.
Independent code and regression reviews found no actionable issues. Final evidence
review verified all 80 observations, calculations, hashes, reproduction scripts and
validation scope with no outstanding findings. Documentation and local-link checks
pass. Canonical bootstrap/
full acceptance remains pending for the settled programme batch. No default-v10
promotion, seed regeneration, stable installation or release occurs here.
Website impact: none, because this is internal allocation and dispatch work.

### Paired measurements

The before binary is the pinned 9d102c61 core-sharing checkpoint, SHA-256
`ddfe2a6235645a1ee119baf20e0662991e9f7bdc1af0509de1126cc1169e84e1`. The after binary is retained at
build/performance-remediation/constructor-shared-vm, SHA-256
`585c80c5b7626ade190adcfd782fad5fe60159c2e3befa7a61b327508028323c`.
Compiler source and the saved v9/v10 artifacts are unchanged from 988c8868.
The v9 compiler hash remains dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8;
the executed v10 compiler hash remains fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8.
Both emit identical v9 compiler output.

Three rotated rounds compare before9, after9, before10 and after10 on retained
trees, arrays and full compiler self-compilation. Saved workloads use the original
10-body retention and 50-body array wrappers and hashes recorded in the linked
workload report, not the longer diagnostic wrappers. Every saved run checks complete
expected output; all 12 compiler outputs equal the validated candidate bytes.
All 36 observations pass. Hardware, default-O2 flags and toolchain are unchanged.
Checks finish before timings start and no other project builds/tests/benchmarks
run alongside them. OS caches, desktop services and CPU frequency are uncontrolled.
There is no application compilation cache and no historical arm in this series.
Earlier historical comparisons remain separate evidence. Three rounds support
exploratory comparison, not statistical confidence or portable guarantees;
code placement may contribute alongside the eliminated allocation work.

| Workload | Variant | Wall median (range), seconds | User median | Peak RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| retention | before9 | 1.78 (1.77–1.80) | 1.76 | 62.61 | 44472900715 |
| retention | after9 | 1.76 (1.76–1.97) | 1.73 | 62.56 | 42598994013 |
| retention | before10 | 2.39 (2.37–2.43) | 2.35 | 62.64 | 63963014528 |
| retention | after10 | 2.35 (2.35–2.35) | 2.33 | 62.67 | 62409585763 |
| arrays | before9 | 0.76 (0.73–0.77) | 0.74 | 26.03 | 20534542645 |
| arrays | after9 | 0.70 (0.69–0.70) | 0.69 | 26.86 | 19280273030 |
| arrays | before10 | 0.91 (0.91–0.93) | 0.89 | 27.61 | 25163821030 |
| arrays | after10 | 0.88 (0.86–0.88) | 0.87 | 27.05 | 23862543040 |
| compiler | before9 | 20.42 (19.83–20.48) | 20.12 | 527.64 | 444063533634 |
| compiler | after9 | 20.45 (20.42–20.60) | 20.07 | 525.19 | 446386649136 |
| compiler | before10 | 24.90 (24.82–25.25) | 24.50 | 516.56 | 525782021528 |
| compiler | after10 | 24.59 (24.45–24.66) | 24.16 | 519.92 | 526496460897 |

Final v9/v10 tree wall medians fall 1.1%/1.7%; array medians fall 7.9%/3.3%.
Retired instructions fall 4.2%/2.4% for trees and 6.1%/5.2% for arrays. All typed
tree pairs and all array pairs improve; v9 trees retain one slower elapsed run.
The final compiler medians move 20.42 to 20.45s (+0.1%) for v9 and 24.90 to
24.59s (-1.2%) for v10. User medians move 20.12 to 20.07s and 24.50 to 24.16s,
while instruction medians rise 0.5% and 0.1%. The constructor allocation benefit
is supported for these runtime workloads; compiler speed remains inconclusive
across the initial and follow-up series. Do not claim general compiler acceleration
or that this experiment proves the absence of a regression. RSS varies and Value
size is unchanged; no general memory-reduction claim follows.

Current typed execution still takes 33.5% longer than v9 for repeated trees,
25.7% for arrays and 20.2% for compiler self-compilation in this final series.
The delivery maintainer retains the ordinary-v9 time/RSS and compiler instruction
concerns under GI#789/RM#123, with paired profiling of residual call-contract
construction, validation and allocation as the next action. The proposed disposition
is to retain this reviewed runtime allocation reduction on the development branch
while withholding performance acceptance and default-v10 promotion. Broader cache,
application and worker-scaling acceptance and final full validation remain open.

### Earlier candidate and compiler follow-up

The first candidate kept the legacy-variant and other constructor dispatch blocks
separate, giving each block the same eight-pointer local scratch and conditional
heap free. It is retained as constructor-vm, SHA-256
`49e9984a8a0a0c412d09604a95f16e69fc74d503be67bd3fb0babc071eb7ae23`. Its 36-run series found v9/v10 tree wall
medians down 3.3%/4.5% and arrays down 6.7%/4.4%. Compiler v9 fell 2.7%, but
v10 rose 1.2% (user time +0.2%, instructions -1.3%). That compiler concern
prompted an independent fixed eight-run comparison, ordered before/after,
after/before, after/before, before/after. Both series remain below; neither is
pooled with or replaced by the final shared-block measurements.

| First-candidate series | Variant | Wall median, seconds | User median | RSS median, MiB | Instructions median |
| --- | --- | --- | --- | --- | --- |
| initial compiler | before10 | 24.920 | 24.500 | 521.69 | 525679877546 |
| initial compiler | after10 | 25.220 | 24.550 | 521.31 | 519039909437 |
| balanced compiler | before10 | 24.935 | 24.490 | 524.80 | 525579409776 |
| balanced compiler | after10 | 25.055 | 24.470 | 515.62 | 519007791531 |

The balanced four-observation medians average the two middle values. They move
24.935 to 25.055s (+0.5%) elapsed, 24.49 to 24.47s (-0.1%) user, and reduce
instructions 1.3%. Two pairs improve and two worsen. These results leave compiler
speed uncertain. Disassembly of the original and first candidate shows the same
dispatch prologue stack reservation (0x4a0 plus saved registers); two source-local
arrays did not establish stack growth. Code placement, register allocation and
system effects remain possible contributors, not demonstrated causes.

The final revision consolidates all four constructor opcodes into one block,
removing duplicate allocation/pop/release code. The explicit legacy-variant
branch preserves its original construction/push failure precedence after operand
underflow; the other constructors retain their early-error release. Tests now
require the exact underflow diagnostic in all 16 non-fault underflow cases.
This is a reviewed simplification and a separately measured candidate, not proof
that source duplication caused the earlier compiler result.

The first full workload runner is identical to the final runner except that its
output directory is /tmp/panack-constructor-pairs and its after binary is
build/performance-remediation/constructor-vm. Its SHA-256 is
`d98fcf9d5d18a09f3766a7729582cd5cbe3d62f3984b2bc0e582b0f87466151b`.
The exact balanced follow-up runner is retained below.

#### First candidate, 36 observations

```csv
id,wall,user,sys,rss,instructions
1-before9-retention,1.78,1.75,0.02,65634304,44480565480
1-before9-arrays,0.75,0.74,0.01,30998528,20537225953
1-before9-compiler,20.52,20.14,0.25,542801920,444376067804
1-after9-retention,2.08,1.7,0.02,65601536,41950086180
1-after9-arrays,0.69,0.68,0,27295744,19118314604
1-after9-compiler,20.28,19.75,0.3,553009152,437812020719
1-before10-retention,2.43,2.4,0.02,65699840,63959391082
1-before10-arrays,0.91,0.89,0.01,30998528,25159693041
1-before10-compiler,24.92,24.5,0.25,547028992,525679877546
1-after10-retention,2.37,2.34,0.02,65732608,61774144750
1-after10-arrays,0.87,0.85,0.01,28884992,23740167070
1-after10-compiler,25.87,25.04,0.36,553680896,519141306943
2-after10-retention,2.3,2.26,0.02,65667072,61785333812
2-after10-arrays,0.87,0.85,0.01,27328512,23737000510
2-after10-compiler,24.82,24.37,0.29,545144832,518607421901
2-before10-retention,2.44,2.39,0.02,65748992,63959657717
2-before10-arrays,0.91,0.89,0.01,27361280,25159160815
2-before10-compiler,25.62,24.79,0.38,542654464,525736932071
2-after9-retention,1.74,1.71,0.02,65634304,42103236152
2-after9-arrays,0.7,0.68,0.01,27312128,19136975323
2-after9-compiler,20.25,19.8,0.29,549224448,437585687175
2-before9-retention,1.8,1.76,0.02,65617920,44145073397
2-before9-arrays,0.74,0.73,0.01,27328512,20540660551
2-before9-compiler,20.84,20.19,0.36,550879232,444959752845
3-before10-retention,2.39,2.35,0.02,65748992,63921952131
3-before10-arrays,0.94,0.91,0.01,30670848,25172505458
3-before10-compiler,24.88,24.38,0.32,548880384,525523411228
3-after10-retention,2.32,2.28,0.02,65732608,61739157945
3-after10-arrays,0.85,0.83,0.01,27312128,23735269038
3-after10-compiler,25.22,24.55,0.38,546635776,519039909437
3-after9-retention,1.73,1.69,0.02,65650688,41940560034
3-after9-arrays,0.73,0.7,0.01,30965760,19143528503
3-after9-compiler,22.01,21.19,0.41,553205760,438050241500
3-before9-retention,1.81,1.77,0.02,65585152,44111353524
3-before9-arrays,0.76,0.73,0.01,27836416,20540922652
3-before9-compiler,23.3,22.48,0.41,550813696,444465626021
```

#### First candidate, balanced compiler follow-up

```csv
id,wall,user,sys,rss,instructions
1-before10-compiler,24.47,24.02,0.27,544145408,525716439848
1-after10-compiler,25.29,24.71,0.35,542572544,519009455594
2-after10-compiler,25.44,24.74,0.34,533643264,518885136388
2-before10-compiler,24.87,24.44,0.28,548831232,525442379704
3-after10-compiler,24.82,24.23,0.33,538755072,519006127468
3-before10-compiler,25,24.54,0.3,552304640,525435937453
4-before10-compiler,25.37,24.81,0.32,551763968,525969226126
4-after10-compiler,24.62,24.06,0.33,543178752,519081438511
```

#### panack-constructor-compiler-followup.cjs

Runner SHA-256: `ca9d0552d12fd78dbbf8ed8a0ddd98d630a417091a50b3924f8f282ddeb2f007`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-constructor-compiler-followup';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/core-sharing-vm'),after=path.resolve('build/performance-remediation/constructor-vm');
assert.equal(hash(before),'ddfe2a6235645a1ee119baf20e0662991e9f7bdc1af0509de1126cc1169e84e1');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=1;round<=4;round++)for(const variant of [['before10','after10'],['after10','before10'],['after10','before10'],['before10','after10']][round-1])for(const workload of ['compiler']){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```



### Reproduction and raw observations

Wall/user/system values are seconds; RSS is bytes. Rows preserve execution order.

```csv
id,wall,user,sys,rss,instructions,artifactSha256
1-before9-retention,1.78,1.76,0.01,65650688,44480321503,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
1-before9-arrays,0.73,0.72,0,27295744,20531082909,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
1-before9-compiler,20.42,20.12,0.16,553271296,444040270966,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
1-after9-retention,1.97,1.74,0.01,65634304,42631055330,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
1-after9-arrays,0.69,0.68,0,27131904,19277576459,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
1-after9-compiler,20.42,20,0.19,555614208,446386649136,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
1-before10-retention,2.37,2.35,0.01,65667072,63944728730,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
1-before10-arrays,0.93,0.92,0,30064640,25161588758,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
1-before10-compiler,24.82,24.5,0.16,537935872,525782021528,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
1-after10-retention,2.35,2.33,0.01,65732608,62424265517,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
1-after10-arrays,0.88,0.87,0,30851072,23870097535,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
1-after10-compiler,24.45,24.05,0.18,544866304,526496460897,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
2-after10-retention,2.35,2.33,0.01,65683456,62409585763,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
2-after10-arrays,0.88,0.87,0.01,28360704,23855417492,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
2-after10-compiler,24.59,24.16,0.28,545177600,526655740835,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
2-before10-retention,2.43,2.39,0.02,65716224,63963282877,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
2-before10-arrays,0.91,0.89,0.01,28950528,25164275374,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
2-before10-compiler,25.25,24.74,0.32,541655040,525595771669,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
2-after9-retention,1.76,1.72,0.02,65585152,42456727710,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
2-after9-arrays,0.7,0.69,0.01,31801344,19282240744,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
2-after9-compiler,20.45,20.08,0.26,550699008,446321849403,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
2-before9-retention,1.77,1.74,0.02,65617920,44107085103,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
2-before9-arrays,0.77,0.75,0.01,27328512,20534542645,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
2-before9-compiler,20.48,20.12,0.28,553304064,444063533634,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
3-before10-retention,2.39,2.35,0.03,65683456,63963014528,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
3-before10-arrays,0.91,0.89,0.01,27623424,25163821030,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
3-before10-compiler,24.9,24.43,0.3,549634048,525839468685,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
3-after10-retention,2.35,2.32,0.03,65716224,62402696118,632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f
3-after10-arrays,0.86,0.84,0.01,27148288,23862543040,e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38
3-after10-compiler,24.66,24.23,0.3,550830080,526219388852,fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8
3-after9-retention,1.76,1.73,0.02,65601536,42598994013,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
3-after9-arrays,0.7,0.69,0.01,28164096,19280273030,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
3-after9-compiler,20.6,20.07,0.33,544718848,446543043727,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
3-before9-retention,1.8,1.77,0.02,65650688,44472900715,78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797
3-before9-arrays,0.76,0.74,0.01,27279360,20535697045,dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad
3-before9-compiler,19.83,19.45,0.27,553271296,444210692349,dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8
```

Diagnostic artifacts and sampling files are independently hashed below.

| Workload | Format | Diagnostic artifact SHA-256 | Sample report SHA-256 |
| --- | --- | --- | --- |
| retention | v9 | 6edd1b40bca237a7aa14a1d4d0f872778041da485c574b92b85630551d9a9a39 | 7ddea57b482dad9086e72aa8cd03e11b6406a7305f3ad9cfebc5d5b7b4dca6eb |
| retention | v10 | 9a9e89f7cb71a404b59356b0f8e98d3b2fa5bb6632ac15ae9f584f4e234f7683 | 8ebeb61c374d39eb66b26c4f3c077ab7087e2573d5d8f690598d0eafdfbd0bf5 |
| arrays | v9 | ffac038c016ddf716f1a3c1f238cb8cffa55407ab0c24eaee3f62b65079a93e0 | fae48c5f176d2919b4f9adac8d24816c8a0c32b3248d18071abd38f48ea6ee67 |
| arrays | v10 | a41c8bc0537a8479a3a145597a260fe092e5108f4d502a419aa78fb52bf9dc6b | c055e2a0be223b197db9da574520453efb9d5877d4316129ef83fa865d5c8d96 |

To prepare the diagnostic programs, use the preceding repeated-work preparation
runner with output directory /tmp/panack-runtime-profile and repetition counts
100 for retention and 1,000 for arrays. It still verifies every output and removes
source before sampling. The exact sampling and timing runners follow. Save each
under its stated /tmp filename and run from the checkout with the pinned inputs
and fresh output directories. These are informational reproduction records, not
new test-suite entry points.

#### panack-runtime-profile-run.cjs

Runner SHA-256: `42e5500fe58aa1ce4f0b4d2b67a61e5f4c1a710b4d940b9facb06446a9c4ca66`.

```javascript
'use strict';
const fs=require('fs'),crypto=require('crypto'),assert=require('assert/strict'),{spawn}=require('child_process');
const out='/tmp/panack-runtime-profile',p=JSON.parse(fs.readFileSync(out+'/provenance.json'));
const sha=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
const rows=[];
(async()=>{for(const workload of ['retention','arrays'])for(const variant of ['after9','after10']){
 const v=p.variants[variant],f=p.fixtures[workload],a=f.artifacts[v.format],id=workload+'-'+variant;assert.equal(sha(v.file),v.sha256);assert.equal(sha(a.file),a.sha256);
 const child=spawn(v.file,['run',a.file],{env,stdio:['ignore','pipe','pipe']});let stdout='',stderr='';child.stdout.on('data',x=>stdout+=x);child.stderr.on('data',x=>stderr+=x);
 let sampler, samplerDone;const timer=setTimeout(()=>{sampler=spawn('/usr/bin/sample',[String(child.pid),'30','10','-file',out+'/'+id+'.sample'],{stdio:'ignore'});samplerDone=new Promise((resolve,reject)=>{sampler.on('error',reject);sampler.on('close',code=>resolve(code));});},500);
 await new Promise((resolve,reject)=>{child.on('error',reject);child.on('close',code=>{clearTimeout(timer);try{assert.equal(code,0,stderr);assert.equal(stdout,f.expected);resolve();}catch(e){reject(e);}});});
 assert(samplerDone,'workload ended before sampling');const sampleExit=await samplerDone;assert.equal(sampleExit,0);assert(fs.readFileSync(out+'/'+id+'.sample','utf8').includes('Call graph:'));
 rows.push({id,artifactSha256:a.sha256,vmSha256:v.sha256,sampleExit,outputSha256:crypto.createHash('sha256').update(stdout).digest('hex')});fs.writeFileSync(out+'/profiles.json',JSON.stringify(rows,null,2)+'\n');console.log(id+' profile and exact output passed');
}})().catch(e=>{console.error(e);process.exitCode=1;});
```

#### panack-constructor-shared-pairs.cjs

Runner SHA-256: `c95b74ce3c51ab4c1304c50acf9a7317b08b586c4b0c2c03d501d5e9438c2868`.

```javascript
'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert/strict'),crypto=require('crypto'),{spawnSync}=require('child_process');
const out='/tmp/panack-constructor-shared-pairs';fs.mkdirSync(out);const root=process.cwd();
const hash=f=>crypto.createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const before=path.resolve('build/performance-remediation/core-sharing-vm'),after=path.resolve('build/performance-remediation/constructor-shared-vm');
assert.equal(hash(before),'ddfe2a6235645a1ee119baf20e0662991e9f7bdc1af0509de1126cc1169e84e1');
const saved=JSON.parse(fs.readFileSync('/tmp/panack-saved-repeated-comparison/provenance.json'));
const compilers={v9:path.resolve('build/compiler/candidate.bc'),v10:path.resolve('build/probes/production-typed-compiler.bc')};
const expectedCompiler=fs.readFileSync(compilers.v9);
assert.equal(hash(compilers.v9),'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8');
assert.equal(hash(compilers.v10),'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8');
for(const f of Object.values(saved.fixtures))for(const a of Object.values(f.artifacts))assert.equal(hash(a.file),a.sha256);
const variants={before9:[before,'v9'],after9:[after,'v9'],before10:[before,'v10'],after10:[after,'v10']};
const report={beforeSha256:hash(before),afterSha256:hash(after),rows:[],completed:false};
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
for(let round=1;round<=3;round++)for(const variant of [['before9','after9','before10','after10'],['after10','before10','after9','before9'],['before10','after10','after9','before9']][round-1])for(const workload of ['retention','arrays','compiler']){
 const [vm,format]=variants[variant],id=`${round}-${variant}-${workload}`,output=out+'/'+id+'.bc';
 const artifact=workload==='compiler'?compilers[format]:saved.fixtures[workload].artifacts[format].file;
 const args=['-l',vm,'run',artifact,...(workload==='compiler'?['compile','src/compiler/main.panack','-o',output]:[])];
 const runEnv=workload==='compiler'?{...env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root}:env;
 const r=spawnSync('/usr/bin/time',args,{env:runEnv,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');assert.ifError(r.error);assert.equal(r.status,0,r.stderr);
 if(workload==='compiler'){assert.equal(r.stdout,`wrote ${output}\n`);assert(fs.readFileSync(output).equals(expectedCompiler));fs.unlinkSync(output);}else assert.equal(r.stdout,saved.fixtures[workload].expected);
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/);assert(t&&rss&&ins);
 const row={id,round,variant,workload,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],artifactSha256:hash(artifact)};report.rows.push(row);fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(row));
}
assert.equal(hash(before),report.beforeSha256);assert.equal(hash(after),report.afterSha256);report.completed=true;fs.writeFileSync(out+'/report.json',JSON.stringify(report,null,2)+'\n');
```

## GI#789 cached builds and saved workloads, 10 December 2026

This checkpoint broadens the performance evidence beyond compiler self-compilation.
It changes no product code. Three rotated rounds cover five VM/artifact variants,
with exact output checks throughout. The historical VM already includes the
preceding language ergonomics work; this comparison must not attribute all v9
memory growth to concurrency.

### Scope and method

Source revision is 9d102c617e4fc70fd21ec031be43ce439be7db05. The same Apple M5 Pro,
macOS 26.5, Apple Clang 21 and default-O2 binaries from the preceding checkpoint
are used, with Node v26.14.0. No project builds, tests or other benchmarks run
alongside these serial measurements. Desktop services, CPU frequency and operating-system caches remain
uncontrolled. Three observations per configuration support bounded comparisons,
not confidence intervals or a portable performance guarantee.

The variants retain the previous meaning: historical/historical9 is d5bbd969 v9;
before9/before10 use 668cdcc2; after9/after10 use 9d102c61. The suffix names the
executed artifact format. Both saved compiler formats emit identical v9 output.
The exact binary and compiler hashes are in the reproduction scripts below.
The saved-program v10 writer SHA-256 is
`c44c3891652f349c8c052c9c60828cdf1580193a3870b08b5b49b3b5c3e0b0d8`.

Saved programs use hello_world and the source embedded in typed_retention.cjs and
typed_large_arrays.cjs at the pinned revision. The retained-tree body builds and
traverses two trees, each with 262,143 distinct live nominal values. The array body
checks aliases, 70,000 distinct records, repeated calls, prefix preservation,
append, concatenation and enum values. Preparation compiles v9/v10 artifacts,
checks their versions and output, then removes their source before measurement.

Hello uses three batches of 50 sequential launches per variant: 750 launches in
15 measured batches. Batch timing includes Node process launch, capture and output
assertion overhead as well as VM startup and execution. It is not a pure loader
measurement and the 50 launches are not independent timing observations.
Other saved runs use /usr/bin/time -l around the VM, including load, verification,
execution and teardown but excluding preparation and the Node output assertion.

Every original array wall sample was 0.02s, at the timer's 0.01s resolution.
A separate derived workload therefore renames main to bench_once and calls it
10 times for retention and 50 times for arrays. It preserves every assertion and
checks the complete repeated output. These are new in-process workloads with an
extra call, amortised startup and shared process/schema-owner/allocator lifetimes;
they are not rescaled original samples. Peak RSS is a process maximum and is
never divided by the repetition count. All 30 repeated runs and all 45 original
rows passed their output checks.

### Saved-program results

Wall values below are medians with ranges; RSS is the median process peak in MiB.
The hello table reports milliseconds per launch derived from each batch total.

| Variant | Hello ms/launch median (range) |
| --- | --- |
| historical | 3.158 (2.985–3.653) |
| before9 | 3.167 (3.111–3.289) |
| after9 | 2.978 (2.947–3.284) |
| before10 | 3.433 (3.200–3.495) |
| after10 | 3.211 (3.147–3.847) |

| Workload | Variant | Wall seconds median (range) | Peak RSS MiB | Retired instructions median |
| --- | --- | --- | --- | --- |
| retention ×10 | historical | 1.74 (1.72–1.79) | 54.31 | 43226632281 |
| retention ×10 | before9 | 1.84 (1.80–1.94) | 62.55 | 44679068683 |
| retention ×10 | after9 | 1.78 (1.77–1.79) | 62.59 | 44152529499 |
| retention ×10 | before10 | 2.59 (2.57–2.61) | 62.69 | 69011475895 |
| retention ×10 | after10 | 2.38 (2.36–2.38) | 62.67 | 63930691096 |
| arrays ×50 | historical | 0.71 (0.71–0.71) | 23.77 | 20115240101 |
| arrays ×50 | before9 | 0.75 (0.73–0.76) | 26.25 | 20522353636 |
| arrays ×50 | after9 | 0.75 (0.74–0.76) | 27.05 | 20540068526 |
| arrays ×50 | before10 | 0.90 (0.89–0.91) | 26.13 | 25099229607 |
| arrays ×50 | after10 | 0.91 (0.90–0.95) | 26.19 | 25167926345 |

The core-sharing candidate reduces the repeated typed retention median from
2.59 to 2.38s (8.1%), with retired instructions down 7.4%. Typed arrays show no improvement:
0.90 to 0.91s, with overlapping ranges. Current typed retention remains 33.7%
slower than current v9; typed arrays remain 21.3% slower. Current v9 takes 2.3%
longer than historical v9 on retention and 5.6% longer on arrays. These bounded
workloads do not establish a common overhead rate for applications.

The original retention median moves 0.27 to 0.26s for typed execution; every
original array sample remains too short for a useful wall-time distinction.
Hello batches overlap substantially and include harness costs, so they do not
establish a meaningful startup speedup. Current v9 retention peak RSS is about
15.2% above historical v9 in the repeated workload. Array RSS and timing vary;
retain the raw observations rather than interpreting small differences as causes.
Ordinary v9 does not execute the new schema-sharing path, so its before/after
changes cannot directly measure that mechanism.

### Compilation-cache results

The runner copies all tracked compiler, bytecode, project-model and stdlib inputs
from the pinned revision outside the checkout, verifies their hashes and imported
closure, and copies immutable pinned tools. Source manifest SHA-256 is
`ad991b714d9a823d0b6fa8d3b5d2df845bfdf15b56eeb47d3097ec639798c1dc` (129 files,
594 checked project/stdlib imports).

Each variant and round has its own empty private compilation cache. The phases
are cold, unchanged warm, then edited. Cold means an empty application cache:
source/tool hashing immediately before timing warms operating-system file pages.
The edited phase changes exactly one PANACK-MODULE-2 marker to PANACK-MODULE-3
in the isolated compiler/module_cache.panack and restores it afterwards. This is
one bounded edit, not a representative distribution of developer changes.

Two uncached reference compilations finish before the timed series. Every cold
and warm output equals the original reference byte for byte and by SHA-256;
every edited output equals the independently compiled edited reference. The
original reference also equals the validated candidate. The original and edited
hashes are respectively:

- `dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`
- `9fc3c6f9b0e43673957d2452a0a97f4e730412f9a3511a685d461ffc817b4021`

All 45 timed builds pass. Cold traces require zero module hits, unchanged warm
traces require a whole-build/source-input hit, and edited traces require positive
module/code reuse. Timings include startup, decoding, verification, cache I/O and
output writing. They exclude reference compilation, source copying and hashing.
The harness inherits the shell environment; no PANACKELTY_/PANACK_PROBE_ variables
were present apart from those it explicitly sets. Reproduction should use the
same clean environment. The historical VM passes the actual traces and byte
comparisons as well as the preliminary cache-protocol source check.

| Phase | Variant | Wall seconds median (range) | Peak RSS MiB | Retired instructions median |
| --- | --- | --- | --- | --- |
| cold | historical9 | 22.37 (22.08–22.46) | 498.08 | 475194192369 |
| cold | before9 | 24.31 (23.19–24.83) | 566.64 | 488139158413 |
| cold | after9 | 25.01 (24.49–25.37) | 543.34 | 488134397221 |
| cold | before10 | 31.36 (28.71–32.54) | 553.94 | 608945063198 |
| cold | after10 | 29.67 (29.21–29.95) | 542.13 | 583684614945 |
| warm | historical9 | 0.04 (0.04–0.04) | 59.47 | 577817645 |
| warm | before9 | 0.04 (0.04–0.04) | 57.73 | 582147454 |
| warm | after9 | 0.04 (0.04–0.04) | 57.88 | 583310397 |
| warm | before10 | 0.05 (0.05–0.05) | 58.16 | 681848698 |
| warm | after10 | 0.04 (0.04–0.07) | 58.25 | 679682294 |
| edited | historical9 | 7.41 (7.23–7.88) | 215.06 | 180019389908 |
| edited | before9 | 8.17 (7.85–8.37) | 224.53 | 184565845724 |
| edited | after9 | 8.26 (7.86–8.34) | 231.34 | 184462276075 |
| edited | before10 | 10.66 (10.34–10.66) | 230.78 | 229418440216 |
| edited | after10 | 9.75 (9.73–10.37) | 231.97 | 219495606676 |

The typed cold-cache median falls from 31.36 to 29.67s (5.4%) and the edited
median from 10.66 to 9.75s (8.5%). Retired-instruction medians fall 4.1% and
4.3% respectively. Two of three cold pairs improve, with overlapping ranges;
all three edited pairs improve. Current typed execution still takes 18.6%
longer than current v9 for cold compilation and 18.0% longer for this edit.
Current v9 medians are 11.8% and 11.5% above historical v9 respectively.
Before/after ordinary-v9 medians rise 2.9% cold and 1.1% edited, with overlapping
ranges and near-unchanged instruction counts; attribution remains unresolved.

All edited runs report 59 module hits and 59 code-module hits. The cache still
avoids substantial work for this edit, and unchanged builds consistently take
0.04–0.07s across the full series. These warm timings approach the timer's 0.01s
resolution: a 0.04 versus 0.05s result cannot establish a robust 25% variant
effect or fine-grained parity. Cache reuse is demonstrated by traces and output
validation, independently of those small timing differences.

### Remaining work and validation boundary

The next optimisation should use paired profiles of the repeated typed array and
retention workloads to separate contract construction, validation, allocation
and ordinary execution costs. The delivery maintainer also retains the separate
ordinary-v9 time/RSS investigation. Cache benefits remain measurable, but do not
excuse overhead in cold compilation or execution. Worker scaling, broader
application workloads, standard-library compilation, final canonical bootstrap/
full validation and explicit owner performance acceptance remain open. Neither
default-v10 promotion nor a release is authorised by these measurements.

This evidence-only checkpoint reuses the product validation recorded below.
Independent review checked all 120 raw observations, reference outputs, source
restoration, provenance, calculations and reproduction scripts with no outstanding
findings. Informational documentation and local-link checks pass. There is no
website impact because no published behaviour changes.

### Raw observations and reproduction

Rows retain measurement order. Wall/user/system values are seconds; RSS is bytes.
Hello wall is the total for 50 launches, with no RSS or hardware counters.

#### Original saved programs

```csv
id,wall,user,sys,rss,instructions,cycles
hello-1-historical,0.182655041,,,,,
retention-1-historical,0.18,0.17,0.01,56852480,4454506833,782044282
arrays-1-historical,0.02,0.01,0,24264704,442250315,83563685
hello-1-before9,0.164434917,,,,,
retention-1-before9,0.19,0.17,0,65585152,4500689108,804389775
arrays-1-before9,0.02,0.01,0,26689536,452266130,83690462
hello-1-after9,0.147349042,,,,,
retention-1-after9,0.19,0.18,0.01,65585152,4540833262,812225913
arrays-1-after9,0.02,0.01,0,28229632,453211698,87724982
hello-1-before10,0.171667083,,,,,
retention-1-before10,0.27,0.25,0.01,65650688,6973655372,1146142626
arrays-1-before10,0.02,0.02,0,27394048,549036254,101050118
hello-1-after10,0.192364958,,,,,
retention-1-after10,0.27,0.25,0.01,65650688,6476101373,1134168787
arrays-1-after10,0.02,0.02,0,27049984,549849391,99137861
hello-2-after10,0.160528583,,,,,
retention-2-after10,0.26,0.25,0.01,65716224,6486432034,1112734949
arrays-2-after10,0.02,0.02,0,26951680,544508093,99737652
hello-2-before10,0.17473475,,,,,
retention-2-before10,0.28,0.26,0.01,65683456,6977823729,1181926420
arrays-2-before10,0.02,0.02,0,27082752,549555494,102100833
hello-2-after9,0.148881542,,,,,
retention-2-after9,0.18,0.17,0.01,65634304,4504478303,792610787
arrays-2-after9,0.02,0.01,0,26722304,452215769,85033977
hello-2-before9,0.155572959,,,,,
retention-2-before9,0.2,0.18,0.01,65552384,4544026139,831920921
arrays-2-before9,0.02,0.01,0,26738688,451994312,86330313
hello-2-historical,0.149231292,,,,,
retention-2-historical,0.19,0.18,0.01,56901632,4399553372,814759844
arrays-2-historical,0.02,0.01,0,24281088,442717260,80437814
hello-3-before9,0.158369125,,,,,
retention-3-before9,0.19,0.18,0.01,65634304,4539811988,818580906
arrays-3-before9,0.02,0.01,0,26771456,452103902,83288034
hello-3-after9,0.164189208,,,,,
retention-3-after9,0.19,0.17,0.01,65601536,4521064418,799966901
arrays-3-after9,0.02,0.01,0,26656768,452837947,83952386
hello-3-historical,0.157917542,,,,,
retention-3-historical,0.18,0.17,0,56918016,4484519584,776005289
arrays-3-historical,0.02,0.01,0,24330240,443120441,82102553
hello-3-after10,0.157374375,,,,,
retention-3-after10,0.25,0.23,0.01,65716224,6465406826,1055512897
arrays-3-after10,0.02,0.02,0,26951680,550546494,101364655
hello-3-before10,0.159998083,,,,,
retention-3-before10,0.27,0.25,0.01,65667072,6981286885,1157909232
arrays-3-before10,0.02,0.02,0,27033600,551878273,102730701
```

#### Repeated saved programs

```csv
id,wall,user,sys,rss,instructions,cycles
retention-1-historical,1.79,1.73,0.03,56950784,43257419451,7509245122
arrays-1-historical,0.71,0.7,0.01,24920064,20114683838,3043320248
retention-1-before9,1.84,1.81,0.02,65585152,44679068683,7821043282
arrays-1-before9,0.73,0.72,0,27262976,20516478084,3138970780
retention-1-after9,1.78,1.75,0.02,65634304,44298098731,7593885926
arrays-1-after9,0.76,0.75,0.01,27459584,20542626612,3233447549
retention-1-before10,2.61,2.57,0.02,65683456,69011475895,11107279635
arrays-1-before10,0.89,0.88,0.01,27394048,25099229607,3830943880
retention-1-after10,2.36,2.33,0.02,65716224,63933303965,10096569282
arrays-1-after10,0.91,0.89,0.01,27459584,25167926345,3868522545
retention-2-after10,2.38,2.35,0.02,65716224,63930691096,10184305603
arrays-2-after10,0.9,0.89,0.01,27361280,25160984575,3879199512
retention-2-before10,2.57,2.53,0.03,65765376,68851613412,10947106288
arrays-2-before10,0.91,0.89,0.01,27508736,25122250372,3870907874
retention-2-after9,1.79,1.74,0.02,65634304,44152529499,7574461156
arrays-2-after9,0.75,0.74,0.01,28360704,20537357406,3215160344
retention-2-before9,1.94,1.81,0.04,65552384,44737990534,7861173345
arrays-2-before9,0.75,0.73,0.01,27525120,20522353636,3199103211
retention-2-historical,1.74,1.71,0.02,56950784,43225567718,7439224985
arrays-2-historical,0.71,0.69,0.01,28114944,20115240101,3026919546
retention-3-before9,1.8,1.77,0.02,65650688,44326026349,7676517937
arrays-3-before9,0.76,0.74,0.01,29310976,20527601553,3214934010
retention-3-after9,1.77,1.73,0.02,65683456,44143984133,7516402916
arrays-3-after9,0.74,0.73,0.01,29442048,20540068526,3163747195
retention-3-historical,1.72,1.69,0.01,56918016,43226632281,7322757522
arrays-3-historical,0.71,0.7,0,24920064,20362893006,3060189099
retention-3-after10,2.38,2.35,0.02,65650688,63930420462,10191691922
arrays-3-after10,0.95,0.93,0.01,32014336,25174299805,4010600181
retention-3-before10,2.59,2.53,0.03,65732608,69017165663,10988042640
arrays-3-before10,0.9,0.89,0.01,27213824,25094874393,3866529237
```

#### Cached compiler runs

```csv
id,wall,user,sys,rss,instructions,trace
round-1-before9-cold,23.19,22.43,0.34,595083264,487295482876,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-1-before9-warm,0.04,0.02,0.01,60719104,582147454,"compile cache: hit; compile cache: source inputs hit"
round-1-before9-edited,8.37,8,0.21,235438080,184520249552,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-1-after9-cold,25.01,24.21,0.44,587857920,487732841600,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-1-after9-warm,0.04,0.02,0.01,60686336,583310397,"compile cache: hit; compile cache: source inputs hit"
round-1-after9-edited,8.26,7.86,0.21,242581504,184543999225,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-1-before10-cold,32.54,31.41,0.59,585367552,609339652206,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-1-before10-warm,0.05,0.03,0.01,59850752,681848698,"compile cache: hit; compile cache: source inputs hit"
round-1-before10-edited,10.34,9.93,0.21,241991680,229418440216,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-1-after10-cold,29.67,28.65,0.48,568459264,583421192173,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-1-after10-warm,0.04,0.03,0.01,60964864,677157771,"compile cache: hit; compile cache: source inputs hit"
round-1-after10-edited,9.73,9.49,0.15,245776384,219249167375,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-1-historical9-cold,22.08,21.26,0.29,522272768,474969647121,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-1-historical9-warm,0.04,0.02,0.01,62357504,573293468,"compile cache: hit; compile cache: source inputs hit"
round-1-historical9-edited,7.41,7.24,0.13,225509376,179932642097,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-2-historical9-cold,22.46,21.53,0.39,524058624,475194192369,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-2-historical9-warm,0.04,0.02,0.01,62423040,578278520,"compile cache: hit; compile cache: source inputs hit"
round-2-historical9-edited,7.23,7.08,0.12,228229120,180019389908,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-2-after10-cold,29.95,27.39,0.61,568164352,583684614945,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-2-after10-warm,0.07,0.03,0.01,67502080,687271779,"compile cache: hit; compile cache: source inputs hit"
round-2-after10-edited,9.75,9.2,0.22,243236864,219495606676,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-2-before10-cold,28.71,27.84,0.45,580845568,608945063198,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-2-before10-warm,0.05,0.03,0.01,60981248,681645506,"compile cache: hit; compile cache: source inputs hit"
round-2-before10-edited,10.66,10.11,0.24,235290624,229555068876,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-2-after9-cold,25.37,24.16,0.6,564477952,488134397221,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-2-after9-warm,0.04,0.02,0.01,60293120,581839085,"compile cache: hit; compile cache: source inputs hit"
round-2-after9-edited,8.34,7.94,0.22,234684416,184462276075,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-2-before9-cold,24.83,23.65,0.6,572522496,488226379214,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-2-before9-warm,0.04,0.02,0.01,60375040,581754410,"compile cache: hit; compile cache: source inputs hit"
round-2-before9-edited,7.85,7.58,0.19,235683840,184775412252,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-3-before10-cold,31.36,30.09,0.66,572162048,608765502439,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-3-before10-warm,0.05,0.03,0.01,61095936,682068098,"compile cache: hit; compile cache: source inputs hit"
round-3-before10-edited,10.66,10.01,0.29,251363328,229308367198,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-3-after10-cold,29.21,27.85,0.62,571621376,583930765223,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-3-after10-warm,0.04,0.03,0.01,61079552,679682294,"compile cache: hit; compile cache: source inputs hit"
round-3-after10-edited,10.37,9.82,0.27,228425728,219503829015,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-3-historical9-cold,22.37,21.46,0.43,518144000,475285245928,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-3-historical9-warm,0.04,0.02,0.01,62160896,577817645,"compile cache: hit; compile cache: source inputs hit"
round-3-historical9-edited,7.88,7.42,0.22,214171648,180158186293,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-3-before9-cold,24.31,23.2,0.6,594165760,488139158413,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-3-before9-warm,0.04,0.02,0.01,60538880,592718235,"compile cache: hit; compile cache: source inputs hit"
round-3-before9-edited,8.17,7.69,0.25,234504192,184565845724,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
round-3-after9-cold,24.49,23.16,0.65,569737216,488328398733,"compile cache: source summary hits 0; compile cache: miss; compile cache: module hits 0; compile cache: code module hits 0; compile cache: stored"
round-3-after9-warm,0.04,0.02,0.01,63127552,588325199,"compile cache: hit; compile cache: source inputs hit"
round-3-after9-edited,7.86,7.58,0.19,244973568,184351861603,"compile cache: source summary hits 61; compile cache: miss; compile cache: module hits 59; compile cache: code module hits 59; compile cache: stored"
```

#### Saved artifacts

| Series/workload | Source SHA-256 | Format | Bytes | Artifact SHA-256 |
| --- | --- | --- | --- | --- |
| original/hello | 3df82d98983719c0d45d5332e69bf61fbd1bc75f83d5e38d5a56f6f60cc9631a | v9 | 52 | 8d2d96ce704a62535b1df7bfa275c84f2b5b1a72d9c1935a2bb6a4f5c7634b83 |
| original/hello | 3df82d98983719c0d45d5332e69bf61fbd1bc75f83d5e38d5a56f6f60cc9631a | v10 | 988 | e83c7454690792bc9fe03f28a775dd71f707202c6fdcee5476d2a5099c82ab52 |
| original/retention | 879f259b35e6995dfb8ae58cce497dcca30c6868cdb5a1b1a6360fe399906ca9 | v9 | 999 | 0b7cef083c8721fae691ce37bbb8ea3ef4a2688558a57063fcc631e687487d3c |
| original/retention | 879f259b35e6995dfb8ae58cce497dcca30c6868cdb5a1b1a6360fe399906ca9 | v10 | 1857 | 35c63c899519756bfe4fb4ba93d3b3bb7e1e1eddea82772becd35de5edf01212 |
| original/arrays | 4aa927ae86161d82c9507e7d6a86ae25f4fbc6f765f2405578edec5dd7010dbf | v9 | 1745 | a72e105d95cdaf4feacc7cbcf0fad5834e5a7634745e2d4fca14a4fa0ca8bf28 |
| original/arrays | 4aa927ae86161d82c9507e7d6a86ae25f4fbc6f765f2405578edec5dd7010dbf | v10 | 2700 | ea094cd6435033699d90bf1eec45d6423f5ace2208128e04be82a5c7216c7847 |
| repeated/retention | dccf8b71f17ce688384668874a6101d9da46d8fa1a001c7516f5ec50b5df5f85 | v9 | 1098 | 78c2bf69d20e7d3c92e3b52e4fb53031ccbed61fb64329d6afa94897adc2d797 |
| repeated/retention | dccf8b71f17ce688384668874a6101d9da46d8fa1a001c7516f5ec50b5df5f85 | v10 | 1979 | 632c71943d660663a335fffd941e3d32065f666c855b796b0c00290fc97e574f |
| repeated/arrays | 86aa2ac2b7d7452205cf45833d458d841701b531191739d5f2864339e57e56bc | v9 | 1844 | dd03565b06f437ef72449f5b8a99d6b386ea510fc422df74860515491a6cb6ad |
| repeated/arrays | 86aa2ac2b7d7452205cf45833d458d841701b531191739d5f2864339e57e56bc | v10 | 2822 | e4d4175338ac9390db422a22df4d9a1f3fe91ef0758b2fddf89ae27518710a38 |

The following are the exact measurement runners, retained as informational
reproduction evidence rather than new test-suite entry points. Save each under
the stated /tmp name, run from the pinned checkout with the pinned artifacts, and
use fresh output directories. Preserve earlier results before choosing another
destination. Run preparation first, then each measurement series sequentially.
The scripts record artifact/source provenance; compare their recorded hashes
against the pins in this report before interpreting any new run.

#### panack-saved-comparison.cjs

Arguments: prepare, then run. Runner SHA-256:
`20c8c87f4b3a17b8be693444c216a114b037a285ff851a8482a9d4de24b75afb`.

```js
'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),assert=require('node:assert/strict'),{spawnSync}=require('node:child_process');
const root=process.cwd(),out='/tmp/panack-saved-comparison',sha=b=>crypto.createHash('sha256').update(b).digest('hex');
const variants={historical:['build/performance-baseline-d5bbd969/panack-vm','v9'],before9:['build/performance-remediation/prefix-vm','v9'],after9:['build/performance-remediation/core-sharing-vm','v9'],before10:['build/performance-remediation/prefix-vm','v10'],after10:['build/performance-remediation/core-sharing-vm','v10']};
const orders=[['historical','before9','after9','before10','after10'],['after10','before10','after9','before9','historical'],['before9','after9','historical','after10','before10']];
const compiler=path.resolve('build/compiler/candidate.bc'),writer=path.resolve('build/probes/typed-execution.bc'),vm=path.resolve(variants.after9[0]);
const fixtures={hello:{file:'tests/functional/cases/hello_world/main.panack',expected:fs.readFileSync('tests/functional/cases/hello_world/expected.stdout','utf8')},retention:{file:'tests/typed_retention.cjs',expected:'typed retention passed\n'},arrays:{file:'tests/typed_large_arrays.cjs',expected:'large typed arrays passed\n'}};
function invoke(command,args,env){const r=spawnSync(command,args,{env,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});assert.ifError(r.error);assert.equal(r.status,0,r.stderr+r.stdout);return r;}
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
if(process.argv[2]==='prepare'){
 fs.mkdirSync(out,{mode:0o700});const provenance={revision:invoke('git',['rev-parse','HEAD'],env).stdout.trim(),platform:process.platform,arch:process.arch,variants:{},compilers:{v9:sha(fs.readFileSync(compiler)),writer:sha(fs.readFileSync(writer))},fixtures:{}};
 for(const [name,[file,format]]of Object.entries(variants))provenance.variants[name]={file:path.resolve(file),format,sha256:sha(fs.readFileSync(file))};
 for(const [name,f]of Object.entries(fixtures)){
  const original=fs.readFileSync(f.file,'utf8');let source=original;
  if(name!=='hello'){const m=original.match(/fs\.writeFileSync\(input, `([\s\S]*?)`\);/);assert(m,'fixture source not found');source=m[1];assert(!source.includes('${')&&!source.includes('\\'),'fixture needs explicit template decoding');}
  const dir=path.join(out,name);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
  const compileEnv={...env,PANACKELTY_BOOTSTRAP_ROOT:dir,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
  invoke(vm,['run',compiler,'compile',input,'-o',path.join(dir,'v9.bc')],compileEnv);
  const hex=invoke(vm,['run',writer,'--project',input],compileEnv).stdout.trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);fs.writeFileSync(path.join(dir,'v10.bc'),Buffer.from(hex,'hex'));
  const artifacts={};for(const format of ['v9','v10']){const file=path.join(dir,format+'.bc'),bytes=fs.readFileSync(file);assert.equal(bytes.readUInt16BE(9),+format.slice(1));artifacts[format]={file,bytes:bytes.length,sha256:sha(bytes)};}
  fs.unlinkSync(input);for(const format of ['v9','v10'])assert.equal(invoke(vm,['run',artifacts[format].file],env).stdout,f.expected);
  provenance.fixtures[name]={origin:f.file,originSha256:sha(Buffer.from(original)),source,sourceSha256:sha(Buffer.from(source)),expected:f.expected,artifacts};
 }
 fs.writeFileSync(path.join(out,'provenance.json'),JSON.stringify(provenance,null,2)+'\n');console.log('Prepared six source-free saved artifacts and verified outputs.');
}else if(process.argv[2]==='run'){
 const provenance=JSON.parse(fs.readFileSync(path.join(out,'provenance.json')));const rows=[];assert(!fs.existsSync(path.join(out,'samples.json')),'fresh samples required');
 for(const [name,v]of Object.entries(provenance.variants))assert.equal(sha(fs.readFileSync(v.file)),v.sha256,name+' VM drift');
 for(const f of Object.values(provenance.fixtures))for(const a of Object.values(f.artifacts))assert.equal(sha(fs.readFileSync(a.file)),a.sha256,'artifact drift');
 for(let round=1;round<=3;round++)for(const name of orders[round-1])for(const workload of ['hello','retention','arrays']){
  const v=provenance.variants[name],f=provenance.fixtures[workload],artifact=f.artifacts[v.format];const id=`${workload}-${round}-${name}`;let row;
  if(workload==='hello'){
   const launches=50,start=process.hrtime.bigint();for(let i=0;i<launches;i++)assert.equal(invoke(v.file,['run',artifact.file],env).stdout,f.expected);
   const wall=Number(process.hrtime.bigint()-start)/1e9;row={id,workload,variant:name,round,launches,wall,msPerLaunch:wall*1000/launches};
  }else{
   const r=invoke('/usr/bin/time',['-l',v.file,'run',artifact.file],env);assert.equal(r.stdout,f.expected);fs.writeFileSync(path.join(out,id+'.time'),r.stderr);
   const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/),cycles=r.stderr.match(/(\d+)\s+cycles elapsed/);assert(t&&rss&&ins&&cycles);row={id,workload,variant:name,round,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],cycles:+cycles[1]};
  }
  row.artifactSha256=artifact.sha256;row.stdoutSha256=sha(Buffer.from(f.expected));rows.push(row);fs.writeFileSync(path.join(out,'samples.json'),JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));
 }
 console.log('All saved-program measurements passed exact output checks.');
}else throw Error('Expected prepare or run');
```

#### panack-saved-repeated-comparison.cjs

Arguments: prepare, then run. Runner SHA-256:
`3c3b4558ef8c1343c5bb4c55a921d623185d6871422a55bd7a2fbd8187a0dab8`.

```js
'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),assert=require('node:assert/strict'),{spawnSync}=require('node:child_process');
const root=process.cwd(),out='/tmp/panack-saved-repeated-comparison',sha=b=>crypto.createHash('sha256').update(b).digest('hex');
const variants={historical:['build/performance-baseline-d5bbd969/panack-vm','v9'],before9:['build/performance-remediation/prefix-vm','v9'],after9:['build/performance-remediation/core-sharing-vm','v9'],before10:['build/performance-remediation/prefix-vm','v10'],after10:['build/performance-remediation/core-sharing-vm','v10']};
const orders=[['historical','before9','after9','before10','after10'],['after10','before10','after9','before9','historical'],['before9','after9','historical','after10','before10']];
const compiler=path.resolve('build/compiler/candidate.bc'),writer=path.resolve('build/probes/typed-execution.bc'),vm=path.resolve(variants.after9[0]);
const fixtures={hello:{file:'tests/functional/cases/hello_world/main.panack',expected:fs.readFileSync('tests/functional/cases/hello_world/expected.stdout','utf8')},retention:{file:'tests/typed_retention.cjs',expected:'typed retention passed\n'},arrays:{file:'tests/typed_large_arrays.cjs',expected:'large typed arrays passed\n'}};
function invoke(command,args,env){const r=spawnSync(command,args,{env,encoding:'utf8',timeout:180000,maxBuffer:32*1024*1024});assert.ifError(r.error);assert.equal(r.status,0,r.stderr+r.stdout);return r;}
const env={...process.env,LC_ALL:'C'};for(const k of Object.keys(env))if(k.startsWith('PANACKELTY_')||k.startsWith('PANACK_PROBE_'))delete env[k];
if(process.argv[2]==='prepare'){
 fs.mkdirSync(out,{mode:0o700});const provenance={revision:invoke('git',['rev-parse','HEAD'],env).stdout.trim(),platform:process.platform,arch:process.arch,variants:{},compilers:{v9:sha(fs.readFileSync(compiler)),writer:sha(fs.readFileSync(writer))},fixtures:{}};
 for(const [name,[file,format]]of Object.entries(variants))provenance.variants[name]={file:path.resolve(file),format,sha256:sha(fs.readFileSync(file))};
 for(const [name,f]of Object.entries(fixtures).filter(([name])=>name!=='hello')){
  const original=fs.readFileSync(f.file,'utf8');let source=original;
  if(name!=='hello'){const m=original.match(/fs\.writeFileSync\(input, `([\s\S]*?)`\);/);assert(m,'fixture source not found');source=m[1];assert(!source.includes('${')&&!source.includes('\\'),'fixture needs explicit template decoding');}
  const repetitions=name==='retention'?10:50;assert.equal(source.split('main(): Void {').length,2);source=source.replace('main(): Void {','bench_once(): Void {')+'\nmain(): Void {\n  for repeat in 0..'+repetitions+' { bench_once() }\n}\n';f.expected=f.expected.repeat(repetitions);
  const dir=path.join(out,name);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
  const compileEnv={...env,PANACKELTY_BOOTSTRAP_ROOT:dir,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
  invoke(vm,['run',compiler,'compile',input,'-o',path.join(dir,'v9.bc')],compileEnv);
  const hex=invoke(vm,['run',writer,'--project',input],compileEnv).stdout.trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);fs.writeFileSync(path.join(dir,'v10.bc'),Buffer.from(hex,'hex'));
  const artifacts={};for(const format of ['v9','v10']){const file=path.join(dir,format+'.bc'),bytes=fs.readFileSync(file);assert.equal(bytes.readUInt16BE(9),+format.slice(1));artifacts[format]={file,bytes:bytes.length,sha256:sha(bytes)};}
  fs.unlinkSync(input);for(const format of ['v9','v10'])assert.equal(invoke(vm,['run',artifacts[format].file],env).stdout,f.expected);
  provenance.fixtures[name]={origin:f.file,originSha256:sha(Buffer.from(original)),source,sourceSha256:sha(Buffer.from(source)),repetitions,expected:f.expected,artifacts};
 }
 fs.writeFileSync(path.join(out,'provenance.json'),JSON.stringify(provenance,null,2)+'\n');console.log('Prepared four source-free repeated-work artifacts and verified outputs.');
}else if(process.argv[2]==='run'){
 const provenance=JSON.parse(fs.readFileSync(path.join(out,'provenance.json')));const rows=[];assert(!fs.existsSync(path.join(out,'samples.json')),'fresh samples required');
 for(const [name,v]of Object.entries(provenance.variants))assert.equal(sha(fs.readFileSync(v.file)),v.sha256,name+' VM drift');
 for(const f of Object.values(provenance.fixtures))for(const a of Object.values(f.artifacts))assert.equal(sha(fs.readFileSync(a.file)),a.sha256,'artifact drift');
 for(let round=1;round<=3;round++)for(const name of orders[round-1])for(const workload of ['retention','arrays']){
  const v=provenance.variants[name],f=provenance.fixtures[workload],artifact=f.artifacts[v.format];const id=`${workload}-${round}-${name}`;let row;
  if(workload==='hello'){
   const launches=50,start=process.hrtime.bigint();for(let i=0;i<launches;i++)assert.equal(invoke(v.file,['run',artifact.file],env).stdout,f.expected);
   const wall=Number(process.hrtime.bigint()-start)/1e9;row={id,workload,variant:name,round,launches,wall,msPerLaunch:wall*1000/launches};
  }else{
   const r=invoke('/usr/bin/time',['-l',v.file,'run',artifact.file],env);assert.equal(r.stdout,f.expected);fs.writeFileSync(path.join(out,id+'.time'),r.stderr);
   const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/),ins=r.stderr.match(/(\d+)\s+instructions retired/),cycles=r.stderr.match(/(\d+)\s+cycles elapsed/);assert(t&&rss&&ins&&cycles);row={id,workload,variant:name,round,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],instructions:+ins[1],cycles:+cycles[1]};
  }
  row.artifactSha256=artifact.sha256;row.stdoutSha256=sha(Buffer.from(f.expected));rows.push(row);fs.writeFileSync(path.join(out,'samples.json'),JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));
 }
 console.log('All saved-program measurements passed exact output checks.');
}else throw Error('Expected prepare or run');
```

#### panack-cache-comparison.cjs

Arguments: --include-historical. Runner SHA-256:
`d28108bd6d759ea4b9ebf8a11d2487e00e32cf69ff4abde61741ad85faa9b272`.

```js
'use strict';
// Run from the pinned checkout: node /tmp/panack-cache-comparison.cjs --include-historical
// Preparation and reference compilation are untimed. Never edits the checkout.
const fs = require('node:fs');
const path = require('node:path');
const cp = require('node:child_process');
const crypto = require('node:crypto');
const assert = require('node:assert/strict');
const repo = process.cwd();
const destination = '/tmp/panack-cache-comparison';
const sourceRevision = '9d102c617e4fc70fd21ec031be43ce439be7db05';
const historicalRevision = 'd5bbd969';
const sourceDirectories = ['src/compiler', 'src/bytecode', 'src/project_model', 'src/stdlib'];
const pins = {
  before: ['build/performance-remediation/prefix-vm', '860e78bee5ebb30cc828aee16d92ebf5a9a6dfc5271a607c6c387ab2cffd083d'],
  after: ['build/performance-remediation/core-sharing-vm', 'ddfe2a6235645a1ee119baf20e0662991e9f7bdc1af0509de1126cc1169e84e1'],
  v9: ['build/compiler/candidate.bc', 'dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8'],
  v10: ['build/probes/production-typed-compiler.bc', 'fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8'],
  historical: ['build/performance-baseline-d5bbd969/panack-vm', '1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d']
};
const options = process.argv.slice(2);
assert(options.every(x => x === '--include-historical') && options.length <= 1, 'Only --include-historical is supported');
const includeHistorical = options.includes('--include-historical');
const sha = bytes => crypto.createHash('sha256').update(bytes).digest('hex');
const hash = file => sha(fs.readFileSync(file));
function git(args) { return cp.execFileSync('git', ['-C', repo, ...args], {encoding: 'utf8', maxBuffer: 32 * 1024 * 1024}); }
function mkdir(dir) { fs.mkdirSync(dir, {recursive: true, mode: 0o700}); fs.chmodSync(dir, 0o700); }
function json(file, data) { fs.writeFileSync(file, JSON.stringify(data, null, 2) + '\n', {mode: 0o600}); }
function isInside(parent, child) { const relative = path.relative(parent, child); return relative !== '' && !relative.startsWith('..' + path.sep) && relative !== '..' && !path.isAbsolute(relative); }
assert(!fs.existsSync(destination), 'Output directory already exists; preserve it and choose a new run explicitly');
for (const [name, [relative, expected]] of Object.entries(pins)) {
  assert(fs.lstatSync(path.join(repo, relative)).isFile(), `${name}: expected a regular pinned file`);
  assert.equal(hash(path.join(repo, relative)), expected, `${name}: artifact pin changed`);
}
git(['diff', '--exit-code', sourceRevision, '--', ...sourceDirectories]);
assert.equal(git(['ls-files', '--others', '--exclude-standard', '--', ...sourceDirectories]).trim(), '', 'Untracked source inputs require explicit pinning');
const entries = git(['ls-tree', '-r', '-z', sourceRevision, '--', ...sourceDirectories]).split('\0').filter(Boolean).map(row => {
  const match = row.match(/^(100644|100755) blob ([0-9a-f]+)\t(.+)$/);
  assert(match, `Unsupported source entry: ${row}`);
  return {mode: match[1], gitBlob: match[2], path: match[3], sha256: hash(path.join(repo, match[3]))};
});
assert(entries.some(x => x.path === 'src/compiler/main.panack'));
const sourceNames = new Set(entries.map(entry => entry.path));
let checkedImports = 0;
for (const entry of entries.filter(entry => entry.path.endsWith('.panack'))) {
  const source = fs.readFileSync(path.join(repo, entry.path), 'utf8');
  for (const match of source.matchAll(/^\s*(?:pub\s+)?import\s+(project|stdlib)\/([A-Za-z0-9_./-]+)/gm)) {
    const dependency = (match[1] === 'project' ? '' : 'src/stdlib/') + match[2] + '.panack';
    assert(sourceNames.has(dependency), `${entry.path}: dependency outside copied source set: ${dependency}`);
    checkedImports++;
  }
}
// Historical source supports the same cache entry point and module-cache protocol.
assert(git(['show', historicalRevision + ':src/compiler/driver.panack']).includes('"--local-compile-cache"'));
assert.equal(git(['show', historicalRevision + ':src/compiler/module_cache.panack']),
             git(['show', sourceRevision + ':src/compiler/module_cache.panack']), 'Historical module-cache protocol changed');
mkdir(destination);
const output = fs.realpathSync(destination), checkout = fs.realpathSync(repo);
assert(!isInside(checkout, output) && output !== checkout);
const workspace = path.join(output, 'workspace'), tools = path.join(output, 'tools'), logs = path.join(output, 'logs');
mkdir(workspace); mkdir(tools); mkdir(logs);
for (const entry of entries) {
  const source = path.join(repo, entry.path), target = path.join(workspace, entry.path);
  assert(fs.lstatSync(source).isFile() && isInside(workspace, target));
  mkdir(path.dirname(target)); fs.copyFileSync(source, target); fs.chmodSync(target, entry.mode === '100755' ? 0o700 : 0o600);
  assert.equal(hash(target), entry.sha256, 'Source changed during preparation');
}
const artifacts = {};
for (const [name, [relative, expected]] of Object.entries(pins)) {
  const file = path.join(tools, name + (name.startsWith('v') ? '.bc' : '-vm'));
  fs.copyFileSync(path.join(repo, relative), file); fs.chmodSync(file, name.startsWith('v') ? 0o400 : 0o500);
  assert.equal(hash(file), expected); artifacts[name] = file;
}
const editPath = path.join(workspace, 'src/compiler/module_cache.panack');
assert(isInside(output, fs.realpathSync(editPath)) && !isInside(checkout, fs.realpathSync(editPath)));
const original = fs.readFileSync(editPath, 'utf8');
assert.equal(original.split('PANACK-MODULE-2').length, 2, 'Expected exactly one edit marker');
const edited = original.replace('PANACK-MODULE-2', 'PANACK-MODULE-3');
function setSource(text) { if (fs.readFileSync(editPath, 'utf8') !== text) fs.writeFileSync(editPath, text); }
const variants = [
  {id: 'before9', vm: 'before', compiler: 'v9'}, {id: 'after9', vm: 'after', compiler: 'v9'},
  {id: 'before10', vm: 'before', compiler: 'v10'}, {id: 'after10', vm: 'after', compiler: 'v10'}
];
if (includeHistorical) variants.push({id: 'historical9', vm: 'historical', compiler: 'v9'});
const orders = [variants, [...variants].reverse(), [...variants.slice(2), ...variants.slice(0, 2)]];
const manifest = {
  preparedAt: new Date().toISOString(), repo: checkout, sourceRevision, observedHead: git(['rev-parse', 'HEAD']).trim(),
  sourceDirectories, checkedProjectAndStdlibImports: checkedImports,
  sources: entries, sourceManifestSha256: sha(JSON.stringify(entries)),
  pins, copiedArtifacts: artifacts, runnerSha256: hash(__filename), node: process.version,
  platform: process.platform, architecture: process.arch,
  historical: {included: includeHistorical, revision: git(['rev-parse', historicalRevision]).trim(),
    compatibility: 'Source entry flag and module-cache protocol match; actual runs must also pass traces and output checks.',
    gap: includeHistorical ? null : 'Historical v9 not measured; use --include-historical.'},
  sequence: orders.map((order, i) => ({round: i + 1, variants: order.map(x => x.id), phases: ['cold', 'warm', 'edited']})),
  intendedTimedRuns: variants.length * 9, references: [], samples: [], completed: false,
  originalReference: {sha256: pins.v9[1], kind: 'validated candidate artifact'},
  limitations: ['Compilation cache timings include process startup, decoding, verification, cache I/O and output writing.',
    'All reference compilations are untimed and excluded from samples.',
    'Both compiler execution formats are expected to emit identical output; no source-format equivalence is inferred from timing.',
    'One isolated source location is reused sequentially; caches are private and separate for every variant and round.']
};
const report = path.join(output, 'report.json');
const save = () => json(report, manifest);
function assertInputs(expectedEdit) {
  for (const entry of entries) assert.equal(hash(path.join(workspace, entry.path)),
    entry.path === 'src/compiler/module_cache.panack' ? sha(expectedEdit) : entry.sha256, `Isolated input changed: ${entry.path}`);
  for (const [name, file] of Object.entries(artifacts)) assert.equal(hash(file), pins[name][1], `${name} pin changed`);
}
function compile(id, variant, cache, timed) {
  const file = path.join(output, id + '.bc');
  const env = {...process.env, LC_ALL: 'C', PANACKELTY_BOOTSTRAP_ROOT: workspace,
    PANACKELTY_STDLIB_PATH: path.join(workspace, 'src/stdlib'),
    PANACKELTY_VM_PATH: artifacts[variant.vm], PANACKELTY_COMPILER_PATH: artifacts[variant.compiler],
    PANACKELTY_COMPILE_CACHE_DIR: cache || '', PANACKELTY_COMPILE_CACHE_TRACE: '1'};
  const args = ['run', artifacts[variant.compiler], ...(cache ? ['--local-compile-cache'] : []),
    'compile', 'src/compiler/main.panack', '-o', file];
  const command = timed ? '/usr/bin/time' : artifacts[variant.vm];
  const commandArgs = timed ? ['-l', artifacts[variant.vm], ...args] : args;
  const startedAt = new Date().toISOString();
  const result = cp.spawnSync(command, commandArgs, {cwd: workspace, env, encoding: 'utf8', timeout: 300000, maxBuffer: 16 * 1024 * 1024});
  fs.writeFileSync(path.join(logs, id + '.stdout'), result.stdout || '');
  fs.writeFileSync(path.join(logs, id + '.stderr'), result.stderr || '');
  assert.ifError(result.error); assert.equal(result.status, 0, `${id}: ${result.stderr}`);
  assert.equal(result.stdout, `wrote ${file}\n`, `${id}: unexpected stdout`);
  const trace = (result.stderr || '').split('\n').filter(line => line.startsWith('compile cache:'));
  const row = {id, variant: variant.id, startedAt, command, args: commandArgs, cache, artifact: file,
    sha256: hash(file), bytes: fs.statSync(file).size, trace, stdout: path.join(logs, id + '.stdout'), stderr: path.join(logs, id + '.stderr')};
  if (timed) {
    const time = result.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/);
    const rss = result.stderr.match(/(\d+)\s+maximum resident set size/);
    const instructions = result.stderr.match(/(\d+)\s+instructions retired/);
    assert(time && rss && instructions, `${id}: missing required time -l metrics`);
    Object.assign(row, {wall: +time[1], user: +time[2], sys: +time[3], rssBytes: +rss[1], instructionsRetired: instructions[1]});
  }
  return row;
}
function equalArtifact(row, reference) {
  assert.equal(row.sha256, reference.sha256, `${row.id}: artifact hash differs from independent reference`);
  assert(fs.readFileSync(row.artifact).equals(fs.readFileSync(reference.artifact)), `${row.id}: artifact bytes differ from independent reference`);
}
function requireTrace(row, phase) {
  const text = row.trace.join('\n');
  if (phase === 'cold') assert(/compile cache: module hits 0(?:\n|$)/.test(text), `${row.id}: empty cache did not report zero module hits`);
  if (phase === 'warm') assert(/compile cache: (?:hit|source inputs hit)(?:\n|$)/.test(text), `${row.id}: expected whole-build cache hit`);
  if (phase === 'edited') assert(/compile cache: (?:code )?module hits [1-9][0-9]*(?:\n|$)/.test(text), `${row.id}: expected positive edited module reuse`);
}
save();
try {
  assertInputs(original);
  const originalReference = compile('reference-original', {id: 'reference-after9', vm: 'after', compiler: 'v9'}, null, false);
  manifest.references.push(originalReference);
  manifest.originalReference = {sha256: originalReference.sha256, artifact: originalReference.artifact,
    kind: 'uncached isolated original source', validatedCandidateSha256: pins.v9[1],
    matchesValidatedCandidate: fs.readFileSync(originalReference.artifact).equals(fs.readFileSync(artifacts.v9))};
  save();
  setSource(edited);
  assertInputs(edited);
  const reference = compile('reference-edited', {id: 'reference-after9', vm: 'after', compiler: 'v9'}, null, false);
  manifest.references.push(reference); manifest.editedReferenceSha256 = reference.sha256;
  assert.notEqual(reference.sha256, originalReference.sha256, 'Edit did not change the output');
  setSource(original); save();
  for (let round = 0; round < orders.length; round++) {
    for (const variant of orders[round]) {
      const cache = path.join(output, 'caches', `round-${round + 1}`, variant.id);
      assert(!fs.existsSync(cache)); mkdir(cache);
      assert.equal(fs.statSync(cache).mode & 0o777, 0o700); assert.equal(fs.readdirSync(cache).length, 0);
      try {
        for (const phase of ['cold', 'warm', 'edited']) {
          setSource(phase === 'edited' ? edited : original);
          assertInputs(phase === 'edited' ? edited : original);
          const row = compile(`round-${round + 1}-${variant.id}-${phase}`, variant, cache, true);
          requireTrace(row, phase);
          equalArtifact(row, phase === 'edited' ? reference : originalReference);
          assertInputs(phase === 'edited' ? edited : original);
          manifest.samples.push({...row, round: round + 1, phase, order: manifest.samples.length + 1});
          save(); console.log(JSON.stringify({id: row.id, wall: row.wall, instructionsRetired: row.instructionsRetired, sha256: row.sha256}));
        }
      } finally { setSource(original); }
    }
  }
  assert.equal(manifest.samples.length, manifest.intendedTimedRuns);
  assertInputs(original);
  git(['diff', '--exit-code', sourceRevision, '--', ...sourceDirectories]);
  manifest.completed = true; manifest.completedAt = new Date().toISOString(); save();
} catch (error) {
  manifest.failure = {message: error.message, stack: error.stack, at: new Date().toISOString()};
  save(); throw error;
} finally {
  setSource(original);
  assert.equal(hash(editPath), sha(original));
}
```

## GI#789 live core-handle sharing, 10 December 2026

The next allocation experiment extends existing owner-local weak sharing from
zero-argument nominal types to the 13 core types. The lookup key is the validated
core target within one owner. It holds no reference to the handle: live callers
retain the handle, each allocated handle retains its owner, and final release
clears the weak slot before freeing either. Iterative child destruction follows
the same rule. No handle remains allocated solely for future reuse.

The owner has 13 additional pointers. On this arm64 host its size grows from
256 to 360 bytes, alignment 8 unchanged; the 104-byte cost is included in the
existing owner allocation and metadata charge. No additional owner allocation
is introduced. Live equal core references share one handle charge. Value headers,
per-value charges, generic composite allocation and all configured limits are
unchanged. Ordinary v9 artifacts do not require schema owners.

Budget-closed rejection precedes reuse. Generic binder/count and foreign-owner
checks precede resolution, and reuse uses the existing saturating retain helper.
Only validated core targets reach the private constructor. Immutable owner tables
and the existing owning-thread/non-reentrant contract bound the lookup lifetime;
there is no global cache, cross-owner sharing or unbounded retained table.
Reference-limit behaviour was inspected, not newly stress-tested to SIZE_MAX.

### Validation scope

New native schema cases cover every core target, duplicate expression IDs,
foreign owners, warm-cache invalid binder/argument requests, exact quota and
one-byte-short rejection, closed live hits, escaped owner lifetime, iterative
child destruction, failed-parent rollback and successful recreation. The existing
nominal allocation-failure preflight also runs for core leaves: parent allocation
fails after child success, live reuse needs no allocation, final release forces
a new allocation, and failed misses recover without leaking budget or live blocks.

Two existing work-limit fixtures previously used separately allocated copies of
Str. Sharing legitimately removes those comparisons. The nominal-member aggregate
and phantom-identity fixtures now use independently allocated Array[Str] arguments
to retain their intended traversal. Their original limits, positive/negative
assertions and rollback checks remain unchanged. No production work limit changes.

The native module suite, snapshot normal/fault checks and all 6,239 reached
allocation failures pass normally and under ASan/UBSan. The preceding build
reached 6,828 allocations: the sweep still discovers and tests every allocation
site, but sharing removes some sites. No sweep or assertion was removed.
The complete `make typed-execution-check` target passes, including native and
source-free contracts. Its regenerated writer matches the previous SHA-256
`c44c3891652f349c8c052c9c60828cdf1580193a3870b08b5b49b3b5c3e0b0d8`.
All 18 native typed-contract groups, saved generic execution, large arrays and
retained trees also pass under ASan/UBSan. Public CLI collection and stdlib output
matches fixtures. Sanitizers use detect_leaks=0 and halt_on_error=1 as before.
Independent product and regression reviews found no actionable issues. Final
evidence review independently checked raw logs, hashes, calculations and record
consistency with no outstanding findings. Documentation checks pass. Final
canonical bootstrap/full validation and explicit performance acceptance remain
open; this checkpoint changes neither the default writer nor a published release.
There is no website impact because the change is internal handle allocation.

### Pinned comparison

The preceding VM is the final cleanup/prefix checkpoint 668cdcc2, pinned as
`build/performance-remediation/prefix-vm`, SHA-256
`860e78bee5ebb30cc828aee16d92ebf5a9a6dfc5271a607c6c387ab2cffd083d`.
The core-sharing candidate SHA-256 is
`ddfe2a6235645a1ee119baf20e0662991e9f7bdc1af0509de1126cc1169e84e1`.
Historical d5bbd969 and the saved v9/v10 compiler artifacts remain as pinned below;
compiler source and inputs are unchanged. Default-O2 flags, Apple Clang 21,
libraries and hardware are unchanged. Tests finish before serial timings begin.
No competing project builds or benchmarks run; desktop services, frequency and
OS caches remain uncontrolled. Application incremental caching is not enabled.

Three rotated rounds compare historical-v9, before-v9, after-v9, before-v10 and
after-v10. Every output must match the validated candidate.bc bytes and hash,
not just other executions. Any v9 timing difference cannot arise from executing
the new core-sharing path; code-placement and measurement effects remain possible.
The result measures this whole candidate, not a portable speedup guarantee.

### Results and remaining concerns

All 15 outputs independently match the validated candidate.bc SHA-256
`dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`.
The measured candidate is also retained at
`build/performance-remediation/core-sharing-vm` for later comparisons.

| Configuration | Wall median (range), seconds | User median, seconds | Peak RSS median (range), MiB | Retired instructions median |
| --- | --- | --- | --- | --- |
| historical | 18.76 (18.58–19.29) | 18.41 | 462.39 (460.98–462.42) | 433488472127 |
| before9 | 20.61 (20.41–21.18) | 20.20 | 519.73 (518.50–524.00) | 444432412719 |
| after9 | 20.93 (20.28–21.53) | 20.35 | 527.67 (516.05–529.72) | 444397390714 |
| before10 | 25.58 (25.56–26.06) | 25.13 | 515.22 (514.81–519.06) | 547131290529 |
| after10 | 24.61 (24.54–26.05) | 24.19 | 521.34 (512.47–522.22) | 525791044607 |

The v10 wall median falls from 25.58 to 24.61s (3.8%); user time falls 3.7%
and retired instructions fall 3.9%. All three typed pairs improve, although the
last pair differs by only 0.01s. Reduced instruction work supports the mechanism,
while the overlapping timing ranges and desktop variation limit precision.

Ordinary-v9 wall median rises from 20.61 to 20.93s (1.6%); two pairs are slower.
Its instruction median is effectively unchanged (less than 0.01% lower), and
it does not execute core sharing. Do not dismiss the observed slowdown or infer
its cause: retain it alongside earlier code-placement concerns for broader
repeated comparisons. Peak RSS medians rise 1.5% for v9 and 1.2% for v10, with
overlapping ranges. This experiment does not demonstrate a memory saving or
RSS parity; the known 104-byte owner charge is distinct from whole-process RSS.

Within this series, final v10 remains 17.6% slower than final v9. Final v9 remains
11.6% slower and 14.1% higher in median RSS than historical-v9. This remains a
provisional development improvement, not acceptance of these residual costs.
The delivery maintainer owns broader workload comparisons and ordinary-v9
attribution; explicit owner performance acceptance still gates default promotion.
Policy and browser-runtime bundle checks pass. No release or installation changes.

Raw observations in execution order (hardware counters from the same time logs):

| Run | Wall s | User s | System s | RSS bytes | Instructions | Cycles |
| --- | --- | --- | --- | --- | --- | --- |
| compiler-v9-1-historical | 18.58 | 18.28 | 0.16 | 483377152 | 433467406746 | 79625207558 |
| compiler-v9-1-before9 | 20.41 | 19.74 | 0.25 | 549453824 | 444432412719 | 86335812626 |
| compiler-v9-1-after9 | 20.28 | 19.75 | 0.29 | 553304064 | 444267439735 | 86464684451 |
| compiler-v10-1-before10 | 25.58 | 25.13 | 0.29 | 539820032 | 547018595298 | 109678031250 |
| compiler-v10-1-after10 | 24.54 | 24.02 | 0.29 | 546668544 | 525778777069 | 104666626758 |
| compiler-v10-2-after10 | 24.61 | 24.19 | 0.27 | 547586048 | 525791044607 | 105467892907 |
| compiler-v10-2-before10 | 25.56 | 25.09 | 0.3 | 544276480 | 547131290529 | 109547840774 |
| compiler-v9-2-after9 | 20.93 | 20.35 | 0.32 | 541114368 | 444397390714 | 88644451224 |
| compiler-v9-2-before9 | 20.61 | 20.2 | 0.26 | 544980992 | 444354747568 | 87978071897 |
| compiler-v9-2-historical | 18.76 | 18.41 | 0.23 | 484851712 | 433488472127 | 80216240050 |
| compiler-v9-3-before9 | 21.18 | 20.44 | 0.36 | 543686656 | 444547707912 | 89083732019 |
| compiler-v9-3-after9 | 21.53 | 20.83 | 0.45 | 555450368 | 444408131157 | 90647347767 |
| compiler-v9-3-historical | 19.29 | 18.86 | 0.3 | 484884480 | 433650027144 | 81926861718 |
| compiler-v10-3-after10 | 26.05 | 25.11 | 0.42 | 537362432 | 526054696769 | 109025637843 |
| compiler-v10-3-before10 | 26.06 | 25.43 | 0.37 | 540246016 | 547344507866 | 110376368904 |

### Next comparison batch

Extend beyond self-compilation before widening handle reuse. Adapt the isolated
cold/restored/edited/fresh method in scripts/compiler_cache_trial.cjs, but invoke
the pinned VM/compiler directly with --local-compile-cache and separate caches.
That harness currently fixes the CLI and edits the live compiler source; use an
isolated source copy. An unchanged tests/run_probe.sh cache hit skips compiler
execution and is not a warm-compiler measurement. Compare edited cached output
with fresh output and require trace evidence of hits.

Prepare saved hello-world, retained-tree and large-array v9/v10 artifacts once,
then time only their execution with exact output checks. Reuse the sources and
artifact-generation method in tests/typed_retention.cjs and
tests/typed_large_arrays.cjs; timing those entire scripts would include compilation.
The production v10 compiler still emits v9 output, so saved v10 programs need the
opt-in typed writer. Group repeated hello-world process launches because a single
startup is too short for a useful time comparison. Keep full-bootstrap validation,
composed concurrency/scaling and final owner acceptance open.

### Reproduction runner

The exact executed runner follows. Its two after variants require the candidate
VM hash `ddfe2a6235645a1ee119baf20e0662991e9f7bdc1af0509de1126cc1169e84e1`
at `./panack-vm`; future checkouts can substitute the retained
`build/performance-remediation/core-sharing-vm` for the two after-variant paths.
Use a fresh output directory and the pinned before/historical builds.

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-core-sharing-pairs';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
const variants={historical:['build/performance-baseline-d5bbd969/panack-vm','v9'],before9:['build/performance-remediation/prefix-vm','v9'],after9:['./panack-vm','v9'],before10:['build/performance-remediation/prefix-vm','v10'],after10:['./panack-vm','v10']};
for(let round=1;round<=3;round++)for(const variant of [['historical','before9','after9','before10','after10'],['after10','before10','after9','before9','historical'],['before9','after9','historical','after10','before10']][round-1]){
 const workload='compiler',format=variants[variant][1];
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variants[variant][0];
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const row={id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 15 core-sharing comparisons passed with byte-identical outputs.');
```

## GI#789 empty cleanup calls, 10 December 2026

This experiment removes calls to no-op NULL cleanup paths without removing any
owned resource release. Value destruction checks schema and snapshot pointers;
closure/frame cleanup checks the retained call pointer. The common call path
checks optional result/resource pointers. These are pointer checks, not v9/v10
version checks: an embedded or snapshot-owned value still releases its actual
ownership regardless of the program format. All non-NULL cleanup order and
budget accounting are unchanged.

Direct typed calls now clean up only the successfully resolved generic prefix.
Resolution sets the output to NULL on failure and publishes ownership only on
success. The count bound and generic-vector validation still precede indexing;
zero generics read no array entries. This avoids clearing and releasing all 64
possible slots for every call. It introduces no cache, extra retained memory,
new limit or bytecode/compiler change.

### Validation

Native module contracts, all 6,828 allocation-failure cases and snapshot normal/
fault checks passed normally and under ASan/UBSan. Source-free large-array and
retained-tree v9/v10 checks also passed in both configurations. Public CLI
collections and stdlib outputs match their fixtures. Focused typed source and
saved generic artifacts pass; saved generic checks also pass under sanitizers.
The new direct-call regression is part of closure-contracts, which passes in
both configurations. It verifies partial generic-resolution failure, exact
budget restoration, retry, count overflow, a missing vector and zero generics
for both direct call opcodes. Its initial fixture omitted required main and was
corrected before successful execution; no product correction was needed.

Independent code and regression reviews found no actionable issues. Final
evidence review verified all observations, hashes and calculations; its request
to make each runner’s binary selection explicit is addressed below. Policy,
browser-runtime bundle and documentation checks pass. The existing
full bootstrap/validation and explicit performance acceptance remain pending.
There is no website impact: no public syntax, API, format or release changes.

### Measurement design

The preceding compact-header VM is pinned from d3dee817 as
`build/performance-remediation/packed-vm`, SHA-256
`da01e0b9e5fa4457427033a6bfc660592650a580b385e0308b48bdf7454f7190`.
The experiment VM SHA-256 is
`8d6156f108b318c30e51fc1fbc632a67038d926d4f3455421aa32f4db39bf3cb`.
The historical VM and identical saved v9/v10 compilers/source are the pinned
inputs in the compact-header checkpoint below. Compiler artifacts were not
regenerated or changed. Default-O2 flags, toolchain and libraries remain the same.

A new ordinary-v9 profile used the previous checkpoint's diagnostic runner with
candidate.bc as compiler, retaining the three-second delay and 10ms interval.
It collected 1,662 main-thread stacks before exit and produced identical output.
Top-of-stack counts include dispatch 486, release 192, value_equal 115, allocator
free 99, strcmp 96, stack_push 89 and local_get 67. The v10 diagnostic below had
2,331 stacks. Their sampling windows have different durations, so counts are
not comparable timing percentages. Together with the source audit they motivate
this bounded cleanup experiment; they do not prove it explains all overhead.

The timed comparison rotates historical-v9, before-v9, after-v9, before-v10 and
after-v10 over three rounds after checks complete, with no concurrent project
builds or tests. Output must match the validated candidate.bc hash as well as
match across runs. Desktop services, frequency and page-cache state remain
uncontrolled. The v10 change combines pointer guards and prefix cleanup; any
observed benefit cannot be assigned to either alone. Generated code and link
layout also change. Ordinary v9 does not execute the typed prefix path.

### Cleanup measurements

All 15 outputs match the validated candidate.bc SHA-256
`dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`,
independently of within-series byte comparisons.

| Configuration | Wall median (range), seconds | User median, seconds | Peak RSS median, MiB |
| --- | --- | --- | --- |
| historical | 18.73 (18.56–19.92) | 18.33 | 465.70 |
| before9 | 21.17 (20.58–21.51) | 20.64 | 521.69 |
| after9 | 20.72 (19.84–20.99) | 20.02 | 522.98 |
| before10 | 26.85 (26.27–27.18) | 26.31 | 515.92 |
| after10 | 26.45 (25.97–27.85) | 25.93 | 513.84 |

Wall medians fall by 2.1% for v9 and 1.5% for v10; user medians fall by
3.0% and 1.4%. Ranges overlap and individual pairs move in both directions.
This is a modest provisional result, not demonstrated parity or recovery of
the remaining overhead. Peak memory stays near the preceding compact-header
levels. Compared within this series, cleanup-v9 remains 10.6% slower and 12.3%
higher in median RSS than historical-v9; cleanup-v10 is 27.7% slower than
cleanup-v9. Keep these residual concerns open.

Raw observations in execution order; instructions and cycles are extracted
from the same retained `/usr/bin/time -l` logs, not additional executions:

| Run | Wall s | User s | System s | RSS bytes | Instructions | Cycles |
| --- | --- | --- | --- | --- | --- | --- |
| compiler-v9-1-historical | 18.73 | 18.33 | 0.17 | 488488960 | 433612618614 | 80370314573 |
| compiler-v9-1-before9 | 21.51 | 20.78 | 0.21 | 547291136 | 444898010457 | 90634328490 |
| compiler-v9-1-after9 | 20.99 | 20.69 | 0.17 | 551583744 | 444245343315 | 90179004991 |
| compiler-v10-1-before10 | 26.27 | 25.86 | 0.2 | 539213824 | 563151431900 | 112868530572 |
| compiler-v10-1-after10 | 26.45 | 25.93 | 0.28 | 538804224 | 564214233463 | 113284452195 |
| compiler-v10-2-after10 | 25.97 | 25.51 | 0.26 | 535511040 | 564188663633 | 111614521388 |
| compiler-v10-2-before10 | 26.85 | 26.31 | 0.32 | 540983296 | 563526946619 | 114824626906 |
| compiler-v9-2-after9 | 19.84 | 19.46 | 0.24 | 541523968 | 444279424118 | 85486013462 |
| compiler-v9-2-before9 | 21.17 | 20.64 | 0.31 | 547028992 | 444775563772 | 90106274015 |
| compiler-v9-2-historical | 19.92 | 19.36 | 0.3 | 488325120 | 433456658310 | 84101543604 |
| compiler-v9-3-before9 | 20.58 | 20.16 | 0.26 | 539230208 | 443574813637 | 87713618042 |
| compiler-v9-3-after9 | 20.72 | 20.02 | 0.35 | 548388864 | 444768865646 | 87444101722 |
| compiler-v9-3-historical | 18.56 | 18.22 | 0.21 | 485998592 | 433423667034 | 79419806039 |
| compiler-v10-3-after10 | 27.85 | 27.13 | 0.33 | 539688960 | 564355706212 | 117716047089 |
| compiler-v10-3-before10 | 27.18 | 26.67 | 0.3 | 548225024 | 563420069653 | 116174987192 |

### Reproduction runner

Run from the checkout with the pinned artifacts, after validation, in a fresh
output directory. This first runner requires its two after variants to execute
the cleanup-only VM hash `8d6156f108b318c30e51fc1fbc632a67038d926d4f3455421aa32f4db39bf3cb`.
The executed script below used `./panack-vm` at that stage. To reproduce from
the final checkout, replace only those two after-variant VM paths with
`build/performance-remediation/cleanup-vm`; the final `./panack-vm` contains
the later prefix candidate. The exact execution order is part of the runner:

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-empty-cleanup-pairs';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
const variants={historical:['build/performance-baseline-d5bbd969/panack-vm','v9'],before9:['build/performance-remediation/packed-vm','v9'],after9:['./panack-vm','v9'],before10:['build/performance-remediation/packed-vm','v10'],after10:['./panack-vm','v10']};
for(let round=1;round<=3;round++)for(const variant of [['historical','before9','after9','before10','after10'],['after10','before10','after9','before9','historical'],['before9','after9','historical','after10','before10']][round-1]){
 const workload='compiler',format=variants[variant][1];
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variants[variant][0];
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const row={id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 15 empty-cleanup comparisons passed with byte-identical outputs.');
```

### HTTP classification follow-up

A second isolated step rejects non-`http_` names before scanning the existing
34-name HTTP operation table. The v10 profile contains a 60-sample subtree under
this classification, which every typed builtin currently requests. This change
leaves the table, numeric operation IDs and full-name matching intact. NULL and
short strings are handled by short-circuiting and strncmp. There is no new cache,
metadata or retained allocation. Ordinary-v9 runtime calls skip this classifier;
any v9 timing movement in this step is not evidence of faster HTTP classification.

The preceding cleanup-only binary is pinned as
`build/performance-remediation/cleanup-vm`, hash
`8d6156f108b318c30e51fc1fbc632a67038d926d4f3455421aa32f4db39bf3cb`.
The prefix candidate hash is
`860e78bee5ebb30cc828aee16d92ebf5a9a6dfc5271a607c6c387ab2cffd083d`.
This second comparison holds the cleanup changes fixed. It uses the same source,
artifacts, toolchain and serial timing constraints, again retaining possible
code-placement and desktop variation. This second runner requires `./panack-vm`
to be the final prefix candidate hash
`860e78bee5ebb30cc828aee16d92ebf5a9a6dfc5271a607c6c387ab2cffd083d`;
its before variants use the pinned cleanup-only binary. The exact runner follows:

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-http-prefix-pairs';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
const variants={historical:['build/performance-baseline-d5bbd969/panack-vm','v9'],before9:['build/performance-remediation/cleanup-vm','v9'],after9:['./panack-vm','v9'],before10:['build/performance-remediation/cleanup-vm','v10'],after10:['./panack-vm','v10']};
for(let round=1;round<=3;round++)for(const variant of [['before9','after9','before10','after10'],['after10','before10','after9','before9'],['before9','after9','after10','before10']][round-1]){
 const workload='compiler',format=variants[variant][1];
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variants[variant][0];
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const row={id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 12 HTTP-prefix comparisons passed with byte-identical outputs.');
```

HTTP and closure native contracts pass normally and under ASan/UBSan on the
final prefix candidate, including all 34 exact IDs and NULL/short/near-match
rejections. Focused typed source execution also passes. Earlier native fault,
module and source-retention results above belong to the cleanup-only build;
they were not rerun solely for the subsequently reviewed classifier prefix check.

All 12 follow-up outputs independently match the validated candidate.bc hash.
Together the two experiments made 27 byte-identical full compiler compilations.

| Configuration | Wall median (range), seconds | User median, seconds | Peak RSS median, MiB |
| --- | --- | --- | --- |
| before9 | 21.47 (21.13–22.02) | 20.68 | 526.27 |
| after9 | 20.44 (19.72–20.85) | 20.00 | 519.00 |
| before10 | 26.46 (26.22–27.64) | 25.92 | 519.41 |
| after10 | 25.52 (25.28–25.94) | 24.87 | 517.30 |

The v10 wall median falls 3.6%, from 26.46 to 25.52s, with a 4.1% user-time
reduction. All three v10 pairs improve in this series. The v9 median also falls
4.8%, from 21.47 to 20.44s, despite skipping the changed runtime classifier.
This ordinary control warns against attributing the full measured difference
to prefix rejection: code placement and measurement variability remain possible.
The changes remove concrete redundant work, but the small local sample does not
establish a universal speedup or performance acceptance. No significant retained
memory cost is introduced; observed RSS remains close to the compact-header range.

Final v10 is still 24.9% slower than final v9 in this series. The delivery
maintainer owns the remaining investigation: repeated typed-call contract
construction/resolution/allocation is the next profile-backed candidate. Assess
bounded reuse of live immutable leaf contracts, with owner identity, closed-budget
rejection, reference limits, allocation rollback and final release preserved.
Do not bypass structural or mutable-value checks. The broader workload matrix,
ordinary-v9 attribution, final bootstrap/full checks and explicit owner performance
acceptance remain open. Default-v10 promotion stays held.

Raw follow-up observations (same time-log hardware counters):

| Run | Wall s | User s | System s | RSS bytes | Instructions | Cycles |
| --- | --- | --- | --- | --- | --- | --- |
| compiler-v9-1-before9 | 21.47 | 20.66 | 0.27 | 556089344 | 444360700402 | 90319084832 |
| compiler-v9-1-after9 | 19.72 | 19.37 | 0.22 | 544210944 | 444103768101 | 84821034878 |
| compiler-v10-1-before10 | 26.22 | 25.73 | 0.29 | 544555008 | 564267490242 | 112463661885 |
| compiler-v10-1-after10 | 25.94 | 25.38 | 0.32 | 541786112 | 547243635900 | 110708311563 |
| compiler-v10-2-after10 | 25.52 | 24.87 | 0.3 | 544686080 | 547181646467 | 108690797471 |
| compiler-v10-2-before10 | 27.64 | 26.86 | 0.38 | 544636928 | 564281487604 | 116775289938 |
| compiler-v9-2-after9 | 20.44 | 20 | 0.27 | 546881536 | 444317076833 | 87310226979 |
| compiler-v9-2-before9 | 21.13 | 20.68 | 0.27 | 546521088 | 444242735473 | 90271828689 |
| compiler-v9-3-before9 | 22.02 | 21.37 | 0.35 | 551829504 | 444384693049 | 93099518653 |
| compiler-v9-3-after9 | 20.85 | 20.39 | 0.26 | 540672000 | 444512039452 | 88792076335 |
| compiler-v10-3-after10 | 25.28 | 24.84 | 0.24 | 542425088 | 547063764812 | 108349609272 |
| compiler-v10-3-before10 | 26.46 | 25.92 | 0.31 | 547061760 | 564339919769 | 113137923124 |

## GI#789 compact value header and code-placement investigation, 10 December 2026

This checkpoint tests a bounded memory-layout change and investigates the earlier
v9 timing regression. The sole product change moves two Boolean flags beside
ValueKind, before the schema and snapshot pointers. No field, ownership check,
resource limit or allocation is added or removed. Value storage is internal and
not serialized; native consumers must rebuild against the changed header.

The size probe on this Apple M5 Pro/macOS 26.5 host reports sizeof(Value) 80 bytes,
payload offset 32 and allocator block 80, compared with 88/40/96 previously.
The historical pre-GI#789 VM remains 64/16/64. These are host observations, not
portable ABI constants. Schema and snapshot accounting continues to charge the
actual sizeof(Value), so the same budget can now admit more headers.

### Checks and pinned inputs

The full native module suite, 6,828 allocation-failure checks and snapshot normal/
fault tests pass normally and under ASan/UBSan. Source-free large-array and retained
nominal-tree programs pass as saved v9/v10 artifacts normally and under sanitizers.
The public CLI collections and stdlib fixture outputs match their expected files.
Independent code review found no positional initialisers, raw Value serialization,
fixed-offset use or stable ABI dependency. Existing ownership and exact-budget
checks exercise the changed allocation size; no field-order test was added merely
to mirror the implementation. Sanitizers use the same flags and settings as the
preceding checkpoint. Policy, browser-runtime bundle and documentation checks
also pass. Final independent review verified the arithmetic, raw observations,
artifact hashes, reproduction runners and status consistency with no actionable
findings. Final full validation and performance acceptance remain open.

Compiler artifacts and source are unchanged from the preceding measurements.
All timed outputs must match byte for byte. Default-O2 builds use the same Apple
Clang 21 and libraries. Timings are sequential, with no competing project builds
or tests, after the focused checks finish. Desktop services, CPU frequency and
OS page-cache state are uncontrolled. No incremental application cache is enabled.
These are exploratory local measurements, not a statistical acceptance claim.

| VM | SHA-256 |
| --- | --- |
| Historical d5bbd969, v9 | `1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d` |
| Resolver-optimised 3d2cc40d, header 88 | `a2c21ad07b093033618e01386e5b0ba25e467a739cb33cda651eb3e839667977` |
| Compact-header candidate | `da01e0b9e5fa4457427033a6bfc660592650a580b385e0308b48bdf7454f7190` |

The workload is compilation of src/compiler/main.panack. Three rotated rounds
compare historical-v9, resolver-v9, compact-v9, resolver-v10 and compact-v10.
The exact order and runner are retained below. This compares the new header with
its direct predecessor as well as a historical reference; it does not attribute
all differences between the historical and current VMs to the header. The header
experiment changes allocation class, payload offsets and generated code together;
it cannot isolate their individual timing effects.

### Code-placement control

A separate archive pins every non-schema source file at 3d2cc40d and substitutes
only schema.c from d30492f4 or 3d2cc40d. Both controls share the same non-schema
objects and link schema.o last among project objects. This holds 421 measured non-schema project text symbols at identical link-time
addresses, including execute,
value_new, retain and release. Library text and imported-call stubs still move
by 128 bytes. Runtime addresses remain subject to ASLR; library/stub targets and relocation
bytes are not held fixed. The control does not prove the cause of a timing
change by itself.
It uses the preceding 88-byte header, independently of the product header change.

Control hashes: older resolver
`71ea45455d6a7fe304fb50ab5fb7abb4e93098291789ed0a2974281efadb43d9`,
newer resolver
`2582a08442adbc7f8416b7b0ff605cb3872e57800d5a80070df5a8d7f463c638`.
Both use default-O2 flags/libraries. The build uses one pinned archive and the
Makefile's existing object compilation rules, with a separate control link list.
Eight full v9 compiler-source compilations run in ABBA, BAAB order, A=older
resolver and B=newer resolver, only after the header matrix completes. Wall/CPU,
RSS, instruction and cycle counts are retained along with byte comparisons.

### Measurements and disposition

All 23 timed outputs were independently checked against the validated v9
compiler artifact SHA-256
`dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`.
This is in addition to each runner's byte-for-byte comparison between executions.

| Configuration | Wall median (range), seconds | Peak RSS median (range), MiB |
| --- | --- | --- |
| historical | 18.73 (18.66–18.79) | 462.03 (459.06–464.33) |
| schema9 | 21.47 (21.05–22.49) | 584.13 (584.06–590.63) |
| packed9 | 21.78 (20.58–24.92) | 521.91 (515.36–529.83) |
| schema10 | 28.21 (26.39–31.00) | 579.23 (571.02–581.03) |
| packed10 | 28.40 (28.13–29.24) | 520.20 (513.97–521.42) |

The compact header reduces median RSS by 62.22 MiB (10.7%) for v9 and
59.03 MiB (10.2%) for v10 against the preceding resolver-optimised VM. Wall
medians are 1.4% and 0.7% higher respectively, with overlapping ranges and
substantial variation in the second round. These runs demonstrate a useful
memory reduction, not a speedup or timing parity. Current v9 remains 16.3%
slower and 13.0% higher in median RSS than the historical reference in this
series. Current v10 remains 30.4% slower than current v9. These residual costs
remain open under the owner's rejected-overhead remediation plan.

The separate code-placement controls give older/newer resolver wall medians
21.785/22.050s (+1.2%), ranges 21.59–22.15/21.65–22.36s, and user medians
21.165/21.240s. This series does not reproduce the earlier 5.8% magnitude.
It supports investigating link layout and measurement variability, but does
not prove either caused the earlier change or establish no v9 regression.
The remaining library/stub movement and uncontrolled desktop conditions limit
causal inference. Keep the original result visible until broader repeated
measurements resolve it or the owner explicitly accepts a disposition.

Raw observations, in execution order (RSS in bytes):

| Run | Wall s | User s | System s | Peak RSS |
| --- | --- | --- | --- | --- |
| compiler-v9-1-historical | 18.73 | 18.41 | 0.14 | 484474880 |
| compiler-v9-1-schema9 | 21.05 | 20.4 | 0.16 | 612499456 |
| compiler-v9-1-packed9 | 20.58 | 20.32 | 0.15 | 540393472 |
| compiler-v10-1-schema10 | 26.39 | 26.03 | 0.17 | 609255424 |
| compiler-v10-1-packed10 | 28.13 | 27.52 | 0.36 | 546750464 |
| compiler-v10-2-packed10 | 28.4 | 27.62 | 0.45 | 538935296 |
| compiler-v10-2-schema10 | 31 | 29.3 | 0.68 | 598753280 |
| compiler-v9-2-packed9 | 24.92 | 23.18 | 0.72 | 547258368 |
| compiler-v9-2-schema9 | 22.49 | 21.88 | 0.33 | 619315200 |
| compiler-v9-2-historical | 18.66 | 18.31 | 0.23 | 486883328 |
| compiler-v9-3-schema9 | 21.47 | 21.05 | 0.27 | 612433920 |
| compiler-v9-3-packed9 | 21.78 | 21.37 | 0.24 | 555565056 |
| compiler-v9-3-historical | 18.79 | 18.52 | 0.15 | 481361920 |
| compiler-v10-3-packed10 | 29.24 | 28.29 | 0.44 | 545472512 |
| compiler-v10-3-schema10 | 28.21 | 27.56 | 0.42 | 607371264 |

| Control run | Wall s | User s | System s | Peak RSS | Instructions | Cycles |
| --- | --- | --- | --- | --- | --- | --- |
| compiler-v9-1-before | 22.15 | 21.18 | 0.29 | 607698944 | 443774501066 | 91388808302 |
| compiler-v9-2-after | 22.31 | 21.24 | 0.38 | 611368960 | 444334837120 | 92018290794 |
| compiler-v9-3-after | 21.79 | 21.24 | 0.31 | 605159424 | 444105035408 | 92127159898 |
| compiler-v9-4-before | 21.8 | 21.15 | 0.33 | 602193920 | 444481474182 | 91120216021 |
| compiler-v9-5-after | 22.36 | 21.75 | 0.35 | 606928896 | 444163763530 | 93550235129 |
| compiler-v9-6-before | 21.59 | 20.88 | 0.38 | 605601792 | 444542781631 | 90274531488 |
| compiler-v9-7-before | 21.77 | 21.33 | 0.28 | 603373568 | 443674672715 | 91855445597 |
| compiler-v9-8-after | 21.65 | 21.17 | 0.3 | 598736896 | 444070403999 | 91464575236 |

### Follow-up diagnostic profile

A separate untimed compact-header v10 compiler run produced identical output.
Sampling started three seconds after launch, requested 30 seconds at 10ms, and
ended when the process exited, yielding 2,331 main-thread samples. Top-of-stack
counts include vm_execution_advance 533, release 187, strcmp 150, allocator free
145, value_equal 136, allocator tiny allocation 114, stack_push 106, local_get 70,
vm_schema_resolve 51, new_handle 42 and memset 22. Counts are sampled stacks,
not elapsed-time percentages or a whole-run cost breakdown. The earlier profile
had a different sample window; raw counts are not directly comparable.

The delivery maintainer's next step is to compare matching v9/v10 profiles and
attribute dispatch, allocation, reference-counting and structural-check costs
before choosing another bounded optimisation. The broader cache/runtime and
composed-concurrency matrix, final bootstrap/full checks and explicit owner
performance acceptance remain required. Default-v10 promotion stays held.
There is no website impact: this is internal allocation layout with no published
syntax, API or release change.

Diagnostic runner (separate from timed measurements):

```javascript
const fs=require('node:fs');const {spawn,spawnSync}=require('node:child_process');
const out='/tmp/panack-packed-profile';
fs.mkdirSync(out,{recursive:true});
const root=process.cwd();
const child=spawn('./panack-vm',['run','build/probes/production-typed-compiler.bc','compile','src/compiler/main.panack','-o',out+'/profile.bc'],{env:{...process.env,PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root},stdio:['ignore','ignore','pipe']});
let err='';child.stderr.on('data',d=>err+=d);
let sampler;
setTimeout(()=>{sampler=spawn('/usr/bin/sample',[String(child.pid),'30','10','-file',out+'/typed-sample.txt'],{stdio:'ignore'});},3000);
child.on('close',code=>{if(code)throw Error(err);const a=fs.readFileSync(out+'/profile.bc'),b=fs.readFileSync('build/compiler/candidate.bc');if(!a.equals(b))throw Error('profile output differs');fs.unlinkSync(out+'/profile.bc');console.log('Independent diagnostic profile completed; output identical.');});
```

### Layout investigation reproduction runners

Control construction uses a fresh archive of
`3d2cc40dcf02fa00dd85e9da6c68060b7a9aff19` under
`build/performance-remediation/layout-control/source`. Extract
`src/vm/schema.c` from `d30492f42c4e7bd3c009b86d0038c61dbf43fcfd`
into the sibling `pre-schema/schema.c`. All 2,618 archived tracked files were
verified against the pinned revision before building. Put this control.mk in
the parent of source, then run
`make -C source -f Makefile -f ../control.mk -j4 layout-controls`:

```make
NON_SCHEMA_OBJECTS := $(filter-out $(BUILD_DIR)/vm/schema.o,$(VM_OBJECTS))
CONTROL_DIR := ..
.PHONY: layout-controls
layout-controls: $(CONTROL_DIR)/before-vm $(CONTROL_DIR)/schema-vm
$(CONTROL_DIR)/pre-schema/schema.o: $(CONTROL_DIR)/pre-schema/schema.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -MMD -MP -c $< -o $@
$(CONTROL_DIR)/before-vm: $(NON_SCHEMA_OBJECTS) $(CONTROL_DIR)/pre-schema/schema.o
	$(CC) $(CFLAGS) $(LDFLAGS) $(NON_SCHEMA_OBJECTS) $(CONTROL_DIR)/pre-schema/schema.o -o $@ $(LDLIBS)
$(CONTROL_DIR)/schema-vm: $(NON_SCHEMA_OBJECTS) $(BUILD_DIR)/vm/schema.o
	$(CC) $(CFLAGS) $(LDFLAGS) $(NON_SCHEMA_OBJECTS) $(BUILD_DIR)/vm/schema.o -o $@ $(LDLIBS)
```

Both runners execute from the checkout after the pinned builds and focused
checks. Run them sequentially in the following order, using fresh output directories.

**Header matrix**

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-value-layout-pairs';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
const variants={historical:['build/performance-baseline-d5bbd969/panack-vm','v9'],schema9:['build/performance-remediation/schema-vm','v9'],packed9:['./panack-vm','v9'],schema10:['build/performance-remediation/schema-vm','v10'],packed10:['./panack-vm','v10']};
for(let round=1;round<=3;round++)for(const variant of [['historical','schema9','packed9','schema10','packed10'],['packed10','schema10','packed9','schema9','historical'],['schema9','packed9','historical','packed10','schema10']][round-1]){
 const workload='compiler',format=variants[variant][1];
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variants[variant][0];
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const row={id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 15 layout comparisons passed with byte-identical outputs.');
```

**Resolver link-order control**

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-binary-layout-control';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
let serial=0;for(const variant of ['before','after','after','before','after','before','before','after']){
 const workload='compiler',format='v9',round=++serial;
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variant==='before'?'build/performance-remediation/layout-control/before-vm':'build/performance-remediation/layout-control/schema-vm';
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const instructions=r.stderr.match(/(\d+)\s+instructions retired/),cycles=r.stderr.match(/(\d+)\s+cycles elapsed/);if(!instructions||!cycles)throw Error('hardware counts missing');
 const row={instructions:+instructions[1],cycles:+cycles[1],id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 8 ABBA/BAAB executions passed with byte-identical outputs.');
```

## GI#789 schema-resolution remediation, 10 December 2026

This is the first optimisation checkpoint under the rejected-overhead remediation
plan. It changes resolution work without adding a cache, changing Value layout,
raising budgets or bypassing owner/binder/guard validation. It does not establish
performance acceptance or complete the concurrency programme.

The candidate resolves validated leaves directly after the existing admission
checks. Compound resolution uses the retained guard index, initialises depths
when visited and releases only the successfully resolved prefix. It no longer
clears the entire resolved-handle table or builds every guard base for each call.
Graph visit-state clearing remains for compound roots; no additional retained
metadata or workspace capacity is introduced.

### Validation and provenance

The preceding VM is the pinned binary from the initial investigation, SHA-256
`2cabf4072b20340a9e2c2249efab93e433c5bf8c77102af618426ecf8e7dfac4`.
The candidate VM SHA-256 is
`a2c21ad07b093033618e01386e5b0ba25e467a739cb33cda651eb3e839667977`.
It was built with the same default -O2 toolchain/libraries at base commit
`d30492f4` plus the reviewed resolver change. Compiler artifacts and compiler
source are unchanged from the initial comparison below. The historical VM is
still d5bbd969; it is not the slower pre-optimisation candidate.

Full native module contracts and all 6,828 native allocation-failure cases passed
normally and under ASan/UBSan. The new regression overwrites an unresolved handle
slot with arithmetic scratch before failed compound resolution, then checks
NULL output, exact budget restoration and a successful retry. Independent review
identified this coverage gap in the initial fixture; it was addressed before the
final checks. Source-free generic inference/explicit-argument tests and large
array tests pass; large arrays also pass under ASan/UBSan. Sanitizers use
-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined with leak detection
disabled and UBSan halt-on-error. Native allocation accounting remains checked.

Focused checks apply to this coordinated development batch. Final bootstrap,
canonical full validation, hosted integration and performance acceptance remain
pending. No default writer, seed, stable installation or website change is made.

### Measurement method

The same Mac, source files and saved compiler artifacts are used as in the
initial investigation below. For each compiler-source/stdlib-fixture workload
and v9/v10 compiler representation, run three before/after pairs in the order
before/after, after/before, before/after. These are alternating exploratory pairs,
not a fully counterbalanced study. Every output is checked byte for byte.
No project build or test runs alongside timing. Desktop services, CPU frequency
and OS page-cache state remain uncontrolled. Application incremental caching
is disabled; outputs remain v9, and the stdlib fixture is compiled rather than
executed. A preliminary candidate self-build took 27.64s and produced identical
output; it is excluded from the repeated comparison.

### Repeated resolver comparisons

All 24 executions completed with byte-identical output for each workload, matching
the artifact hashes in the initial investigation. Each cell below summarises three
runs; raw observations follow. RSS is reported independently of typed charges.

| Workload/compiler | Before wall median (range), s | After wall median (range), s | Before/after median RSS, MiB |
| --- | --- | --- | --- |
| compiler/v10 | 45.21 (44.55–45.71) | 28.33 (27.18–29.01) | 570.88 / 576.06 |
| compiler/v9 | 21.93 (21.40–22.23) | 22.86 (20.86–23.01) | 584.11 / 575.78 |
| stdlib/v10 | 0.79 (0.78–0.80) | 0.47 (0.44–0.48) | 36.03 / 36.55 |
| stdlib/v9 | 0.31 (0.30–0.31) | 0.30 (0.30–0.30) | 38.89 / 38.91 |

| Sample | Wall s | User s | System s | Peak RSS bytes |
| --- | --- | --- | --- | --- |
| compiler-v10-1-before | 44.55 | 43.64 | 0.31 | 603471872 |
| compiler-v10-1-after | 28.33 | 27.60 | 0.30 | 601571328 |
| compiler-v10-2-after | 27.18 | 26.78 | 0.20 | 607617024 |
| compiler-v10-2-before | 45.21 | 43.83 | 0.50 | 591052800 |
| compiler-v10-3-before | 45.71 | 44.57 | 0.41 | 598605824 |
| compiler-v10-3-after | 29.01 | 28.40 | 0.27 | 604045312 |
| compiler-v9-1-before | 21.93 | 21.30 | 0.32 | 602652672 |
| compiler-v9-1-after | 22.86 | 22.26 | 0.30 | 610861056 |
| compiler-v9-2-after | 23.01 | 21.94 | 0.48 | 603750400 |
| compiler-v9-2-before | 21.40 | 20.72 | 0.44 | 617938944 |
| compiler-v9-3-before | 22.23 | 21.70 | 0.34 | 612483072 |
| compiler-v9-3-after | 20.86 | 20.30 | 0.29 | 600817664 |
| stdlib-v10-1-before | 0.80 | 0.78 | 0.01 | 37781504 |
| stdlib-v10-1-after | 0.47 | 0.45 | 0.00 | 38322176 |
| stdlib-v10-2-after | 0.44 | 0.42 | 0.00 | 38207488 |
| stdlib-v10-2-before | 0.78 | 0.76 | 0.01 | 37945344 |
| stdlib-v10-3-before | 0.79 | 0.77 | 0.01 | 37748736 |
| stdlib-v10-3-after | 0.48 | 0.47 | 0.01 | 38453248 |
| stdlib-v9-1-before | 0.30 | 0.28 | 0.01 | 40992768 |
| stdlib-v9-1-after | 0.30 | 0.29 | 0.00 | 40763392 |
| stdlib-v9-2-after | 0.30 | 0.29 | 0.00 | 40796160 |
| stdlib-v9-2-before | 0.31 | 0.30 | 0.00 | 40779776 |
| stdlib-v9-3-before | 0.31 | 0.29 | 0.00 | 40730624 |
| stdlib-v9-3-after | 0.30 | 0.29 | 0.00 | 40894464 |

Typed full-compiler compilation improves 37.3% by median, and the stdlib fixture
improves 40.5%. This is a substantial development improvement, not acceptance:
current-v10 compilation remains slower than v9 and the historical baseline.
The first two v9 pairs were slower on the candidate but the third was faster;
the median increase is 4.2% with overlapping ranges. That variation does not
establish either a regression cause or performance parity. A bounded balanced-order
follow-up is required below before interpreting the ordinary execution effect.

### Balanced v9 follow-up

Because the first v9 pairs changed direction, an eight-run follow-up used the
same binaries and inputs in ABBA, BAAB order (A=before, B=candidate), after the
padding control completed. All outputs match byte for byte. Median wall time is
20.695s before and 21.890s after, an increase of 5.8%; ranges are 20.61–22.22s and
21.00–22.86s. This remains an unresolved regression observation, not evidence of
parity or a cost accepted by the owner. The checkpoint is provisional.

The v9 runtime bypasses typed resolution, but the changed schema object also
changes downstream binary layout. Inspection found allocation/refcount symbols
moved 164 bytes while execute retained its address. This is an attribution lead,
not a demonstrated cause. Next action is a controlled relinking/layout comparison
alongside the value-layout experiment, with the delivery maintainer responsible.
If the cost persists, revise or revert the affected optimisation rather than
carrying the regression into acceptance. Do not label these observations noise.

| Run | Variant | Wall s | User s | System s | RSS bytes | Instructions | Cycles |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | before | 22.22 | 21.69 | 0.36 | 610451456 | 444087805449 | 94070090370 |
| 2 | after | 22.86 | 21.60 | 0.61 | 600965120 | 445204040103 | 94238065348 |
| 3 | after | 21.40 | 20.85 | 0.36 | 604209152 | 444420442233 | 90436161276 |
| 4 | before | 20.62 | 20.21 | 0.29 | 601899008 | 443630677528 | 87596978158 |
| 5 | after | 21.00 | 20.48 | 0.33 | 606732288 | 444587049632 | 88831142380 |
| 6 | before | 20.61 | 20.17 | 0.29 | 607191040 | 443650997132 | 87351959090 |
| 7 | before | 20.77 | 20.35 | 0.30 | 610861056 | 444071774781 | 88207910737 |
| 8 | after | 22.38 | 21.74 | 0.36 | 604143616 | 443851540743 | 94291735157 |

### Value allocation-size control

A second experiment keeps the historical d5bbd969 VM unchanged except for adding
`unsigned char attribution_padding[24];` after Value.key_forbidden in an isolated
source archive. It runs the same frozen v9 compiler on the same current source.
This is an experimental control, not a proposed product change. Its binary hash is
`d0b92e942127e43f060e36375408becf29c6ab19ea81a9a4e83012f931347ef9`.
Build command: `make -C build/performance-remediation/padded-baseline CFLAGS=-O2 panack-vm`.

A separate C probe reports sizeof(Value), offsetof(Value, as), and malloc_size of
a calloc-allocated Value, compiled against each revision's header with the same
compiler. On this Mac:

| Header | sizeof(Value) | Union offset | Allocator block bytes |
| --- | --- | --- | --- |
| Historical | 64 | 16 | 64 |
| Current | 88 | 40 | 96 |
| Padded historical control | 88 | 40 | 96 |

The allocation-class increase is 32 bytes, although the requested struct increase
is 24 bytes. It applies to ordinary allocated v9 values even with no typed metadata.
Three alternating historical/control pairs run after the schema measurements,
with no competing project work, checking each emitted compiler byte for byte.
This isolates the effects of larger headers, allocation classes and shifted value
payload offsets together; it cannot separate those effects from each other or
prove that every byte of the current VM's RSS increase has the same cause.

### Allocation-size control results

All six runs produced the identical current v9 compiler artifact. Median peak
RSS was 461.70 MiB unmodified and 576.91 MiB padded; median wall time was 19.22s
and 21.44s respectively. The control reproduces a similar memory increase to the
current VM while adding no schema execution, worker machinery or compiler-source
changes. This supports Value layout/allocation size as a major contributor, not
an exact decomposition of current RSS. The controls also suggest a timing cost,
but do not identify which part of layout/allocation behaviour causes it.

| Sample | Wall s | User s | System s | Peak RSS bytes |
| --- | --- | --- | --- | --- |
| 1-old | 20.01 | 19.40 | 0.34 | 492339200 |
| 1-padded | 22.72 | 21.62 | 0.42 | 606420992 |
| 2-padded | 21.44 | 20.98 | 0.32 | 600702976 |
| 2-old | 19.02 | 18.64 | 0.23 | 484130816 |
| 3-old | 19.22 | 18.77 | 0.27 | 481951744 |
| 3-padded | 20.41 | 19.92 | 0.32 | 604930048 |

Next memory experiment: assess a field-order change that reduces padding without
removing metadata, then measure allocator class and paired v9/v10 workloads before
retaining it. If that is insufficient, assess optional metadata storage with its
indirection, allocation and lifetime costs. Neither experiment is implemented by
this checkpoint. The existing memory overhead remains rejected.

### Remediation reproduction runners

These runners were executed sequentially from the checkout. Prepare the pinned
binaries described above, then save each runner outside the source tree and use
a fresh output directory. Samples retain wall/user/system seconds and RSS bytes.

**Schema before/after**

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-schema-pairs';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
for(const workload of ['compiler','stdlib'])for(const format of ['v10','v9'])for(let round=1;round<=3;round++)for(const variant of round===2?['after','before']:['before','after']){
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variant==='before'?'build/performance-remediation/before-vm':'./panack-vm';
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const row={id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 24 paired executions passed with byte-identical outputs.');
```

**Historical allocation-size control**

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process');
const root=process.cwd(),out='/tmp/panack-padding-pairs';fs.mkdirSync(out,{recursive:true});
const rows=[],expected=fs.readFileSync('build/compiler/candidate.bc');
for(let round=1;round<=3;round++)for(const variant of round===2?['padded','old']:['old','padded']){
 const vm=variant==='old'?'build/performance-baseline-d5bbd969/panack-vm':'build/performance-remediation/padded-baseline/panack-vm';
 const id=`${round}-${variant}`,artifact=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run','build/compiler/candidate.bc','compile','src/compiler/main.panack','-o',artifact],{env:{...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root},encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 if(!fs.readFileSync(artifact).equals(expected))throw Error(id+' output differs');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);if(!t||!rss)throw Error('timer missing');
 const row={id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1]};rows.push(row);fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(artifact);
}
```

**Balanced v9 follow-up**

```javascript
const fs=require('node:fs'),{spawnSync}=require('node:child_process'),crypto=require('node:crypto');
const root=process.cwd(),out='/tmp/panack-v9-followup';fs.mkdirSync(out,{recursive:true});
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
const rows=[]; const outputs={};
let serial=0;for(const variant of ['before','after','after','before','after','before','before','after']){
 const workload='compiler',format='v9',round=++serial;
 const id=`${workload}-${format}-${round}-${variant}`;
 const vm=variant==='before'?'build/performance-remediation/before-vm':'./panack-vm';
 const compiler=format==='v9'?'build/compiler/candidate.bc':'build/probes/production-typed-compiler.bc';
 const source=workload==='compiler'?'src/compiler/main.panack':'tests/functional/cases/stdlib/main.panack';
 const output=out+'/'+id+'.bc';
 const r=spawnSync('/usr/bin/time',['-l',vm,'run',compiler,'compile',source,'-o',output],{env,encoding:'utf8',timeout:180000});
 fs.writeFileSync(out+'/'+id+'.time',r.stderr||'');if(r.error||r.status!==0)throw Error(id+': '+r.error+' '+r.stderr);
 const bytes=fs.readFileSync(output);outputs[workload]??=bytes;if(!bytes.equals(outputs[workload]))throw Error(id+' byte mismatch');
 const t=r.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/),rss=r.stderr.match(/(\d+)\s+maximum resident set size/);
 if(!t||!rss)throw Error('timer missing');
 const instructions=r.stderr.match(/(\d+)\s+instructions retired/),cycles=r.stderr.match(/(\d+)\s+cycles elapsed/);if(!instructions||!cycles)throw Error('hardware counts missing');
 const row={instructions:+instructions[1],cycles:+cycles[1],id,wall:+t[1],user:+t[2],sys:+t[3],rss:+rss[1],sha256:crypto.createHash('sha256').update(bytes).digest('hex')};rows.push(row);
 fs.writeFileSync(out+'/samples.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(row));fs.unlinkSync(output);
}
console.log('All 8 ABBA/BAAB executions passed with byte-identical outputs.');
```

## GI#789 compiler and VM performance investigation, 10 December 2026

This investigation begins the agreed performance acceptance work at `77ab7a82`.
It does not establish programme acceptance or change the default v9 writer.
The delivery maintainer owns profiling, fixes and remeasurement; unresolved
regressions remain subject to owner acceptance.

### Earlier optimisation audit

Source inspection found the following mechanisms still present. Their presence
does not establish preserved performance under typed execution.

| Earlier work | Current mechanism and remaining question |
| --- | --- |
| Persistent array append, `d24b8f2b` | Prefix/extension sharing and geometric capacity remain; typed arrays also maintain a nominal summary. Measure copying and allocation costs. |
| Indexed verifier dependencies, `79aa65e4` | Work-queue traversal remains, with the 4,001-function reverse-chain regression fixture. Historical timings are not current end-to-end evidence. |
| Declaration indexes and binding reuse, `f8c04f84`, `c789c488` | Ordered declarations retain indexes and matching snapshots reuse diagnostics. Measure the complete compiler workload. |
| Persisted compiler reuse, `8844b90b`, `6f5d2b5e`, `da76c838`, `cee968ef`, `158c24ea` | Encoded functions, shared types and unchanged-build parsing avoidance remain. Fresh compilation does not exercise the incremental benefits. |
| VM calls and locals, `1b1c188c`, `f5510b29`, `56396692` | Verified direct-call links, indexed local slots and classified builtins remain. Typed frame admission adds checks around them. |
| Allocation reductions, `99aaaf16`, `f25c8501`, `fe674e8c`, `04abb175`, `c6a30f49`, `248b056d`, `a5473be6` | Direct concatenation, string metadata reuse, lazy collection indexes, small call buffers, immortal scalars and execution-local literals remain. Larger Value headers and typed metadata require measurement. |

The November name-lookup traversal trial was discarded after its comparison did
not show an improvement; it is not an adopted optimisation to preserve. Existing
native module, fault and resumable tests cover the mechanisms above; this audit
inspected those checks rather than rerunning them. The previous development batch
records its own successful focused and sanitizer checks.

### Comparison method

The historical VM is `d5bbd969a344b42727a921492a9ed6766fd80709`, immediately
before GI#789 native workers. It already has the older async/resumable facilities.
It is built from an archive in this checkout using the default `-O2`, the same
Apple Clang 21.0.0 toolchain and library configuration as the current VM. Both
execute the identical current v9 compiler on the identical current source tree.
A separate comparison runs the current saved v10 compiler on the current VM.
Thus the historical/current v9 comparison measures VM changes, while v9/v10 also
changes compiler representation and typed execution work.

Build provenance was checked after measurement, outside the timed runs:

```sh
mkdir -p build/performance-baseline-d5bbd969
git archive d5bbd969 | tar -x -C build/performance-baseline-d5bbd969
make -C build/performance-baseline-d5bbd969 -j4 panack-vm
make -j4 BUILD_DIR=build/performance-current build/performance-current/vm/panack-vm
```

All 43 freshly built current VM object files were byte-identical to the measured
VM's object files. Compile flags were `-O2 -std=c11 -Wall -Wextra -Werror -pedantic`,
with `-pthread` and the Homebrew OpenSSL include directory; linking used
`-lcurl -pthread -lz` and the Homebrew static `libcrypto.a`. The separately named
rebuilt executable has a different binary hash and was not substituted into the
measurements. No sanitizer instrumentation was used.

Both compiler representations use the current compiler source. Compiler and
executable bytecode-writer sources are unchanged since `e584a6d5`; subsequent
bytecode-directory changes are informational format documentation. The saved v10
compiler was regenerated after timing using the opt-in writer, then decoded from
hex and compared byte for byte with the measured artifact:

```sh
env PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" PANACKELTY_BOOTSTRAP_ROOT="$PWD" \
  ./panack-vm run build/probes/typed-execution.bc --project src/compiler/main.panack > compiler-v10.hex
```

The comparison passed at 1,683,621 bytes. The writer artifact SHA-256 is
`c44c3891652f349c8c052c9c60828cdf1580193a3870b08b5b49b3b5c3e0b0d8`;
its source is `tests/runner/typed_execution.panack`. The legacy
`build/compiler/candidate.sha256` stamp is stale and was not used as evidence;
all reported hashes were calculated from the actual artifact bytes.

The v9 compiler was also regenerated from the retained bootstrap seed and compared
byte for byte with the measured candidate; this passed:

```sh
env PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" PANACKELTY_BOOTSTRAP_ROOT="$PWD" \
  ./panack-vm run bootstrap/compiler-v9.bc compile src/compiler/main.panack -o compiler-v9-regenerated.bc
cmp compiler-v9-regenerated.bc build/compiler/candidate.bc
```

The seed SHA-256 is
`73ade0fde36d60c196564a13140f7cfe8aca031e7b5a7460b2fac65ed66d6576`.

Host: Apple M5 Pro, arm64, macOS 26.5 (25F71). Commands run sequentially, without
concurrent project builds or tests. Normal desktop/background services remain
active; operating-system page caches and CPU frequency are uncontrolled. These
are local repeated observations, not an isolated laboratory result. Application
incremental caching is not enabled in this first comparison.

Artifact SHA-256 values:

| Artifact | SHA-256 |
| --- | --- |
| Historical VM | `1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d` |
| Current VM | `2cabf4072b20340a9e2c2249efab93e433c5bf8c77102af618426ecf8e7dfac4` |
| Current v9 compiler | `dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8` |
| Saved v10 compiler | `fde9e0e5574d646a1a586d9f3ac50a07072007cb8de987d038b8750afe9087f8` |

For each workload the three round orders are historical/v9/v10, v10/v9/historical,
then v9/historical/v10. Every command must exit successfully and every emitted
artifact must match the other variants byte for byte. The timer is outside the
VM process and includes artifact loading, verification, compilation and teardown:

```sh
env PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" PANACKELTY_BOOTSTRAP_ROOT="$PWD" \
  /usr/bin/time -l "$vm" run "$compiler" compile "$source" -o "$output"
```

The sources are `src/compiler/main.panack` and
`tests/functional/cases/stdlib/main.panack`. Report wall and user/system CPU
seconds and peak RSS bytes separately from typed retained-budget charges.

### Repeated measurements

All 18 commands exited successfully. All compiler-source outputs match the v9
compiler hash above; all stdlib-fixture outputs have SHA-256
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
The compiled stdlib fixture was not executed in these measurements. All outputs
are default v9, so this does not measure v10 artifact generation.

| Workload | VM/compiler | Median wall seconds (range) | Median peak RSS MiB |
| --- | --- | --- | --- |
| compiler | Historical VM / v9 | 18.95 (18.74–19.70) | 460.56 |
| compiler | Current VM / v9 | 21.49 (20.66–22.04) | 574.44 |
| compiler | Current VM / v10 | 42.65 (42.32–43.09) | 571.75 |
| stdlib | Historical VM / v9 | 0.29 (0.29–0.30) | 36.59 |
| stdlib | Current VM / v9 | 0.29 (0.28–0.30) | 38.64 |
| stdlib | Current VM / v10 | 0.75 (0.73–0.75) | 35.98 |

Raw samples (RSS is bytes; CPU columns are seconds):

| Sample | Wall | User | System | Peak RSS |
| --- | --- | --- | --- | --- |
| compiler-1-old | 19.70 | 18.89 | 0.30 | 487866368 |
| compiler-1-v9 | 20.66 | 20.19 | 0.32 | 602341376 |
| compiler-1-v10 | 43.09 | 42.31 | 0.53 | 599523328 |
| compiler-2-v10 | 42.32 | 41.60 | 0.43 | 613892096 |
| compiler-2-v9 | 22.04 | 21.58 | 0.31 | 609026048 |
| compiler-2-old | 18.95 | 18.55 | 0.27 | 482934784 |
| compiler-3-v9 | 21.49 | 21.08 | 0.30 | 601686016 |
| compiler-3-old | 18.74 | 18.39 | 0.24 | 482279424 |
| compiler-3-v10 | 42.65 | 41.70 | 0.54 | 598753280 |
| stdlib-1-old | 0.30 | 0.29 | 0.00 | 38371328 |
| stdlib-1-v9 | 0.28 | 0.28 | 0.00 | 40534016 |
| stdlib-1-v10 | 0.75 | 0.74 | 0.00 | 37699584 |
| stdlib-2-v10 | 0.75 | 0.74 | 0.00 | 37748736 |
| stdlib-2-v9 | 0.30 | 0.29 | 0.00 | 40517632 |
| stdlib-2-old | 0.29 | 0.28 | 0.00 | 38371328 |
| stdlib-3-v9 | 0.29 | 0.28 | 0.00 | 40517632 |
| stdlib-3-old | 0.29 | 0.28 | 0.00 | 38240256 |
| stdlib-3-v10 | 0.73 | 0.72 | 0.00 | 37732352 |

Full compiler compilation has a 13.4% higher median wall time and 24.7% higher
median RSS on the current VM with identical v9 input. Typed execution has a
98.5% higher median wall time than current v9, with similar peak RSS in this
workload. These are material open concerns, not accepted costs. Three repetitions
on a desktop do not establish statistical confidence or identify the responsible
change. The small stdlib workload has equal historical/current v9 wall medians
at the timer's resolution; typed execution costs more there too.

Incremental-cache benefits, general saved-program performance, worker scaling,
queue throughput, cancellation/drain and allocation-count attribution remain
unmeasured. The first unreported-order exploratory pair took 20.58s (v9) and
42.14s (v10); those runs warmed application inputs and are excluded from the
three-round table. Round orders are rotated, not fully counterbalanced.

### Diagnostic profile and next optimisation work

A separate untimed current-v10 compiler run was sampled with `/usr/bin/sample PID 30 10 -file
REPORT`, starting roughly three seconds after launch. Its output again matched
the v9 compiler bytes. Of 2,713 sampled main-thread stacks, top-of-stack totals
included 529 in `vm_schema_resolve`, 401 in `_platform_memset`, 59 in
`schema_graph_order` and 36 in `frame_push_typed`. These are sample counts from
part of one execution, not percentages of total compilation time or a predicted
speedup. The call tree places repeated clearing beneath schema resolution, but
not every memset sample can be attributed to that path from the flat totals.

The next optimisation experiment is to reduce repeated schema-resolution work
and scratch clearing while preserving binder identity, closed-owner behaviour,
resource accounting and failure rollback. Measure the change against this pinned
candidate, retain negative/fault tests and review before treating it as a benefit.
A separate memory investigation must explain the v9 RSS increase, including
Value layout and allocation classes. Typed-call function-table scanning is another
bounded candidate, but the profile does not justify treating it as the main cause.
An independent C `sizeof` probe against each revision's `value.h` reports
historical/current sizes of 64/88 bytes for Value, 40/48 for Sequence and 32/40
for NamedValues on this host. The 37.5% Value-header increase applies to ordinary
allocated v9 values too. It is a concrete attribution lead, not proof that header
size alone explains the 24.7% RSS change; live counts and allocator classes still
need measurement.
The delivery maintainer owns these experiments. Neither concern is accepted or
deferred beyond GI#789 acceptance. There is no website impact from this internal
investigation and no release/default-writer change.

### Measurement runner retained for reproduction

Run this Node orchestration from the checkout after preparing the pinned artifacts.
It times the existing native VM and checks output hashes; it does not implement
compiler or runtime behaviour. Use a fresh output directory when reproducing.

```javascript
const fs=require('node:fs');
const {spawnSync}=require('node:child_process');
const crypto=require('node:crypto');
const root=process.cwd();
const out='/tmp/panack-concurrency-performance';
fs.mkdirSync(out,{recursive:true});
const configurations={old:['build/performance-baseline-d5bbd969/panack-vm','build/compiler/candidate.bc'],v9:['./panack-vm','build/compiler/candidate.bc'],v10:['./panack-vm','build/probes/production-typed-compiler.bc']};
const workloads={compiler:'src/compiler/main.panack',stdlib:'tests/functional/cases/stdlib/main.panack'};
const samples=[];const expected={};
const env={...process.env,LC_ALL:'C',PANACKELTY_STDLIB_PATH:root+'/src/stdlib',PANACKELTY_BOOTSTRAP_ROOT:root};
function hash(file){return crypto.createHash('sha256').update(fs.readFileSync(file)).digest('hex')}
for(const [workload,source] of Object.entries(workloads)){
 for(let round=0;round<3;round++){
  const order=[['old','v9','v10'],['v10','v9','old'],['v9','old','v10']][round];
  for(const variant of order){
   const id=`${workload}-${round+1}-${variant}`;
   const artifact=out+'/'+id+'.bc';
   const [vm,compiler]=configurations[variant];
   const args=['-l',vm,'run',compiler,'compile',source,'-o',artifact];
   const result=spawnSync('/usr/bin/time',args,{env,encoding:'utf8',timeout:180000});
   fs.writeFileSync(out+'/'+id+'.time',result.stderr||'');
   fs.writeFileSync(out+'/'+id+'.stdout',result.stdout||'');
   if(result.error||result.status!==0)throw Error(id+': '+result.error+' '+result.stderr);
   const digest=hash(artifact);expected[workload]??=digest;
   if(digest!==expected[workload])throw Error('output differs: '+id);
   const times=result.stderr.match(/([\d.]+) real\s+([\d.]+) user\s+([\d.]+) sys/);
   const rss=result.stderr.match(/(\d+)\s+maximum resident set size/);
   if(!times||!rss)throw Error('missing timer data: '+id);
   const row={id,wall:+times[1],user:+times[2],sys:+times[3],rss:+rss[1],sha256:digest};
   samples.push(row);fs.writeFileSync(out+'/samples.json',JSON.stringify(samples,null,2)+'\n');
   console.log(JSON.stringify(row));
   fs.unlinkSync(artifact);
  }
 }
}
console.log('All 18 executions succeeded with identical output per workload.');
```

## Owner direction on validation requirements — 2026-10-12

The 120-second clean-check, 15-second focused-check, 75-second functional and
60-second bootstrap figures, along with other timing-warning values in older
samples, are historical
comparisons. The owner directed GI#106 to reassess the whole build/test workflow
and its NFRs; no replacement numeric target is set here. Measurements and
recommendations support the owner's decision, but they do not define completion.
GI#106 remains open until the user explicitly says they are happy with the result.

<a id="gi106-findings-and-options"></a>

## GI#106 findings and options: 2026-10-12

GI#106 is an open investigation into how build and test work affects day-to-day
development. This report summarises the evidence gathered so far and the choices
it supports. The former 120-second clean-check, 15-second focused-check,
75-second functional and 60-second bootstrap comparisons are historical, not
current acceptance limits. No replacement NFRs or test-cadence changes are
proposed as decisions here. The issue is complete only when the user says they
are happy.

### Owner choices and bounded pilots — 2026-10-12

After reviewing the initial options, the owner selected two pieces of work:
pilot dependency-aware compiled-probe reuse while executing every assertion on
every invocation, and prepare a separate-compilation design without beginning a
compiler rewrite. The full validation gates and all assertions remain in place.
These choices do not reinstate the historical timing figures as acceptance
targets or define GI#106 as complete.

The dependency-aware pilot replaces the probe cache's repository-wide Panackelty
source fingerprint with the entry source's static import closure, including the
implicit `core.panack` module. It includes compiler seed, VM, probe runner and
scanner inputs in the key. `stdlib/`, `project/`, quoted relative imports and
transitive imports are recognized. An unresolved or unfamiliar import falls
back to the previous broad source fingerprint. The cache stores compiled
bytecode only; normal probe invocations still execute the probe and its
assertions.

<a id="owner-approved-p4-replay-evidence"></a>

### Owner-approved P4 replay measurement and results — 2026-10-12

The first P4 stdlib module-API migration was not measured as the real developer
change proposed for GI#106. The owner has directed us to restore the pre-PR #401
product/API state and repeat the migration with evidence captured from the
start. Preserve these API decisions: short names in mostly flat domain modules
(including `path.from_text`, `numeric.divide` and `time.divide`); a curated
`prelude` facade that exposes selected domains while keeping `numeric` separate;
removal of the old public
`path_string_*` and Str-based trapping filesystem wrappers after caller
migration; retain the `bytes()` constructor and expose `stdlib/bytes` through
`prelude.byte_buffer`.

The replay uses this protocol, without treating any historical time as a
pass/fail target. Its baseline was measured on the restored pre-migration tree:

| Baseline fact | Observation |
| --- | --- |
| Revision | `0cd2aba051c01473bbbd933ae7f4ff454dd99196` (restored pre-PR #401 API) |
| Host | macOS 26.5 (25F71), MacBook Pro with Apple M5 Pro, 48 GB; Darwin arm64 |
| Toolchain | Apple clang 21.0.0; GNU Make 3.81 |
| Start and cache | 2026-10-12 19:56 CEST; `make clean` completed before the run, no competing build, 2 validation workers |
| Command and result | `VALIDATION_JOBS=2 make check`; exit 0, all suites passed |
| Unit | 417s (15s budget; warning only) |
| Functional | 13s (75s budget) |
| Bootstrap | 140s (60s budget; warning only) |
| Release smoke / quick-start | 4s / under 1s |
| Full check | 602s (120s budget; warning only) |
| Timing limits | Source-policy timing was not emitted as its own phase; phase values are rounded to whole seconds and are not expected to sum to the full-check wall time. |

The captured local log is `/private/tmp/gi106-stdlib-replay/baseline-check.log`.
This is one clean local sample on one host, not a general benchmark or hosted
CI measurement. All phases passed; budget warnings do not change the exit status.

Before applying the migration, the final focused sources were run on the
restored API tree at `22a6322af4baf7bab1028e50d8edfdbb762ff2cd`, using the
stage-2 compiler built by that baseline check and separate empty probe caches:

| Probe | Baseline result | Source / toolchain identity |
| --- | --- | --- |
| `tests/functional/cases/stdlib_module_api/main.panack` | Expected compile failure in 0.14s; nine missing-binding diagnostics for the selected module API; exit 1; no bytecode published. It has five output assertions for the green run. | Source SHA-256 `1cfb808e66bdb7b3dcaced35be7f3772569d2a13ad06dec7487cc264ad9893cc`; stage-2 compiler SHA-256 `0a74c2bfac23df27d994c448388b4494fa3995ab95094ff25c5e5d4e4973f7c2`. |
| `tests/functional/failures/stdlib_legacy_api_removed/main.panack` | Existing `path_string_join`, `filesystem_read_text`, and `filesystem_exists` imports compiled and ran in 0.17s; exit 0; one bytecode artifact published. The final suite will require these imports to be rejected. | Source SHA-256 `c4041d88c66db866d6e4434ca94efbcf8d482349ecf933859c554540aec7d39c`; same baseline stage-2 compiler. |

The probe logs and isolated cache directories are retained under
`/private/tmp/gi106-stdlib-replay/` on the measurement host. These focused
samples are separate from the earlier full-check baseline; the new functional
fixtures were added after that clean-check run.

The migration was then applied without editing either probe source. SHA-256
values for both source files still match the baseline table. The candidate
stage-2 compiler was rebuilt in 25.15s; its SHA-256 matches the candidate seed
(`a7448cf05aee8c4945abcab2838aa1238671a6a62bc3c1637563a351b5ff9e1f`).

| Candidate probe | Result | Cache and runner evidence |
| --- | --- | --- |
| Same five-output module API probe | First compile-and-run passed in 0.16s. All five output lines matched; red-to-green source remained byte-identical. | Isolated cache changed from zero to one bytecode artifact. Warm repeat passed in 0.03s, emitted the same five lines, and kept one artifact. |
| Same legacy API probe | Rejected in 0.09s with missing-binding diagnostics for all three removed names; exit 1. | The cache kept its single old baseline artifact and published no candidate bytecode. |
| Functional runner | Selected positive case: 4/4 runner assertions passed. Selected legacy failure fixture: 5/5 runner assertions passed, including no artifact publication. | Confirms the probe outputs and removed names are part of the normal full functional suite. |

1. The replay used the recorded restored-baseline revision, host, toolchain,
   cache state and clean-check result above. Two workers match that baseline.
2. The focused acceptance probe for the chosen public surface
   (`prelude.path.from_text`, `prelude.byte_buffer.join`, coexistence with
   `bytes()`, and `numeric.divide` beside `prelude.time.divide`) was run before
   implementation and again after it. Its source stayed byte-identical; the
   results, diagnostics, cache artifacts and warm repeat are recorded above.
   The companion legacy-API probe was accepted by the baseline and rejected by
   the candidate without publishing bytecode.
3. The completed candidate was checked from a clean build directory with
   `VALIDATION_JOBS=2 make check` on the same host. The paired phase timings and
   limits of this single observation follow below. All existing coverage stayed
   enabled; the module API and legacy-removal fixtures add assertions.
4. Hosted PR and post-merge results are recorded separately below for the exact
   PR head and merged commit. Keep focused red/green latency, local clean
   validation and hosted elapsed time distinct. Historical timing figures remain
   informational; GI#106 remains open until the owner is happy.

### Candidate clean-check result — 2026-10-12

After `make clean`, `VALIDATION_JOBS=2 make check` passed with exit 0. The command
used the same MacBook Pro M5 Pro, macOS 26.5, Apple clang 21.0.0 and GNU Make 3.81
as the restored-baseline sample. It started at 20:54 CEST with no competing
build. The raw log is `/private/tmp/gi106-stdlib-replay/candidate-check-final.log`.

| Phase | Restored baseline | Candidate | Difference |
| --- | ---: | ---: | ---: |
| Unit | 417s | 431s | +14s |
| Functional | 13s | 13s | 0s |
| Bootstrap | 140s | 144s | +4s |
| Release smoke | 4s | 3s | -1s |
| Quick start | <1s | 1s | Rounded to whole seconds |
| Full check | 602s | 619s | +17s (about 2.8%) |

The candidate run passed every suite. The new legacy-API fixture raised the
failure-only runner summary from 207 to 210 assertions; the full runner summary
changed from 365 to 370. Both exact expectations were updated, and the focused
runner and smoke checks passed before the clean run. Three unrelated untracked
duplicate files under `examples/` and `src/stdlib/` were held outside package
inputs for validation and restored afterward; they are not part of the candidate
change. This is one matched local pair, not a statistical benchmark. It shows no
clean-check speedup, but the 17-second difference cannot be attributed to the
migration from one sample. The historical timing budgets are not acceptance
criteria.

### Hosted replay checks and migration scope — 2026-10-12

[PR#404](https://github.com/sproates/panackelty/pull/404) changed 128 files
(4,323 additions and 3,936 deletions) in one commit. Its exact candidate head,
`3869d68cd2ad36909cd66856beaf747953c190c8`, passed the hosted Check run from
19:08:17Z to 19:18:22Z (10m05s). Of 23 jobs, 22 passed and the optional
`Source coverage baseline (next)` job was skipped. The merged `next` commit,
`ed2335b8373dc939f6ef5cb7d7dd6e01acdd69d6`, passed the post-merge Check run
from 19:27:08Z to 19:34:25Z (7m17s), also with 22 passed and that optional job
skipped. See [PR Check run #38295628771](https://github.com/sproates/panackelty/actions/runs/38295628771)
and [post-merge Check run #38297735222](https://github.com/sproates/panackelty/actions/runs/38297735222).

PR#404 was created at 19:08:14Z and merged at 19:27:05Z, an elapsed 18m51s.
That interval combines hosted execution, queueing and other activity; available
timestamps do not separate contributor effort from waiting. These hosted runs
are separate triggers and do not establish a speedup. Together with the single
local clean-check pair, the replay provides a measured migration example and
regression-boundary evidence for GI#106, but does not determine general test
cadence, replacement NFRs or whether the user is happy.

The temporary fault/recovery timings above remain a cache-mechanism check; they
are not the replay baseline or its acceptance result.

| Evidence | Result | Limit |
| --- | --- | --- |
| Focused cache harness | All 11 harness cases passed. Coverage includes execution on cache hits, direct and transitive dependency edits, unrelated-source reuse, stdlib/project/relative imports, public project imports, conservative fallback, corruption, missing seed and edits during compilation. | Synthetic VM harness; it validates cache decisions and runner behavior, not compiler semantics. |
| Real compiler-lexer probe | All 13 assertions passed on two consecutive normal invocations using the same cache. | One small probe; this does not measure suite-level savings. |
| Matched compiler-contract compile-only edit sample | After each unrelated `src/compiler/*.panack` edit, the broad-key baseline recompiled in 18.39s, 18.48s and 18.32s. The dependency-aware version reused its warm artifact in 0.05s, 0.04s and 0.05s. The probe's closure contained 21 source files out of 576 in the repository. | Compile-only invocations: the benchmark itself did not run assertions. The separate lexer run and harness establish execution behavior. This artificial unrelated-edit case is not a representative code fix, clean check or suite-wide estimate. |
| Stdlib dependency red/green cycle | In a temporary copy of the stdlib, deliberately breaking `path.display` made the existing 42-assertion `tests/runner/stdlib_unit.panack` probe fail in 0.598s. Restoring that dependency made the unchanged probe pass in 0.276s; an unchanged repeat passed in 0.037s. Cache artifacts increased from one to two on the dependency edit and stayed at two on the repeat. | One local sample with a deliberately induced fault, not a product bug fix or a measurement captured during the merged P4 migration. Times include compile and execution. It demonstrates stdlib dependency invalidation and that every invocation reruns assertions, but says nothing about broader-check or clean-build savings. |

This identifies a bounded win when a selected probe's dependencies have not
changed: about 18.3 seconds for this measured compiler-contract compile. A
change inside its closure correctly invalidates it, so a typical compiler bug
fix that changes an imported implementation still pays the required rebuild.
Clean full validation still builds from its required state; this pilot does not
shorten that path by itself. The host-enabled `make check` passed in 421s on a
reused build tree: unit 241s, functional 13s, bootstrap 137s, release smoke 4s
and quick start under 1s. It printed warnings against the former 120s full-check,
15s unit, 75s functional and 60s bootstrap figures; these remain historical
comparisons. This was not a controlled clean before/after timing experiment and
does not establish a full-check speedup.

The design-only candidate is in the
[separate-compilation sketch](../docs/design/GI106_SEPARATE_COMPILATION_DESIGN.md).

### Findings

| Workload | Evidence | What it tells us |
| --- | --- | --- |
| One selected compiler probe | A lexer probe ran 13 assertions in 0.30s from a fresh probe cache. | A narrow red/green loop can be very quick when the failing behavior is easy to select. |
| Focused compiler collection | Warm `check-compiler` median: 114.44s at two workers and 105s at the local default of four. | More workers helped this collection by about 8%; the collection remains much larger than one test. |
| Clean local `make check` | Three clean runs at two validation workers passed, with a 608.81s median. Unit took 420–427s and bootstrap 138–140s across the recorded runs. | Unit/native work and bootstrap dominate this measured clean path. The nested profile rows overlap and must not be summed. |
| Hosted full Check | Ten full runs ranged from 7m46s to 8m53s, with an 8m33s median. Three failed. A matched PR/push pair later passed in 8m34s and 8m30s. | Hosted validation takes about eight and a half minutes in this sample. Skipping four repeated experiments saved 105 runner-seconds but did not reduce elapsed Check time in the matched pair. |
| PR lifecycle versus CI | [PR #388](https://github.com/sproates/panackelty/pull/388), [#394](https://github.com/sproates/panackelty/pull/394) and [#396](https://github.com/sproates/panackelty/pull/396) took 38m19s, 8m55s and 56s from creation to merge. Their PR Check runs took 29s, 8m34s and 29s respectively. | Lifecycle time can greatly exceed Check time, but the timestamps do not identify author effort, review, queueing or idle gaps. They cannot tell us how long a contributor waited. |
| Hosted worker pilot | [PR #397](https://github.com/sproates/panackelty/pull/397) changed the compiler worker setting from three to four in hosted package/full-validation jobs. Both Ubuntu compiler lanes timed out in the same `cli_commands/source` harness invocation. One macOS compiler package lane passed in 7m08s, versus 7m55s in an unmatched earlier run. | The pilot did not establish a hosted speed gain and introduced failures consistent with resource contention. Four workers should not become the hosted default on this evidence. |
| Manual release workflow | The latest observed release workflow took 25m33s and ran the full check before Linux/macOS package builds and the browser bundle. | This is a separate, infrequent acceptance path; it is not the routine PR Check duration. |

The timings, run links and qualifications are recorded in the [workflow
inventory](#gi106-workflow-inventory). The lifecycle sample is deliberately
small. It tells us where hosted checks sit in the PR timeline, not how much of
that timeline was useful work or waiting.

### What the test boundaries tell us

The [change-impact map](#gi106-change-impact-map) connects compiler, standard
library, bytecode, VM/runtime, CLI, package/bootstrap and validation-routing
changes to focused evidence and wider acceptance. It is a component map, not a
complete mapping from every assertion to every possible regression. There is
not enough evidence to remove tests or reduce full validation cadence safely.

The routine Check runs for each pull-request update and each push to `main` or
`next`; only documentation-only changes take the short route. Several checks
cover different boundaries even when they use related programs:
source and saved-bytecode execution, native verification, sanitizers, bootstrap
fixed points, package installation and platform-specific builds. Three earlier
same-tree post-merge checks failed after their PR checks passed; the diagnostics
did not establish a cause. Keep the PR and post-merge product gates until that
reliability evidence is understood.

A standard-library change needs direct library behavior checks, compiler checks
that use the active library, and bootstrap evidence. There is no stdlib-only
validation lane. Native C objects already build incrementally, but the Panackelty
loader gathers reachable modules into a compilation unit before checking and
emission. Source-file boundaries therefore do not yet make independently
compiled module artifacts possible.

Some grouping and scheduling improvements already exist. The shell harness
builds its runner once per group; compiler integration and contract probes run
early to avoid a long final worker tail; and unit suites use bounded parallel
workers. The top-level `make check` phases remain serial. Further ordering may
bring a useful failure forward, but it will not reduce the total work unless it
also removes or overlaps work safely.

### Options

| Option | What it could improve | Cost or risk | Current view |
| --- | --- | --- | --- |
| Measure a representative developer change and agree the workloads that matter | Separates time to reproduce, get a failing test, reach a passing focused result, run a clean check and wait for required hosted checks. It can distinguish active work from waiting. | A PR timestamp or one CI run is not a substitute for measuring active work and waiting separately. | The P4 migration replay now provides one actual change with baseline/candidate red-green probes, a matched clean-check pair and separate hosted runs. It does not measure active editing time or split queueing from other waiting; use its component boundaries, but do not generalise it into an NFR. |
| Improve focused local selection | Helps a developer run the smallest relevant test, then the owning component collection. Existing `check-compiler`, `check-bytecode`, `check-vm` and direct-probe paths provide a base. | Component targets are still sizeable, and a focused pass cannot replace integration or acceptance checks. The test-to-regression map needs more detail for safe automatic selection. | Low-risk developer-workflow option. Keep full PR and post-merge gates. |
| Reuse compiled probes by actual dependencies | The pilot reused a 21-file compiler-contract probe after unrelated edits and still executes assertions on every normal invocation. The stdlib fault/recovery sample above confirms that changing an imported stdlib module invalidates the selected probe. | Changes in the imported closure still rebuild; clean full checks still compile. A single synthetic fault cycle does not establish suite-wide or representative product-change savings. | Implemented in PR #400; canonical local validation and hosted checks passed. The measured P4 replay is now recorded above. It found no clean-check speedup in its single 602s/619s pair, which cannot attribute cause or establish a typical outcome. The user decides whether the pilot and the broader workflow are satisfactory. |
| Select local tests or hosted lanes by change impact | Could run the relevant compiler, library, bytecode, VM or package checks earlier and reduce repeated work. | Missing a dependency edge could hide a regression. The current selector reports components but does not route code changes to component-specific suites. Unknown and shared changes need the conservative full route. | Investigate after assertion-level coverage and ownership are mapped. Do not remove a full gate yet. |
| Remove exact repeated hosted work | Could reduce runner-minutes where the same target, such as `quick-start`, runs in separate clean jobs. | Runner-minutes are not the same as PR wall time. Job consolidation can change artifact provenance, platform context and failure isolation; those effects need checking before merging jobs. | Candidate for a bounded CI-work pilot if runner cost is the chosen problem. Preserve distinct platform and instrumentation evidence. |
| Change ordering or increase parallelism | Could shorten time to first failure or reduce a critical-path tail if independent work can run together. | More concurrency can contend for CPU and make timeouts more likely. The hosted four-worker compiler pilot failed on both Ubuntu lanes; ordering alone will not reduce total work. | Keep the current hosted worker limit. Profile a specific bottleneck before changing scheduling. |
| Add separate compilation for Panackelty modules | Could make module builds independently reusable and reduce repeated frontend work across larger projects. | This is a compiler architecture change. It needs a design for interfaces, generics, linking, identity, invalidation and compatibility, plus substantial correctness validation. It will not make clean full validation disappear. | Selected as design work only; see the separate-compilation sketch. No compiler rewrite is underway. |
| Reduce PR or post-merge validation frequency | Could cut hosted execution and queue demand. | Current same-tree post-merge failures show that the second checkpoint has detected failures missed by green PR checks. Assertion-level equivalence is incomplete. | Not recommended with current evidence. |

### Possible shape of replacement NFRs

There is no evidence for a replacement number yet. Once the workloads are
measured, there are a few ways to express the requirement:

| Shape | Benefit | Limit |
| --- | --- | --- |
| One end-to-end time for all validation | Easy to explain and track. | It combines a developer's focused feedback loop with clean validation and hosted queueing, so it can hide which experience is slow. |
| Separate outcomes for local red/green, focused component checks, clean full checks and hosted PR feedback | Connects each expectation to a user-visible workflow and its owner. | Needs clearly defined commands, cache state, host and start/end points so results are comparable. |
| A completion target plus an observed distribution across repeated runs | Allows normal timing variation to be distinguished from a persistent delay. | Needs repeated measurements on comparable environments and an agreed response when the target is missed. |
| A measured baseline with no pass/fail timing target yet | Avoids treating arbitrary warning numbers as acceptance criteria while evidence is gathered. | Requires a review point where the owner decides whether to set targets and which trade-offs to accept. |

The evidence supports keeping runner time separate from contributor wall time,
and measuring time to first useful result separately from complete validation.
My recommendation is to use the baseline-only shape until we have the direct
workflow sample, then ask the user to choose scenario-specific expectations.
Any timing warnings should remain informational until that decision is made.

### Recommendation

Keep the current test assertions, PR checks and post-merge checks. Keep hosted
compiler validation at three workers. Do not start several optimisations in
parallel.

The initial recommendation to measure a representative bug-fix workflow before
choosing a pilot was superseded by the owner's direction to pursue candidates 2
and 3 and to use standard-library changes as an additional boundary example.
The deliberate P4 replay is now complete: it records the test-first probe,
cache states, matched clean checks and hosted observations. It offers concrete
compiler/stdlib regression-boundary evidence for the separate-compilation design.
Its 18m51s PR lifetime does not separate active work, queueing or other waiting;
that developer-experience question remains unanswered. Keep runner time separate
from contributor wall time. Bring replacement NFRs to the user after the
workloads and cache states are measurable; this report does not set a numeric
completion target for GI#106.

<a id="gi106-workflow-inventory"></a>

## GI#106 workflow inventory — 2026-10-12

Owner direction: reassess the whole build and validation workflow and its NFRs.
The former 120-second clean-check, 15-second focused-check, 75-second functional
and 60-second bootstrap figures are historical comparisons, not active gates.
No replacement numeric target or test-frequency policy is set here. GI#106 is
complete only when the user explicitly says they are happy with the result.

### Local paths

| Path | When it runs and what it covers | Reuse and limits |
| --- | --- | --- |
| Focused reproduction / red-green | Run the smallest relevant harness or Panackelty probe while developing a change. `make check-compiler`, `make check-bytecode` and `make check-vm` are broader component-focused collections, each with related unit and public-CLI cases. | `tests/run_probe.sh` may reuse compiled bytecode when its input fingerprint is unchanged; it still executes the probe and assertions every time. The three `check-*` targets are not single-test commands. |
| `make unit` | Runs harness, compiler and runtime/native/probe suites. `tests/run_suites.sh` and `tests/run_probes.sh` bound concurrency; the local default is four workers. | Compilation/build artifacts can be reused. Suite and probe results are always recomputed. |
| `make functional` | Exercises local TCP fixtures, compiler-driver behavior, source execution and saved-bytecode execution. | This is an end-to-end layer and is distinct from unit assertions; local TCP availability is an environment prerequisite. |
| `make bootstrap-check` | Regenerates compiler stages from the tracked seed and checks fixed points and seed freshness. | Protects the self-hosted compiler/stdlib/toolchain boundary; it is a separate, substantial phase of `make check`. |
| `make quick-start` | Builds and verifies the package archive/checksum and fresh install, first program, upgrade and uninstall path. | Covers contributor/consumer packaging paths that compiler unit tests do not. |
| `make docs` | Runs informational-document validation without the full code suite. | The CI classifier also has a docs-only route; code changes do not receive that route. |
| Workflow/CI-only route | Static validation for changes confined to GitHub Actions YAML and the explicit CI selection, gate and contract allowlist in `scripts/ci_scope.sh`. | Parses workflow YAML and runs workflow/layout, route and required-result contracts; it does not compile the product. Product, mixed and unlisted changes remain full. |
| `make check` | Serial top-level order: policy, unit, functional, bootstrap-check, quick-start. Unit internals use bounded workers. | Canonical broad local validation. A focused cached probe is not a substitute for the phases it omits. |

### Hosted workflows and triggers

| Workflow | Trigger and scope | Observed repetition |
| --- | --- | --- |
| Check | Every pull request update, and every push to `main` or `next`. `changes` chooses docs-only, workflow/CI-only or full validation. Full route has ten package/suite jobs (two OS × compiler, runtime, bootstrap, source conformance, bytecode conformance), seven Ubuntu full/sanitizer/coverage jobs, and source-policy tests. Source-coverage baseline is conditional. | A PR run is cancelled when a newer run for that PR supersedes it. A merge then creates a separate push run on `main`/`next`; push runs use distinct groups and are not cancelled. |
| Validation profile | Manual dispatch or PRs that change the profiling workflow and selected measurement scripts. Runs compiler, bytecode and VM focused checks in initial and cached states on Linux and macOS. | Not added to routine code PRs. Four latest observed runs were three profiling-related PR runs and one manual run. |
| Release | Manual dispatch with confirmed version/commit or `v*` tag. Runs complete `make check`, then builds release packages on Linux and macOS and the browser-runtime bundle. | Infrequent release gate; latest observed manual run took 25m33s end to end. |
| Website recovery | Manual workflow. Website and browser integration checks are owned by their separate repositories; core Check does not wait for those workflows. | Not part of every core PR or push. |

**Workflow-only route change (2026-10-13):** PR #413 changed only
`.github/workflows/nightly-packages.yml`, but it selected the full Check route.
Its source-coverage baseline job took 17m38 even though no source-coverage input
changed. PR #414 added an explicit route for workflow YAML and a bounded allowlist
of CI selector, gate and contract files. It still runs classifier and document
checks, parses every workflow's YAML syntax and top-level job structure, runs the
repository workflow/layout contracts, and requires both stable result gates to
observe successful workflow validation. Product, mixed, unknown and unlisted
shared inputs retain full validation. The local runner executes the same focused
contracts; product correctness suites remain covered on product changes.

The PR #414 Check run completed in 40s
([run](https://github.com/sproates/panackelty/actions/runs/38344966573)); the
post-merge `next` push completed in 36s
([run](https://github.com/sproates/panackelty/actions/runs/38345085148)). Both
skipped the product suites, package matrix, macOS compiler lane and
source-coverage collection; the workflow configuration, routing, result-gate and
workflow/layout contracts passed. The 17m38 observation from PR #413 is a single
job duration, not a matched total-workflow baseline, so these runs establish the
new route's end-to-end duration and that the unrelated source-coverage job is
removed, but not a controlled whole-run speedup.

The full Check route is not a single test suite run once. The per-OS package
matrix and the additional Ubuntu compiler/runtime/bootstrap lanes serve different
platform, isolated-command, sanitizer and coverage purposes, but their source
and target names show structural overlap. No assertion-by-assertion overlap map
exists yet, so this inventory does not treat the matrix as seven or ten complete
repetitions of every test. Outside the configuration-only route above, the
classifier still distinguishes only docs from full product validation; it does
not route product changes by compiler, stdlib, bytecode, VM/runtime or package
impact.

### Recent timing and failure sample

The twelve-run Check sample for branch `next`, through head `ca04222` before PR
#388 merged, was created on 2026-10-11 between 15:51 and 22:41 UTC. Ten selected the full route and two
selected docs-only validation. Full-route end-to-end durations ranged from
7m46s to 8m53s, with a median of 8m33s; the two docs-only runs took 23s and 31s.
Three of the ten full runs failed. The observed failure details were a
20-second native-module contract timeout in the macOS runtime lane
([run 38181425075](https://github.com/sproates/panackelty/actions/runs/38181425075)),
runner/CLI fixture failures in a second macOS runtime lane
([run 38169886896](https://github.com/sproates/panackelty/actions/runs/38169886896)),
and a CLI bytecode harness failure in a Linux compiler lane
([run 38165872429](https://github.com/sproates/panackelty/actions/runs/38165872429)).
These results are not classified as flakes or attributed to runner contention;
the failed commands need the change-impact/reliability review before proposing
any validation reduction.

### Matched runner environment and failure detail — 2026-10-12

The six matched compiler/runtime jobs used the same GitHub Actions runner and
base-image versions within each PR/push pair. For PR #379's Linux compiler
pair, both used runner `2.337.0`, Hosted Compute Agent `20261002.596`, Ubuntu
`22.04.5`, and image `ubuntu-22.04` version `20261004.315.1`
([image release](https://github.com/actions/runner-images/releases/tag/ubuntu22%2F20261004.315)).
The worker instances and Azure regions differed (PR: `northcentralus`; push:
`westus3`). For PRs #380 and #386's macOS runtime pairs, all four jobs used
runner `2.337.0`, Hosted Compute Agent `20260828.587`, macOS `14.8.9` build
`23J631`, and image `macos-14-arm64` version `20260831.0302.1`
([image release](https://github.com/actions/runner-images/releases/tag/macos-14-arm64%2F20260831.0302));
all ran in Azure `westus` on distinct worker instances. No runner or base-image
version drift is visible in these pairs. The different PR/push event contexts
and distinct workers remain uncontrolled; these observations do not establish
the cause or justify calling the failures flakes.

The job logs narrow the symptoms but do not give root causes. In run
[38165872429](https://github.com/sproates/panackelty/actions/runs/38165872429/job/114548252555),
source and compile passed for `case/cli_commands`, then bytecode returned 1
instead of 0; the enclosing runner reports only an unexpected child status.
In run
[38169886896](https://github.com/sproates/panackelty/actions/runs/38169886896/job/114560150898),
the fixture runner stopped with exit 1 after its captured output reached
`PASS case/async_await/source`, and `case/cli_commands/source` also returned 1
while its compile and bytecode modes passed. In run
[38181425075](https://github.com/sproates/panackelty/actions/runs/38181425075/job/114594683930),
the `native module contracts` process timed out; its test binary prints a
summary only after all contracts finish, so the log does not identify the
contract that stalled. Timing profiles and package artifacts are retained, but
they do not add the missing child diagnostics. Keep the PR and post-merge
checks unchanged.

The bounded diagnostics slice is implemented locally: failed `cli_commands`
checks report child status, stream sizes and a 160-character UTF-8 preview;
native module contracts can persist the last completed top-level group when
given an opt-in progress-file path. The normal native module streams are
unchanged. The harness verifies an injected CLI exit and the progress file, and
a controlled 20-second timeout reported its synthetic last-completed group.
These checks validate the diagnostics, not the cause of the historical failures.
Hosted verification completed: the corrected PR #392 head and both subsequent
`next` push runs passed. Retain both triggers for product validation. The four
sequential compiler-lane experiments' cadence is reviewed below; do not keep
repeating uninstrumented full runs.

The three failures were all from push-triggered Checks on `next`, after a
successful full Check for the corresponding PR. The merge commit tree exactly
matched the PR head tree in each pair: PR #379 / push run
[38165872429](https://github.com/sproates/panackelty/actions/runs/38165872429)
used `e59a5e3`; PR #380 / push run
[38169886896](https://github.com/sproates/panackelty/actions/runs/38169886896)
used `7b682e9`; PR #386 / push run
[38181425075](https://github.com/sproates/panackelty/actions/runs/38181425075)
used `05d9567`. The paired PR Checks were
[38165222655](https://github.com/sproates/panackelty/actions/runs/38165222655),
[38169249184](https://github.com/sproates/panackelty/actions/runs/38169249184),
and [38180632594](https://github.com/sproates/panackelty/actions/runs/38180632594),
all successful. These are same-tree, same-base-image pairs with different
trigger contexts; the environment comparison rules out image-version drift as
an evident explanation, but does not explain the failures. Keep post-merge
validation until the causes are understood.

In successful full run [38179461414](https://github.com/sproates/panackelty/actions/runs/38179461414),
the workflow completed in 8m47s. The `changes` job started two seconds after
creation and took 18s. The first full matrix jobs started about 21s after
creation on Linux and 26–28s after creation on macOS. The macOS compiler
package lane completed at 8m35s; the final package gate completed at 8m47s.
GitHub's run/job timestamps do not provide a separate queue-duration field, so
this elapsed sample includes dependency gating, scheduling, setup, validation
and aggregation; it is not a pure execution-time or queue-time measurement.

| Evidence | Environment and result | Comparability |
| --- | --- | --- |
| Matched PR and post-merge Check (2026-10-12) | PR run [38194693792](https://github.com/sproates/panackelty/actions/runs/38194693792) passed in 8m11s; push run [38195261690](https://github.com/sproates/panackelty/actions/runs/38195261690) passed in 10m14s. | Same product tree `3ef1daa`; both selected full validation. Run elapsed time includes scheduling and aggregation. This one successful pair coexists with the three earlier same-tree post-merge failures above. |
| Bounded failure diagnostics (2026-10-12) | Controlled CLI exit 7 reported status and bounded stdout/stderr previews; a synthetic timeout reported `synthetic-coverage-group`. The first PR #392 run [#38222655548](https://github.com/sproates/panackelty/actions/runs/38222655548) failed because the new progress-marker assertion ran in `unit-harness`, before CI builds `build/vm/test_modules`; all three compiler routes reported `No such file or directory` at that check, while other lanes passed. The assertion moved to `vm_unit.panack`, after the native module prerequisite. The corrected local VM suite passed 178 assertions, including the progress checkpoint and unchanged success streams; `make unit-harness` also passed. Corrected head `0609d09` passed all checks in [PR run #38224322156](https://github.com/sproates/panackelty/actions/runs/38224322156) (8m45s); post-merge run [#38225333320](https://github.com/sproates/panackelty/actions/runs/38225333320) passed on `6597c16` (9m24s). | The first failure was a test dependency/order defect, not a reproduced historical CI failure. This validates failure observability only; none of the three historical CI failures was reproduced. |
| Canonical `make check`, failure-diagnostics slice (2026-10-12) | macOS arm64, reused build tree: passed in 413s; functional 13s, bootstrap 134s, release smoke 4s, quick start 1s. | Not a clean build or a controlled before/after comparison; no runtime/compiler behavior changed and no performance effect is attributed. The command printed warnings against historical 120s full-check and 60s bootstrap figures; they are not current acceptance gates. |
| Controlled clean/full rerun (2026-10-12) | macOS arm64, `VALIDATION_JOBS=2`: `make check` took 602.64s, 608.81s and 613.35s (median 608.81s); all three passed. Unit phase median 426s; bootstrap median 138s. | Current product source at `e033be2`; project build outputs were removed between runs. OS page cache was uncontrolled. This is a clean build baseline, not a fresh machine or cold OS cache. |
| Warm focused and worker comparison (2026-10-12) | `check-compiler` passed three times at two workers (128.09s, 114.44s, 113.60s; median 114.44s) and three times at four workers (110s, 105s, 105s; median 105s). | Same local host and existing artifacts. Four workers improved this focused median by about 8%; it remains a broad component target, not a single-test loop. |
| Single probe and edit matrix (2026-10-12) | A fresh-cache lexer probe ran 13 assertions in 0.30s. The baseline edit matrix passed all 12 samples: unchanged 0.05s median (0 compiles, 1 run); unrelated 0.13s (1 compile, 1 run); direct dependency 0.12s (1 compile, 1 run); transitive dependency 0.12s (1 compile, 1 run). | The fixture is intentionally tiny; its timings do not predict suite-wide savings. The unchanged compiled artifact is reusable, but any source edit in the broad fingerprint invalidates it. |
| Canonical `make check`, P3 relocated-package acceptance (2026-10-12) | macOS arm64, reused build tree: 424s total; unit 238s, bootstrap 142s, functional 13s, release smoke 4s, quick start under 1s. | Current `next` source, but not a cold checkout. Unit and bootstrap dominate this observation. |
| Controlled clean/full and warm/focused profile (2026-10-04) | macOS arm64: clean median 134.42s; warm `check-compiler` median 26.46s. | Controlled and repeated, but predates the current P3 code and workflow; historical comparison only. |
| Hosted focused profile (2026-10-10) | Cached `check-compiler`: Linux 127s, macOS 110s; cached `check-vm`: Linux 145s, macOS 114s. | Separate alpha.12 profile, not a current `next` baseline or full-check time. |
| Release workflow (2026-10-11) | Manual run completed in 25m33s. | One release run; its full check, two package builds and browser bundle run in a different, less frequent path. |

Before the cadence change below, each PR and push Check invoked four bounded
experiments sequentially in both compiler package lanes: source mapping, runtime
provenance, source-coverage feasibility and semantic impact. In the matched PR
run these steps took 43s on Linux and 54s on macOS; in the push run they took 75s
and 80s. The preceding compiler-package validation step took 4m26s/6m35s on PR
Linux/macOS and 7m33s/8m05s on push Linux/macOS. Thus they ran twice per
successful PR-to-merge cycle; these historical timings informed the cadence
decision below.

### Cadence decision — 2026-10-12

Keep all four experiments on every pull request, on both supported OSes, and
skip their repeat on the post-merge `push` event. The source-map experiment
checks the production `compile --source-map`/`locate` path against real VM traps;
the normal compiler unit/CLI suite also covers the shipped source-map contract.
Runtime provenance has retention unit coverage in `make check`; source-coverage
feasibility and semantic impact remain bounded research experiments without
production interfaces. The pull-request run gives each change the complete
experiment coverage before merge. The `next` push still runs the complete
compiler, runtime, bootstrap, sanitizer, coverage, package and source/bytecode
conformance gates; only the four same-tree experiments are skipped.

The first post-merge verification is complete. PR #394's full Check
[run #38227299336](https://github.com/sproates/panackelty/actions/runs/38227299336)
passed in 8m34; the same-tree post-merge Check
[run #38228244756](https://github.com/sproates/panackelty/actions/runs/38228244756)
passed in 8m30. The experiment steps took about 44s on Linux and 61s on macOS
(105 runner-seconds combined) in the PR run, then were skipped in both compiler
lanes on push. All ordinary product gates still ran and passed.

The four experiments therefore avoid repeated post-merge runner work, but this
single PR/push pair does not show a total wall-time improvement: the full runs
differed by only four seconds. Queueing, scheduling and other parallel jobs
contribute to elapsed time, so no causal wall-time gain is attributed to the
cadence change. The earlier 75s/80s push measurements remain historical evidence
for a different run and are not the measured duration of the skipped steps in
this verification.

The 2026-10-12 clean profile measured 420–427s in the unit phase and 138–140s
in bootstrap; the functional phase took 13–14s. Within unit, native contracts
accounted for 98–99s, including 93–94s in the native oracle; runner smoke took
71–73s, the harness 57s, compiler integration 55–56s and compiler module
bindings 31s. These profile entries are inclusive/nested and must not be added
together. Bootstrap's seed-refresh staging took 78–81s and stage 3 took
27–28s. The main clean-check cost is therefore concentrated in unit/native
contracts and bootstrap, not the functional TCP fixture.

The first combined `all` baseline invocation did not produce its `COMPLETE`
marker: after its three clean and three warm observations passed, its generated
probe fixture used an obsolete path/import layout. The harness fixture was
updated to the current compiler-contract namespace layout and its regression
check passed. A separate corrected `probes` invocation then passed all 12 edit
observations against the same product commit/tree, but with a corrected harness
snapshot. Treat the full and probe measurements as comparable observations, not
as one complete artifact from an identical source archive. A later canonical
`VALIDATION_JOBS=2 make check` on the existing workspace build tree passed in
332s; it is not comparable to the clean median above.

At the `next` head `e033be2` immediately before PR #389, PR #388's docs-only
Check passed in 29s and its post-merge push Check passed in 31s. That confirms
the docs route's cost only. PR #389 and its resulting push are the matched
full-route observation above.

The practical red/green path is now explicit: one directly selected probe can
run in a fraction of a second on a warm cache, while the current default
four-worker `check-compiler` collection takes about 105s and the clean full
check about 609s at two workers. Keep all PR and post-merge validation for now:
three same-tree post-merge failures followed green PR Checks, so the second run
has demonstrated detection value despite its cost. First determine why those
post-merge-only failures occurred. Four workers help modestly; they do not
remove the serial compiler, harness or bootstrap costs. The tiny edit matrix
alone does not justify dependency-aware reuse or separate compilation.

The inventory and local measurements confirm repeated full validation at PR
and post-merge checkpoints, expose structural overlap in the CI matrix, and
locate the largest local costs. The selected PR sample below adds CI and
open-to-merge elapsed times, but does not measure contributor active versus
idle wait, a fresh machine or cold OS cache, repeated discovery/tool context,
or review/reporting overhead. The Slice 2 map below connects likely regressions
at each major change surface to focused assertions, integration checks and
hosted lanes. It is a component-to-test map, not an exhaustive assertion trace
or evidence that any suite can safely be omitted.

### Contributor/CI wait sample and worker pilot — 2026-10-12

| Pull request | Open to merge | Hosted Check elapsed | Result and limit |
| --- | ---: | ---: | --- |
| [#388](https://github.com/sproates/panackelty/pull/388), docs-only | 38m19s | PR 29s; post-merge 31s | Both short Checks passed. The lifecycle window is much longer than either Check, but does not show how much was active work, review, queueing or other delay. |
| [#394](https://github.com/sproates/panackelty/pull/394), full route | 8m55s | PR 8m34s; post-merge 8m30s | Both full Checks passed. The matched pair did not show a wall-time reduction from skipping the four repeated experiments. |
| [#396](https://github.com/sproates/panackelty/pull/396), docs-only | 56s | 29s | Check passed; the document classifier took 16s and result gates took 6–7s. One fast docs PR is not a contributor-time baseline. |

These three examples contrast the hosted docs and full routes, not a
representative sample of developers' work. PR creation-to-merge duration is a
coarse elapsed window, not a measure of waiting or coding time; it combines
review, author work, automation and any unobserved gaps. The CI durations also
include scheduling and parallel jobs. No active-time/idle-time split can be
inferred from these records.

The bounded hosted worker pilot [PR #397](https://github.com/sproates/panackelty/pull/397)
changed only the two hosted compiler validation jobs from three to four
workers; the other suite budgets and assertions were unchanged. Its local
warm-tree `make check` passed in 420s, which is not a clean-check comparison.
On the hosted PR run, both Ubuntu compiler lanes failed when the same
`cli_commands/source` harness invocation timed out; downstream artifact errors
followed. The macOS compiler package lane passed in 7m08s, compared with 7m55s
in one earlier, unmatched run. That single macOS observation does not establish
a gain, and the Ubuntu failures are consistent with resource contention but do
not prove its cause. PR #397 was closed without merging, so hosted compiler
validation remains at three workers. No test assertions or gates were removed.

This sample is enough to reject the four-worker setting as a default change,
not to choose a replacement performance NFR or reduce validation. A future
optimization needs a named workload and paired evidence for it; if the question
is contributor idle time, it needs direct timing of that experience rather
than PR lifecycle timestamps.

<a id="gi106-change-impact-map"></a>

### GI#106 change-impact map — Slice 2 component boundaries

This map was checked against the current Make targets, Check workflow,
[`tests/README.md`](README.md), [`tests/COVERAGE.md`](COVERAGE.md), and the
compiler/VM boundaries in [`docs/internals/ARCHITECTURE.md`](../docs/internals/ARCHITECTURE.md). It relates a
plausible regression to focused local evidence and the wider acceptance that
crosses its callers or artifact boundaries. A shared fixture does not make two
test paths equivalent: source execution, saved-bytecode execution, native
verification, instrumentation, bootstrap and installation exercise different
boundaries.

| Change surface and plausible regression | Focused local evidence | Wider acceptance and hosted evidence | Boundary / evidence limit |
| --- | --- | --- | --- |
| Compiler frontend and source loading: syntax, resolution, types/effects, imports or emitted instructions regress. | `make check-compiler` runs harness and probes for lexer/parser, resolver, checker, module binding, loader confinement, source limits, compiler contracts and diagnostics. Selected CLI cases cover explanations, commands and expected failures. | `make functional` adds whole-program behavior; source conformance and bootstrap compare compiler stages. A full `next` PR runs the bounded Linux smoke: stage-2 compiler source execution, compilation, bytecode verification and execution, plus the P5 late-DNS client regression. Full suites run nightly. Main-target Check remains unchanged. | The smoke is one end-to-end example and one focused HTTP case, not a substitute for compiler, runtime, bootstrap, sanitizer, coverage or conformance suites. |
| Standard-library source: values, errors, effects or public signatures change, or compiler behavior changes while compiling the library. | There is no stdlib-only target. `make unit-runtime-probes` executes `stdlib_unit.panack`; the stdlib functional case checks public output. Compiler probes use the selected standard-library root and catch some compiler/library interface regressions. | The bounded next PR smoke compiles and executes one standard-library-backed example. The broader runtime, functional, bootstrap, sanitizer, coverage, source/bytecode conformance and package acceptance suites run nightly on Linux and macOS. Main-target Check retains the full matrix. | A single example does not cover the stdlib surface. |
| Bytecode emitter, codec or verifier: output becomes noncanonical, malformed data is accepted, or valid data is rejected. | `make check-bytecode` runs bytecode probes, native module contracts and public CLI check/disassembly cases. Fixed artifacts assert values, status/streams, bounds and rejection behavior; `make check-compiler` also exercises emitted compiler output. | Linux runtime checks remain per PR; native source/bytecode conformance on both platforms runs nightly for `next` and on every main-target Check. | Serialization/verification and VM execution are related but separate contracts; a passing codec probe alone does not prove execution. |
| VM, native runtime or host services: instruction execution, value lifetime, builtins, files, processes or environment behavior regresses. | `make check-vm` covers native VM/oracle contracts, the host-runtime probe and CLI environment/file cases. `make unit-runtime-probes` also runs direct stdlib, host and bytecode probes. | The next PR smoke runs one source and one saved-bytecode program plus the P5 late-DNS source/bytecode regression on Linux. The runtime/functional suites and VM/oracle/runner sanitizers run nightly for `next`, while remaining on main-target Check. | One example and a focused HTTP case do not cover general VM, host-service or lifecycle behavior; failures may wait for nightly detection. |
| Public CLI and functional boundary: command results, status/streams, file protection or source-versus-bytecode behavior changes. | `make check-compiler` checks command/explanation/failure cases; `make check-bytecode` checks check/disassembly; `make check-vm` checks environment/file commands. | The bounded next PR smoke covers source run, compilation, bytecode verification and bytecode run for one program. Full public-CLI and functional coverage runs nightly on Linux and macOS. | There is no separate CLI-only hosted lane; broad cases sit inside nightly compiler/runtime partitions. |
| Package manifest, project loading, archive or installation: roots escape, relocation/dependencies change, or installed instructions fail. | `make check-compiler` checks `package_manifest_unit.panack`; `make unit-runtime-probes` checks package filesystem contracts; selected CLI fixtures cover package commands. `make quick-start` checks checksum, install, first program/output, upgrade and removal. | The next PR smoke does not test packaging or installation. Nightly runs bootstrap and conformance, builds one archive per platform, and tests archive, README and installer flows. Main-target Check retains its package checks. | Package-specific defects in deferred suites may reach `next` before the next nightly; release publication remains gated by full release validation. |
| Seed compiler and bootstrap: generated stages diverge or compile different libraries/artifacts. | `make bootstrap-check` compares compiler/library fixed points across stages. It is a broad cross-stage check, not a cheap component-only probe. | Bootstrap fixed-point/seed-refresh checks move to nightly for `next`; full main-target Check still runs them on each route. | Bootstrap identity is distinct from the ordinary compiler probe suite. |
| Test definitions and routing: a suite stops running, has wrong multiplicity, or an unsafe diff is classified as docs-only. | `make ci-check` exercises docs/full selection, local/CI agreement, mixed/unknown changes, suite dispatch, multiplicity and failure propagation; harness-layout checks pin workflow wiring. | The hosted `changes` job classifies every PR delta. A full next PR runs the bounded Linux smoke and P5 late-DNS regression; merge pushes skip product smoke, and nightly runs the full test/package matrices. Main-target Check remains complete. | `scripts/validation_components.sh` reports owners but does not choose component-specific suites; unknown or shared changes remain full. |

Changing stdlib code warrants direct stdlib behavior, compiler use of the active
library, and bootstrap evidence: there is no isolated stdlib lane, and the
current component labels do not establish an independent build/test boundary.
The full integration envelope remains the nightly and release acceptance path.

#### Overlap established by the current recipes

- Before the cadence changes, every `next` PR ran seven Ubuntu 24.04 validation
  lanes and ten suite jobs across Ubuntu 22.04 and macOS 14. The interim focused
  gate kept Linux compiler/runtime plus macOS compiler validation. The current
  gate keeps one bounded Linux source/bytecode smoke; the full Linux and
  platform matrices run nightly.
- Before the earlier cadence change, `quick-start` built and smoke-tested a package from both
  `ci-bootstrap` and `ci-conformance-bytecode` on Ubuntu 22.04, macOS 14 and
  Ubuntu 24.04. Next PRs and pushes defer those package paths with their full
  suites. Nightly skips the repeated bootstrap package smoke and builds one
  package per supported platform in bytecode conformance. Main-target Check
  keeps its prior package steps.
- The runtime functional suite and source/bytecode conformance draw from the
  functional cases and examples. They share program inputs but retain separate
  public-CLI, compile, saved-artifact and failure assertions. Existing
  `tests/ci_conformance.sh` verifies that source and bytecode partitions
  together preserve the standalone conformance observations.
- Sanitizer partitions and native coverage execute overlapping VM/oracle/runner
  contracts under separate instrumentation. The `tests/ci_sanitize.sh` checks
  compare sanitizer operation multiplicity and inject failures; LLVM coverage
  separately reports native VM branch counts. Both add evidence beyond the
  ordinary behavioral assertions.

These are recipe- and fixture-level overlaps, not a full assertion identity
matrix. For `next`, a full PR now runs one Linux source/bytecode smoke and the
merge push skips product smoke; the full Linux validation, complete
cross-platform suites and branch package creation run nightly. Broader suite
failures can therefore appear after a change reaches `next`, and may remain
until the next scheduled run. Main and release checks retain full validation.

## P3 package manifest parser — 2026-10-11

The canonical `make check` passed on the macOS arm64 development host with the
working tree based on `e663b49` (PR #372 merged to `next`) plus the uncommitted
manifest parser, test and documentation changes. The workspace already had
bootstrap outputs; this was not a clean-checkout timing sample. `CFLAGS=-O2`.
The full run took **372s**: unit 200s, functional 12s, bootstrap 130s, release
smoke 4s and quick start under 1s. All tests and fixed-point checks passed. The
120s full-check and 60s bootstrap warning budgets were exceeded; the aggregate
unit phase is not the focused 15s workload.

This is close to the 375s clean alpha.12 observation recorded above but is not a
paired same-revision comparison and cannot establish causation. The parser is
not imported by the normal compiler driver or loader; it adds only its focused
unit probe to validation. No production compile/runtime timing effect is
established. The dated disposition for this isolated slice preceded manifest
loading on the normal driver path and the owner's 2026-10-12 direction. The later
P3 acceptance evidence and current GI#106 workflow inventory are recorded
separately.

## P3 explicit manifest-root CLI and loading — 2026-10-11

On `feature/p3-manifest-root-cli` based on `next` at `f131fc7`, canonical
`make check` passed on the macOS arm64 development host in **379s**. The checkout
already had build outputs, so this was not a clean-checkout sample. Reported
phases were unit 204s, functional 12s, bootstrap 133s, release smoke 4s and
quick start 1s. The 120s full-check, 15s unit and 60s bootstrap warning budgets
were exceeded; functional stayed under its 75s budget. All compiler, native,
functional, seed fixed-point, package and release gates passed. A first attempt
stopped at the runner-smoke gate because the new `--project` help line had not
yet been added to the compiler-skeleton expected output. An intermediate rerun
also exposed that native-oracle VM launches do not inherit the launcher version
variable; the fixture now reads the version through `panack --version`. The final
run passed.

The total is close to the 375s alpha.12 clean run and the earlier P3 parser
sample of 372s, but those observations are not matched and do not establish a
cost reduction or regression. Unlike the isolated parser slice, this delivery adds
manifest-root loading to the normal driver/loader path; no paired self-compile,
warm-cache or runtime comparison was made. That dated decision retained the
then-current budgets and all coverage. The owner accepted this validation-time
disposition before PR#374 merged as `1bae83f`; the checks passed, but that does
not demonstrate performance neutrality. The later owner direction in the GI#106
inventory above supersedes those budgets as active NFRs.

## P3 exported library checking — 2026-10-11

On the macOS arm64 development host, canonical `make check` passed on
`feature/p3-library-manifest-check`, based on `next` at `1bae83f`, with existing
build outputs. The latest run took **297s** (functional 12s, bootstrap 133s,
release smoke 4s, quick start 0s); the 120s full-check and 60s bootstrap budgets
were exceeded. A preceding run took 387s (unit 208s, functional 12s, bootstrap
137s, release smoke 4s, quick start 1s). The 297s run overlapped the standalone
harness verification and reused warmed build outputs; the two timings are not a
matched comparison and do not establish a cost change. The 208s aggregate unit
phase is not a comparable sample for the 15s focused-check target. The final
canonical run passed all 364 functional cases and the bootstrap/package gates.

The corrected isolated routes also passed locally: `make unit-harness`,
`make ci-conformance-source`, `make ci-conformance-bytecode`, and
`make native-sanitize CC=clang SANITIZE_SUITE=oracle`. The checks use the
source-built stage-two compiler for the new library CLI cases. This is not a
clean-checkout performance sample. No representative application runtime or
compile benchmark was run. At the time, GI#106's next action was a matched clean
base/candidate profile before P3 package acceptance. P3 package acceptance was
subsequently completed; see its profile below and the current GI#106 inventory
above for the active scope and remaining evidence needs.

## Alpha.12 performance close-out — 2026-10-10

The final clean canonical `make check` ran on the macOS arm64 development host
against `next` commit `ecc2a35347f3c061016d9e19c44a6d7451b8780c` (the merge of
PR #363). The host was macOS 26.5 (build 25F71), Apple clang 21.0.0, arm64; the
checkout had no build directory. With `CFLAGS=-O2` and `VALIDATION_JOBS=4`,
`make clean` followed by the profiled canonical `make check` passed in **375s**:
unit 200s, functional 12s, bootstrap 133s, release smoke 1s and quick start 1s.
The 120s clean-check budget was exceeded by 255s; the 60s bootstrap budget was
exceeded by 73s. The aggregate unit phase is not the focused 15s incremental
workload. All suites and assertions were retained. This is one host run; OS
cache state and unrelated host load were not controlled.

The regular Check workflow also passed for the same exact commit on Linux x86-64
and macOS arm64 in run [38069721806](https://github.com/sproates/panackelty/actions/runs/38069721806).
It partitions validation into independent jobs, so its job times are not a
single canonical `make check` observation. A separate clean-checkout focused
profile ran on both hosted reference images in
[run 38071763613](https://github.com/sproates/panackelty/actions/runs/38071763613),
using two workers, ordinary native prerequisites and initial then cached
`check-compiler`, `check-bytecode` and `check-vm` commands:

| Hosted reference | Compiler initial / cached | Bytecode initial / cached | VM initial / cached |
| --- | ---: | ---: | ---: |
| Linux x86-64, Ubuntu 22.04 image `20261004.315.1` | 459s / 127s | 26s / 6s | 148s / 145s |
| macOS arm64, macOS 14 image `20260831.0302.1` | 377s / 110s | 22s / 5s | 117s / 114s |

Each focused command has a 15s warning budget. Cached bytecode meets it; cached
compiler and VM checks exceed it substantially on both runners. The Linux and
macOS observations differ from the earlier profile of the same revision, so
retain the run artifacts and treat these as noisy single-run samples, not a
stable speed comparison. They identify no new measured hotspot that justifies
another pre-release optimization.

### Findings and disposition

Ranked by evidence from this bounded investigation:

1. **Repeated declaration-signature lookup:** confirmed by phase instrumentation
   and source inspection; a per-module declaration index reduced the median
   `check src/compiler/main.panack` time by 3.5% across three paired samples. The measured
   workload and emitted bytecode comparison are recorded below.
2. **Independent coverage-session scenarios:** confirmed as a costly focused
   test workload. Splitting it into four isolated probes retained all 41
   assertions and reduced one warm `make check-compiler` sample by about 20% at
   both two and four workers.
3. **Validation worker count:** one same-revision clean pair on macOS arm64
   measured 530.32s at two workers and 379s at four, largely from the unit
   phase. Today's clean run was 375s at four workers. This supports keeping the
   local default at four; the small run count and order do not establish cause or
   a cross-host gain.
4. **Shared module-loading cache or narrower import closure:** not selected.
   Existing probe caching already reuses verified compiled programs, while the
   measured loader share and process model do not establish that a shared cache
   is a safe or worthwhile fix. The matched runner-smoke increase from 30.005s
   to 55.515s is an end-to-end, single-host observation; it does not prove that
   namespace changes caused the increase. No comparable evidence established
   that wider import closure caused it. More accurate incremental dependency
   tracking remains a separate, larger design problem.

**Owner decision, 2026-10-10:** accept the known developer-validation latency as
a disclosed alpha.12 limitation after the evidence-backed improvements in
PR #363. Keep the 120s clean-check, 15s focused-check and 60s bootstrap budgets
unchanged, preserve all tests and coverage, and do not add another performance
optimization as an alpha.12 prerequisite. This accepts the validation-time
trade-off only; alpha.12 remains subject to its three feature gates, promotion,
package/release validation and explicit release approval. Keep the broader
GI#106 concern open and revisit it before the next compiler-heavy delivery or
when comparable evidence shows a material change.

## Namespace declaration lookup index — 2026-10-10

Phase timing on `check src/compiler/main.panack` attributed most of the 24.40s instrumented
baseline to declaration-signature resolution (8.85s) and body/effect checking
(10.45s); loading the project module closure took 3.58s. Review found that each
nominal type lookup rescanned every declaration in its owning module. The
candidate builds a per-module name-to-declaration map during loading and uses it
for signature resolution. It preserves last-declaration selection, including
malformed duplicate inputs, and does not change emitted user-program bytecode.

For the comparison, both stage-2 compilers were built from the same checked-in
seed and source tree on the same macOS arm64 host. The native VM and all inputs
were held constant; timings alternated baseline and indexed binaries, without
phase instrumentation:

| Pair | Baseline `check src/compiler/main.panack` | Indexed candidate |
| --- | ---: | ---: |
| 1 | 25.16s | 23.16s |
| 2 | 24.13s | 23.49s |
| 3 | 24.30s | 23.45s |
| Median | 24.30s | 23.45s (-3.5%) |
| Mean | 24.53s | 23.37s (-4.8%) |

Baseline stage-2 SHA-256: `54e0268ed3a2f939e22439925fb545857fc7ba0c6f67c2a7dd9cb948cd86a752`.
Indexed stage-2 SHA-256: `9c5689c7ae348f6f109b0a21fbedcaf373a3ef0ebb00aba0929fc7a0353450bd`.
Both compiled the Euler 001 example to byte-identical bytecode; both artifacts
passed verification and produced identical output. The focused module-binding
suite passed 628 assertions, source-inventory passed 23, and compiler contracts
passed. A cold-cache `make check-compiler` passed but took 214s, exceeding the
15s target by a wide margin. This full focused-suite observation is noisy and
does not isolate a causal change; the comparison covers only checking the full
compiler source. The prior latest clean canonical `make check` took 574s against
the 120s target. The final host-enabled canonical `make check` passed in 286s
(unit 115s, functional 11s, bootstrap 133s, release smoke 0s, quick start 1s).
The 120s full and 60s bootstrap targets remain unmet. This local timing does not
establish a stable speedup or timing cause.

## Parallel coverage-session probes — 2026-10-10

The focused compiler suite profiled `compiler_coverage_session_cli.panack` at
53–54s warm. It contains independent scenario groups, each with its own fixture
mutation state. Split those groups into four probe entrypoints with isolated
temporary workspaces; the original 41 `test_expect` assertions remain represented
as 15, 9, 3 and 14 assertions. The canonical and focused runners still execute
all four groups. Compilation caching remains bytecode-only, so all test bodies
and assertions run on every invocation.

One warm run per setting was measured on the same macOS arm64 host, current
candidate seed and native VM, with native prerequisites and probe caches prepared
and no other builds running:

| Probe worker limit | Before split | Four-probe split | Difference |
| --- | ---: | ---: | ---: |
| 2 (default) | 104s | 82s | -21.2% |
| 4 | 96s | 77s | -19.8% |

The split check passed all compiler probes and CLI workflows with zero failures.
The four coverage-session probe runtimes at two workers were 10s, 29s, 9s and
10s; at four workers they were 11s, 29s, 8s and 10s. Independent timing rows
overlap, so do not sum them. The largest records-integrity scenario is still
sequential because each malformed-record case mutates and restores the same
session. A cold-cache focused check with the split passed in 158s; the 15s budget
remains unmet by a wide margin. The two/four-worker samples are single warm
observations, not a stable cross-host speed claim. The 120s clean-check target
and 60s bootstrap target are unchanged. The final canonical check passed after
correcting the seed namespace fixture to construct `LoadedModule` with its new
declaration index. The focused `sh tests/namespace_seed.sh` and full check both
pass; the fixture correction provides compatibility coverage for this API change.
Unit is the aggregate canonical phase, not the focused incremental sample.

Higher concurrency alone helped less: the original suite measured 104s at two
workers and 96s at four. Moving its slowest probe to the front measured 97s and
was reverted. The probe runner already reuses verified compiled bytecode and
always reruns tests. Its conservative cache key includes every Panackelty source
under `src`, `tests`, `examples` and the selected standard library; a source
change can therefore rebuild unrelated probe artifacts. Narrowing this safely
needs complete dependency tracking or explicit dependency manifests. The
existing `make check-compiler`, `make check-bytecode` and `make check-vm` targets
are the supported component-focused routes; code changes still require the full
canonical check for integration and release validation.

## Clean validation worker-count comparison — 2026-10-10

On the same macOS arm64 development host and the same clean source revision
`4963fd9b5d9fa8cabe27db047295cbc486ab85e0`, one clean canonical `make check` at
`VALIDATION_JOBS=2` passed in 530.32s. A subsequent `make clean` and canonical
`make check` at `VALIDATION_JOBS=4` passed in 379s. The unit phase fell from 354s
to 202s; functional stayed at 12s, bootstrap at 134–135s, release smoke at 1s
and quick start at 0–1s. The four-worker run completed without failures. The
two-worker clean run's enclosing baseline script later failed in its separate
auxiliary changed-input fixture; this does not change the successful canonical
check result and is not part of this timing comparison.

Each worker setting was observed once, in a fixed order, so cache warming and
host noise are not controlled. The result supports a local default of four
workers as a measured mitigation on this host, not a cross-machine speed claim.
CI sets `VALIDATION_JOBS` explicitly and is unaffected. All suites and assertions
remain enabled. The full check (379s), bootstrap phase (135s) and focused compiler
target (95.46s in the two-worker baseline run) still exceed their 120s, 60s and
15s budgets. Keep those budgets and the RM#106 concern open; remeasure on the
reference environment before treating the improvement as general or resolved.

## Slice 8 hosted-CI follow-up and matched runner profile — 2026-10-10

At core PR #358's exact candidate head `10543db678f7d81f49eb31429a16ea9635909f72`,
GitHub Actions failed the fresh `runner_smoke` command at its 90-second bound on
runtime, coverage, sanitizer-runner, and both platform package routes. This
command executes all 355 fixture assertions and emits a byte-exact report. A
matched local macOS arm64 run used the same clean smoke entry, native VM, root,
prebuilt stage-2 compiler environment and no cached runner transcript. Base
`c2cf35d` took 30.12s and 29.89s; Slice 8 at `2dad547` took 55.35s and 55.68s.
The means are 30.005s and 55.515s (+85.0%). The command builds a fresh report
inside each run; compiler stages and the native VM were built before timing.
This measures the complete fresh-run workload on one host, not an isolated
compiler operation or a cross-platform speed claim. The slowdown is material;
GI#106 remains open. Next, the GI#106 performance delivery owner should isolate
the compiler-source/module-loading cost and review a bounded mitigation before
accepting this Slice 8 performance disposition. No project timing target is
lowered.

The smoke command's outer timeout was first raised to 120 seconds, but exact-head
hosted conformance still failed the runner smoke on Linux and macOS source runs
and both bytecode runs. The exposed job output reports only source/artifact
execution failure; it does not expose the nested command's detailed result. The
fresh full-run command is now bounded at 180 seconds to accommodate this hosted
variance while still bounding a stuck child. All 355 assertions and the expected
report are unchanged; the 120s clean-check, 15s focused-check and 60s bootstrap
targets are also unchanged. This timeout adjustment does not resolve the measured
performance concern or establish that the full CI matrix passes.

After these corrections, host-enabled `make check` passed in 321s: unit 145s,
functional 12s, bootstrap 138s, release smoke 0s and quick start 1s. The native
TCP contract could not bind loopback under the default sandbox, so this complete
rerun used host networking; the sandboxed attempt stopped at that environmental
contract before finishing. Existing build/probe artifacts were present, so
321s is a successful local acceptance observation, not a matched comparison with
the earlier 565s run. The 120s/15s/60s budgets remain unchanged.

After the runner bound was raised to 180 seconds, a clean host-enabled canonical
`make check` passed in 573s: unit 395s, functional 13s, bootstrap 137s, release
smoke 1s and quick start 0s. All phases passed; the 120s full-check, 15s
focused-check and 60s bootstrap budgets remain unchanged and are exceeded by
this observation. This clean run does not replace the matched 30.005s/55.515s
fresh-run profile or isolate the source of its slowdown.

The compiler package jobs also found stale experiment assumptions: observers see
emitted module-qualified function identities, while `locate` intentionally uses
source-level function names. The source-map fixture also used a legacy
quoted-file import. The source-map and runtime-provenance experiments now check
the respective identity forms, and the source-map helper loads through
`project/lib`; `make source-mapping-experiment` passes all 121 assertions and
`make runtime-provenance-experiment` passes all 65 assertions locally. The
source-coverage experiment now imports standard host APIs and its helper through
explicit namespaces; `make source-coverage-experiment` passes all 68 assertions.
These are test-fixture updates, not production source-map, runtime provenance,
or coverage behavior changes.

After the source-coverage import and identity corrections, clean host-enabled
canonical `make check` passed in 574s: unit 395s, functional 13s, bootstrap
138s, release smoke 1s and quick start 1s. The source-coverage experiment passes
all 68 assertions. The full-check and bootstrap timings still exceed the
unchanged 120s and 60s budgets. The test and coverage suites passed without
omission.

## Slice 8 follow-up: closure audit and current browser checks — 2026-10-10

Migrated the remaining sampled valid fixtures from implicit quoted imports to
explicit namespace aliases: local inference, indexed lookup, generic instruction
sources, the relative driver, and the project-rooted import fixture. Public
declarations are explicit where another module consumes them. The relative
driver oracle was updated only after running the old captured bytecode and the
new qualified source to the same output (`42`) and reviewing the disassembly;
only the imported function identity and its `main` call target changed. The
artifact rationale and inventory digest are recorded in
[`tests/fixtures/oracle_contracts/README.md`](fixtures/oracle_contracts/README.md).

After removing project compilation's flat compatibility route, an exhaustive
identity-only check of 59 roots passed: all functional cases, compiler-contract
fixtures, and top-level examples. This replaces the earlier 39-root probe in
which `vm_numeric_boundaries` remained deferred. No broader arithmetic proof
rule was added; that fixture now passes the identity-only route with its existing
contracts intact. Focused source-map, explanation, and coverage checks passed
after their selectors and retained evidence were aligned with emitted module
identity. The check is now maintained as `tests/identity_root_audit.sh` and runs
in `functional-impl`, so every canonical `make check` repeats the scoped audit.

`make regenerate-seed` passed the stage-2/3/4 fixed point at compiler digest
`54e0268ed3a2f939e22439925fb545857fc7ba0c6f67c2a7dd9cb948cd86a752`; the
standard-library artifact digest remains
`1ee9d9751c7e48cd2a165c0f4aae235bb324ec0d9bcbffe63c8c6eff7aa5e218`. Canonical
`make check` passed all suites in 565s, including 355 functional fixture
assertions and the maintained 59-root identity audit, release smoke, and quick
start. The functional phase took 12s; bootstrap took 133s.
Native staging was Python-free, and installed-package smoke passed. Browser
`npm test` passed 21/21 against the current core source. Playwright passed 24/24
across Chromium, Firefox and WebKit with the current compiler/standard-library
bundle; the prior WASM artifact was reused because its VM C sources and browser
host adapter are unchanged (WASM SHA-256
`a1d255de55b1ba6e14e5e0da59598754449b44735eb3b5c1483c94ca48b0b830`). The local
WASI SDK was unavailable, so no new WASM compilation is claimed.

The canonical run exceeded the 120s budget, and bootstrap exceeded its 60s
budget. This run does not isolate a cause; retain all tests and targets and make
no speedup or causal claim. Proposed disposition for merge: the GI#106 performance
delivery owner runs a matched phase profile before the next compiler-heavy
delivery is merged, or sooner if hosted CI repeats the breach, then reviews
remediation with that evidence. The concern stays open under GI#106; acceptance
of this bounded plan is presented with the final PR. The final exact-head hosted
matrix subsequently passed on core PR #358 at
`c8725b8ab16e7928afc7beb7c1217815959cc7ed`, including Linux/macOS package,
conformance, validation, source-coverage policy and warm-profile checks. Browser
PR #9 passed its exact-head workflow at
`d4989f4d3288f7559400a9f056a465dc9fc5d740`, pinned to that core revision. This
supersedes the earlier pending-CI statements above; it does not resolve the
measured performance concern or authorize merging. No tests or budgets were
waived. Slice 8's candidate acceptance is complete locally; the persistent
identity-root audit passed 59/59 and is included in the functional phase. The
final PR records completion effective on merge and closes GI#198 when required
checks pass on its exact head.

## Slice 8 coordinated migration validation — 2026-10-09

The current candidate migrates compiler/tooling APIs and standard-library export
surfaces to selected namespace imports, refreshes the namespace-capable seed,
and passes native, browser-WASI, and relocated installed-package acceptance.
The canonical `make check` passed all suites in 528s. The focused namespace body
suite passed 616 assertions. Fresh compiler stages 2/3/4 match at
`ebbb7c85c00d5fc3e9b9feb1ea8d85650707338d97fea5632bf2af0320e87436`; the standard
library artifact digest is
`1ee9d9751c7e48cd2a165c0f4aae235bb324ec0d9bcbffe63c8c6eff7aa5e218`. Browser
`npm test` passed 21/21; the Chromium/Firefox/WebKit Playwright matrix passed
24/24. Native staging passed without Python.

A separate removal probe temporarily routed all projects through staged identity
emission. `make check-compiler` failed 11 driver/source-map assertions on ordinary
projects using quoted legacy imports; the loader had skipped signature/body
identity preparation for those modules. Three added focused regressions now
show that the generic array-indexing, conditional-branch and core-call bodies
from that failure set pass identity checking and emission when the module graph,
signatures and bodies are supplied. The guarded legacy project route was
restored. The remaining work is to prepare checked metadata for legacy-loaded
modules, use identity emission only for fully checked closures, and preserve the
fallback for genuinely deferred cases until that inventory is migrated. Then
rerun native, browser, and installed acceptance. No checks were waived.

### Follow-up: explicit-import fixtures and cutover probe — 2026-10-09

Migrated the source-map CLI fixture's generic library and transitive dependency
to explicit namespace imports, and its imported generic/lowered-function map
selectors now assert module identity and exact spans. The `modules`,
`semicolonless`, relative-import, and loader-confinement fixtures now use
explicit aliases/exports or selected standard-library APIs. `make functional`
passed 355 checks and both runner-smoke executions in 58s; the focused compiler
integration probe passed 133 assertions, loader-confinement passed 4, and the
source-map CLI probe passed 54. The guarded `make check-compiler` passed all
probes with 0 failures in 96s when given a 300s budget.

A fresh forced-identity trial passes the self-hosted driver (8 assertions) and
source-map CLI (54 assertions), closing the earlier 11 driver/source-map
failures for those migrated fixtures. The full forced-identity compiler suite
still fails 4 coverage-session assertions: generated infinite-loop and trap
fixtures cannot produce accepted inventories/reports. All other probe groups
passed. The production guard is restored; inventory/session identity parity is
the remaining code-level cutover gate. Keep the legacy route until that forced
suite passes, then repeat fresh seed fixed-point and native/browser/installed
acceptance. `git diff --check` passed. No tests or budgets were waived.

### Update: identity-ready routing and canonical acceptance — 2026-10-09

The loader now retains module signatures, checked bodies and effect evidence for
ordinary files as well as namespace projects. `LoadedProject.identity_ready`
marks complete closures; source, inventory, source-map and explanation commands
select identity emission for those closures and retain the flat compatibility
route only for incomplete legacy closures. Explicit namespace projects still
fail closed. This resolves the four generated loop/trap inventory failures
recorded above.

The readiness-based compiler suite passed in 202s, and the full functional
matrix passed in 57s. Canonical `make check` passed in 303s: unit 137s,
functional 5s, bootstrap 134s, release smoke 0s, quick-start 1s. Fresh compiler
fixed points and Python-free native staging passed. Compiler stage digest:
`44ac16e15636c4218f7c3725bfdb329145fd59a0018a358a16b32b813cf043c9`; standard
library digest remains
`1ee9d9751c7e48cd2a165c0f4aae235bb324ec0d9bcbffe63c8c6eff7aa5e218`. The
remaining cutover work is to audit and migrate closures that still require
fallback, remove that path, and repeat browser/WASI acceptance. `make docs` and
`git diff --check` passed. No tests or budgets were waived.

The 528s canonical run exceeded the 120s full-check target; bootstrap took 139s
against its 60s target, while functional tests took 6s in that integrated run. A
separate post-restore `make functional` passed in 55s with loopback access. The 356s unit aggregate
is not the 15s focused incremental target. One host-level run does not attribute
the timing to this migration. Keep all tests and targets. GI#106 remains with its
existing validation owner; next action is a same-host phase profile of clean base
and candidate runs, then a bounded remediation proposal if the measurements
identify avoidable repeated work. Review that proposal before changing tests or
budgets. Website impact: none; public namespace execution remains gated.

### Follow-up: legacy-module identity preparation tests — 2026-10-09

Added three focused assertions showing that ordinary generic indexing,
conditional branches, and a core call can be identity-checked and emitted when
the loader supplies module identities, signatures, and checked bodies. The
focused module-binding/body suite passed 616 assertions. Canonical `make check`
then passed all suites in 554s: unit 385s, functional 6s, bootstrap 134s,
release smoke 1s, and quick-start 1s. The bootstrap fixed point and native
Python-free seed refresh passed. No test failed.

The 554s run exceeds the 120s full-check target, and bootstrap exceeds its 60s
target. The unit aggregate is not a focused incremental sample for the 15s
target. Compared with the preceding 528s run, this single follow-up does not
establish causation or isolate the three new assertions' cost. Keep all tests
and targets. GI#106's next action remains a matched phase profile of clean base
and candidate runs, followed by a bounded remediation proposal if it identifies
avoidable repeated work. The guarded legacy route remains until quoted-import
modules receive checked metadata and existing driver/source-map behavior passes
through identity emission. Website impact: none.

### Update: core text identity calls and refreshed seed — 2026-10-09

Added checked identity support for text `reverse` and `starts_with`, with
positive receiver-call and wrong-arity/type coverage. Migrated the corresponding
core-methods fixture to an explicit helper alias and public export. The
source-map CLI fixture, module and semicolonless callers, relative import case,
and loader-confinement checks also now exercise explicit identities or selected
stdlib APIs. The focused module-binding/body suite passes 621 assertions; the
source-map CLI suite passes 54; loader-confinement passes 5.

The checked-in v9 seed was stale for these compiler changes and has been
regenerated. Stage 2/3/4 match at
`96b0f2f2d262cf86e98f05386a875b0a2cee4b4deddbe189342f3d885d873aea`; the
standard-library artifact digest remains
`1ee9d9751c7e48cd2a165c0f4aae235bb324ec0d9bcbffe63c8c6eff7aa5e218`. The
readiness-based compiler suite passed 207 assertions in 195s. Canonical `make
check` passed in 314s: unit 145s, functional 5s (355 fixture assertions plus
runner smoke), bootstrap 136s, release smoke 1s, and quick start 1s. Seed
refresh was already at the verified fixed point and passed native staging with
a Python-free `PATH`.

At this checkpoint the ordinary `map().put(...)` and `set().add(...)` fixture
still appeared to require fallback. The follow-up below resolves that case;
this paragraph records the earlier finding.

### Follow-up: identity inference, coverage identities, and repeated acceptance — 2026-10-09

Receiver-context constraints now infer unannotated Map key/value and Set item
types for `.put(...)` and `.add(...)`. Checked `nat()` and `dec()` contracts
complete the loaded `core_ends_with` body. Loader tests confirm this ordinary
source closure is identity-ready. Coverage reporting now chooses identity-
qualified function names when those appear in emitted bytecode, falls back to
legacy names only when present, and maps qualified enum-arm probes back to
source inventory labels. Focused module-binding/body, loader-confinement,
coverage-unit, and coverage-CLI suites pass 624, 6, 37, and 39 assertions.

The readiness-based `make check-compiler` passed all 207 assertions in 232s.
Canonical `make check` passed all phases in 305s: unit 140s, functional 6s,
bootstrap 134s, release smoke 1s, and quick start 1s. Compiler Stage 2/3/4
fixed points match at
`9a3604071fd5fadcbcf6a6210eabc4171ffe2f834ef7b07cd06cdcbc2dbb4db2`; the
standard-library artifact digest remains
`1ee9d9751c7e48cd2a165c0f4aae235bb324ec0d9bcbffe63c8c6eff7aa5e218`. Native
staging remains Python-free. The compiler bundle was rebuilt into the browser
runtime; browser `npm test` passed 21/21 and Playwright passed 24/24 across
Chromium, Firefox, and WebKit. Installed-package acceptance passed in canonical
check.

The canonical run exceeded its unchanged 120s target; unit and bootstrap also
exceeded their focused targets. This remains a single-host observation and does
not identify a cause; retain all tests and budgets. The compatibility route is
still present because the full fallback-closure inventory is not complete.
Audit those remaining cases, remove the route only after all valid closures have
identity evidence, then repeat browser/WASI and installed acceptance. No tests
or budgets were waived.


## P2 Slice 7 acceptance hardening — 2026-10-08

The final Slice 7 audit added exact-position regressions for too few explicit
type arguments on direct and receiver calls. Existing tests cover excess counts,
invalid explicit types, parenthesized calls, reserved core calls, pattern and
declaration spans, source-map identity selection, and stale or malformed maps.
The compiler and VM implementation are unchanged by this acceptance-hardening
delivery.

The focused module-binding suite passed all 597 assertions; the source-map CLI
suite passed all 54 checks. `make docs` passed. Host-access `make check` passed
all suites in 225s against the unchanged 120s target (functional 6s, bootstrap
20s). The preceding explicit-call-span delivery passed in 217s. These are
separate single runs, not a controlled comparison; no cost-neutrality or causal
claim is made from this test/docs-only change.

Keep all tests and the 120s/15s budgets. GI#106 remains open under the existing
validation maintainer; its next bounded compiler-delivery comparison/remediation
review and trigger remain unchanged. This acceptance follow-up selects no
optimization. The 225s miss is disclosed for the user's explicit merge decision.
Website impact: none; namespace execution remains gated and published claims do
not change.

## Namespace checked-graph effects and await — 2026-10-07

Base: `next` after slice 4. The checker now resolves pure, ordinary and async
call/await boundaries from checked declaration and callable identities. Coverage
includes imported aliases, generic and indirect calls, async result typing,
non-Unit await use, and recovered evidence from a valid sibling. The staged
namespace execution gate remains; no bytecode, VM or runtime behavior changed.
The module-binding suite passes 556 assertions.

Canonical `make check` passed all suites in four host-level loopback runs:
126s (unit 81s, functional 4s, bootstrap 18s, plus native/package setup), 191s
(unit 146s, functional 3s, bootstrap 19s), 121s (unit 76s, functional 3s,
bootstrap 18s), and 119s on the final documentation tree (unit 76s, functional 4s,
bootstrap 17s). The observed range is 119–191s; three of the four runs exceeded
the 120s target. `make check-compiler` passed in 51s/52s on repeat and 51s on the
final implementation tree, against the 15s focused target.
This spread is not a controlled before/after comparison and does not establish that
this slice caused the increase. No required test, assertion or time budget was
removed or weakened.

Proposed disposition: keep the current targets and coverage; accept this bounded
checker slice with the observed budget misses recorded and no claim of a speedup
or causal regression. The validation maintainer, tracked under RM#106 / GI#106,
compared the exact base and head focused/full workloads on the same host before
slice 6. The paired evidence and bounded reuse assessment follow. The timing targets
remain open; no runtime performance claim is made.

### Exact base/head validation comparison and bounded reuse assessment — 2026-10-08

Compared base `ca2fa3b` (immediately before slice 5) with implementation head
`8fa9f0d` (slice 5), in clean detached checkouts on the same macOS arm64 host.
Each revision had one clean canonical run (`make clean`, then `make -j1 check`)
with native loopback access, followed by one warm focused run (`make -j1
check-compiler`). Base ran before head; no competing build ran. OS cache state and
other host activity were uncontrolled. All four checks passed.

| Workload | Base | Slice 5 head | Target |
| --- | ---: | ---: | ---: |
| Clean canonical `make check` | 193s | 193s | 120s |
| Warm focused `make check-compiler` | 51s | 52s | 15s |

The full check is equal at the timer's one-second resolution; the focused result
differs by one second. A single pair cannot distinguish a small code effect from
run-to-run noise, and these results do not establish causation or cost neutrality.
The base itself also exceeds both budgets, and no difference is resolved by this
pair. Retain the established budgets and all coverage.

The bounded loader/core reuse assessment found that `tests/run_probe.sh` already
reuses only verified compiled probe artifacts, keyed by the VM, seed, source and
source-tree digests; it reruns each probe and never caches test results. Public
runner commands use separate process invocations, so in-memory loader reuse cannot
cross calls. The earlier six-command phase sample puts loader-minus-startup at
about 18ms per command, with uncontrolled host/cache noise. A shared cache or
long-lived compiler service would add invalidation and diagnostic/failure-isolation
state for a small and unproven share of the full-check cost. No reuse optimization
is selected. Preserve the existing cache and failure contracts, and repeat a
matched comparison if a later change materially affects loading or checking.

The measurement itself required two clean full checks (193s each) and two focused
checks (51–52s). The existing baseline tooling already records these workloads;
wrapping the same executions in another script would reduce manual polling but
not the elapsed validation time, so no new measurement script is warranted.

### Namespace identity emission and loading — 2026-10-08

The staged source-built compiler now emits the bounded, checked namespace subset
using module identities, preserves the selected entry `main`, and confines module
loading to the entry and standard-library roots while rejecting symlink traversal.
The canonical full `make check` passed all gates in 123s against the unchanged
120s target. This run provides no distinct unit-phase timing, and a single run
does not establish that this slice caused the three-second overrun. The focused
module-binding probe passed 575 assertions, loader-confinement probe passed 3,
and the stage-2 compiler-driver probe passed 12; `make docs` also passed. The
bootstrap fixed point and seed-refresh path passed within the full check. Proposed
delivery disposition for owner acceptance: retain the full/focused budgets and
coverage, accept this bounded correctness delivery with the observed full-check
miss recorded under the existing GI#106/RM#123 ownership, and make no speedup or
causal-regression claim. The user accepted this disposition with merge approval
for PR#331, which merged to
`next` on 2026-10-08. Broader body, diagnostic/tooling, browser, installed and
coordinated seed/source acceptance remain open for later P2 work.

### Namespace guard-helper identity follow-up — 2026-10-08

The identity emitter now rewrites guarded-type predicate calls and namespace
calls through their resolved declaration identities, including nested expressions,
conditionals, blocks and match arms. The module-binding probe passes 577
assertions, including two modules with the same guarded-type and helper spellings;
the stage-2 compiler driver passes all 12 checks against the rebuilt compiler.
The canonical `make check` passed in 197s on its first run and in 123s on the
final host-loopback run, against the unchanged 120s target; bootstrap took 19s
and 18s respectively, and both included stage-2/stage-3 fixed-point and
seed-refresh checks. The final run also passed the native TCP contracts. An
intervening sandboxed retry failed because the native tests could not bind their
loopback sockets; rerunning with host loopback access resolved that environmental
failure. These successful timings vary by 74s, and neither is a paired
base/head comparison. They do not attribute the budget misses to this change.
No tests, budgets or coverage were reduced.

Proposed disposition for merge approval: retain the 120s/15s targets and all
coverage; accept this bounded identity-correctness follow-up while keeping the
observed validation miss open under the existing GI#106/RM#123 ownership. Make no
speedup or causal-regression claim. The validation maintainer's next action is a
matched base/head full and focused comparison before performance acceptance;
review the concern at the next compiler-heavy slice or when comparable evidence
changes. This PR is an intermediate P2 slice-6 delivery; broader acceptance
remains open.

### Namespace generic identity execution coverage — 2026-10-08

The entry fixture now imports two modules that both export `Item[T]`, `make`,
and `identity[T]`. Its complete program constructs and reads both generic record
identities and invokes both generic functions. `make check` passed, including the
source and saved-v9-bytecode runs with exact output; the namespace body probe
passed 577 assertions. The full check took 195s against the unchanged 120s
budget; the functional phase took 4s and bootstrap took 20s. This delivery changes
only namespace test fixtures and informational coverage/roadmap records, not
compiler or VM implementation. The new measurement does not establish that the
fixture caused the budget miss. The matched base/head comparison below records
the requested evidence.

Proposed disposition for merge under existing GI#106/RM#123 ownership: retain
all coverage and the 120s/15s targets, make no causal-regression or speedup claim,
and keep performance acceptance open. The validation maintainer's next action
is a matched base/head full and focused comparison before the next compiler-heavy
slice; review the concern at that slice or when comparable evidence changes. The
owner accepted this disclosed disposition by merging PR#334 under the standing
exact-head green-pipeline authorization. This remains an intermediate slice-6
delivery, not P2 completion.

### Matched validation for namespace generic identity coverage — 2026-10-08

Compared the exact parent of #334 (`9cad9175d5ec91c61b43a87b5612ea1041541368`)
with #334's merged head (`96c7fb52968c6f8c29b0143fb9a6d24b39707bde`) in clean,
detached checkouts on the same macOS arm64 host. The base ran first, followed by
the head; no other validation build ran concurrently. Each revision had one clean
canonical `make -j1 check` after `make clean`, then one warm `make -j1
check-compiler`. Native loopback access was available. All four commands passed.

| Workload | Pre-#334 base | #334 head | Target |
|---|---:|---:|---:|
| Clean canonical `make check` | 200s (199.78s wall) | 200s (200.32s wall) | 120s |
| Warm focused `make check-compiler` | 54s (54.03s wall) | 55s (54.83s wall) | 15s |

The full-check measurements are equal at the project's one-second timer
resolution; the focused head is one second slower. Both revisions exceed both
budgets. This single pair does not establish that #334 caused or avoided the
overruns, nor does it establish performance neutrality. Host activity and OS
cache state were not controlled. Retain the existing budgets and all coverage;
make no speedup or causal-regression claim. GI#106/RM#123 performance acceptance
remains open for later compiler-heavy work or comparable evidence. This remains
an intermediate P2 slice-6 delivery, not P2 completion.

### Nested generic payload emission follow-up — 2026-10-08

The two imported fixture modules now each define `Item[T]`, `Envelope[T]`
containing that item, and `Outcome[T]` with a `Finished(Envelope[T])` payload.
The entry constructs each module's nested records and outcomes, calls both
same-spelled generic identities, matches both same-spelled variants, and reads
the payload fields. The staged compiler's source and saved-v9-bytecode runs
both produce exact output `41`, `42`, `41`, `42`. This expands checked-subset
execution evidence; it changes no compiler or VM implementation and does not
enable public namespace execution.

The clean canonical `make -j1 check` passed in 200.88s wall (200s at the
project timer's resolution), with bootstrap in 19s, against the unchanged 120s
budget. After that build, warm `make -j1 check-compiler` passed in 54.90s wall
(55s reported), against the 15s target. Its first run immediately after `make
clean` took 85s while rebuilding the native toolchain and is not comparable to
the warm focused target. These single observations are near the previous
#334-head measurements of 200.32s and 54.83s; they do not establish the fixture's
causal cost. The target-matched routed validation then passed on the warm tree in
124s, four seconds over the 120s budget. Its earlier sandboxed attempt failed at
`unit-runtime`; rerunning with host loopback access passed. Both timing budgets
remain exceeded. Retain all tests and budgets; make no performance-neutrality
claim. The validation maintainer owns the open GI#106/RM#123 follow-up; next,
repeat the comparison after the next compiler-heavy change, with review before
that merge or sooner if hosted CI repeats the budget breach.

### Namespace indirect callable identity follow-up — PR#342 — 2026-10-08

The staged namespace fixture now passes same-spelled imported function references
from two modules as `PureFn` values and invokes them indirectly. Source and saved
v9-bytecode runs both produce exact output `41`, `42`, `43`, `44`, `41`, `42`.
This delivery changes test fixtures, the stage-2 driver expectations and
informational coverage/roadmap records; it changes no compiler or VM implementation.

The canonical `make check` passed in 202s against the 120s target; the functional
phase took 5s and bootstrap took 19s. Native test artifacts were rebuilt during
this run, so it is not a matched comparison with the #337 run (200.88s). The
one-second difference does not establish causal cost. Keep all tests and existing
120s/15s targets; make no performance-neutrality claim. The next matched
comparison remains due after a compiler-heavy change under GI#106/RM#123; this
test-only delivery does not trigger it.

## Namespace guard proofs — 2026-10-07

Base: `next` after slice 3, macOS arm64. The slice adds checker-only,
identity-keyed bounds facts for branch conditions, guarded conversions,
`Nat` subtraction and local mutation invalidation. It does not change the VM,
runtime semantics or bytecode format; previously accepted programs retain their
existing emitted behavior. Canonical `make check` passed all suites, including
543 compiler module-binding assertions and native loopback contracts. One run
took 125s and the final run took 118s against the 120s full-check target. The
final run reported 75s for the aggregate unit phase; that is not the distinct
15s focused incremental check. The targeted module-binding probe passed all 543
assertions in 0.40s with the native toolchain already built. No comparable
before/after sample was taken, so these figures do not establish a checker
regression.

Proposed merge disposition: retain the existing 120s full / 15s focused targets
and leave checker-performance attribution open; both the final full check and
focused incremental target must pass in their applicable environments. Responsible role:
validation maintainer, tracked under RM#106 / GI#106. Next action: before the next
checker-heavy slice, compare base and head focused compiler-unit and canonical
validation timings on the same host. Review trigger: before merging that slice,
or sooner if CI repeats the breach. No runtime performance claim is made. The
PR handover presents this proposed trade-off for owner acceptance.

## Source-coverage feasibility — 2026-10-05

Base: `7599b30` on `next`, Linux x86-64, `cc -O2`, Node 24.19.0. The test-only
`make source-coverage-experiment` passes **68 explicit checks** in **7.28s wall**
(6.54s user, 0.77s system), including building its observer with native libraries
already built. The ordinary VM, compiler, bootstrap seed and bytecode format are
unchanged. The new target runs separately in Linux/macOS compiler CI jobs and
is not added to the canonical native `make check` workload.

| Observation | Five samples | Median |
| --- | --- | --- |
| Ordinary small-fixture compilation, wall ms | 111.777, 166.996, 119.366, 119.141, 186.299 | 119.366 |
| Mapped compilation, wall ms | 135.752, 164.089, 151.381, 161.724, 149.022 | 151.381 |
| Bulk loop execution, CPU seconds | 0.044578, 0.042063, 0.045198, 0.039585, 0.045444 | 0.044578 |
| Counted single-step loop, CPU seconds | 0.055882, 0.058227, 0.049971, 0.050097, 0.062538 | 0.055882 |

Samples were taken without other local validation running. Runtime order
alternates each round; compile pairs are ordinary then mapped. The mapped
compile median is approximately 27% higher and the counted execution median
approximately 25% higher for these fixtures. Neither is a production regression:
the map already exists, and only the experimental observer counts. Five small
shared-host samples do not establish general overhead bounds. The future
in-dispatch collector must measure its own enabled/disabled costs.

The basic fixture artifact is **217 bytes**, its complete-source sidecar is
**3,481 bytes**, and the observer's extra counter/index tables use **688 bytes**.
These are measured sizes, not process RSS. Fixed allocation is also asserted
unchanged between a two-step prefix and the complete 30,000-iteration loop.
Execution CPU samples exclude report output and artifact decoding; the full
target wall time includes them. The nested compiler preserves exact output
bytes but is explicitly not counted. See the
[experiment decision and limits](experiments/source_coverage/README.md).

The local environment lacked an external `time`. A scratch-only executable
adapter using Bash's real `time -p` accounting passed the existing timing and
failure-propagation contracts without changing repository tests. A generated
root VM lost its executable mode during the initial build attempt; restoring
that generated binary's mode allowed validation to proceed. A later two-worker
canonical attempt reached the existing runner-smoke failure at **416s** (unit
384s); the bounded runner has a 90s subprocess deadline. The supported
`VALIDATION_JOBS=1 make check` retry **passed in 343s**, including unit (227s),
functional, bootstrap fixed points, seed refresh, release smoke and quick start.
This used the already built native toolchain and probe cache from the earlier
attempt, so it is not a clean reference-environment benchmark. Hosted checks
remain required before integration. No timeout, assertion or coverage gate was
relaxed.

Disposition: retain the existing **120s full / 15s focused** targets and open
GI#106 performance work; accept the isolated feasibility-target cost if final
correctness checks pass. The validation maintainer retains the existing
loader/core reuse assessment next action. This slice changes no production
compiler or runtime path and makes no claim to resolve those budget breaches.
Environment setup should preflight external timing and generated executable
availability; a validation-policy bypass would not address that setup friction.

## U3 local effect explanations — 2026-10-03

Baseline `46bccfa` and the candidate seed compiled the exact baseline compiler
source and library with the same native VM, serially, using forward/reverse
order. No validation or review probes overlapped these samples. Two compiler
runs per revision averaged **5.977s before / 6.127s after** (+2.5%); all outputs
were byte-identical to baseline seed SHA-256
`5d02c622bebc4cfeed28e8a212b2c0dec86551371d486a8665281839364f0ee7`.
Per-child Linux `wait4` peak RSS was 118,300–118,348 KiB before and
118,372–118,376 KiB after. These small samples do not establish a general bound.

A fixed small program compiled in a five-run median **40.7ms / 41.2ms**, with
identical bytecode and 10,664 KiB measured peak RSS for both seeds. On that same
program, five explanation invocations had median **42.2ms / 43.7ms**; the latter
includes the newly retained and rendered effect boundaries. Timings include
process startup. Query timings ran before then after, not interleaved, and are
observations rather than a statistical regression guarantee.

Ordinary mode retains no effect entries, but the shared traversal returns a
record containing diagnostics and an empty evidence array. It is not a zero-cost
implementation claim. Query mode retains local boundaries for loaded definitions;
large-query retention and U0's broader experiments remain open. Seed size grows
from 309,613 to 316,297 bytes (+6,684), without a bytecode version change.

Canonical clean `make check` passed in **150s** (unit 112s, functional 5s,
bootstrap 19s, plus native/package setup). The full 120s and unit/incremental 15s
budgets remain unmet under #106; no test was removed or skipped. The earlier
PR #221 run was 186s on its then-current tree, not a controlled same-input pair.
All 196 focused explanation assertions, 36 CLI assertions and 343 functional
cases passed. A baseline/candidate comparison over 227 existing compiler-contract
fixtures matched exit status, stdout, stderr and artifacts exactly (43 accepted,
184 rejected). Independent review added seven targeted parity probes and found
no actionable correctness issues.

## Compiler lookup and validation cost — 2026-10-02

The user selected bounded performance work under #106 after PR #219 and asked
whether recent compiler changes caused slower validation. Baseline: `f379c50`;
Linux x86_64, GCC 13.3.0, native `-O2`, default two validation workers. No other
build or measurement ran alongside the baseline or fixed-input timing samples.
The later independent review and seed refresh were not timed benchmarks.

### Isolating compiler revision cost

Five historical seeds compiled exactly the `de26483` compiler source tree and
standard library using the same native VM. Two runs used forward/reverse revision
order. Every output had SHA-256
`9888463f9310890f09c32439f9ca6ff66e6ba485cbdf150f69e7a3916a2af30f`.

| Seed revision | First run | Reverse-order run | Mean |
| --- | ---: | ---: | ---: |
| U1 baseline `de26483` | 15.737s | 16.515s | 16.126s |
| Frontend spans `6d10c1b` | 16.232s | 16.819s | 16.526s |
| Instruction sources `60010dc` | 16.876s | 17.279s | 17.078s |
| Source-map CLI `cbae41b` | 16.631s | 16.769s | 16.700s |
| Explanations `f379c50` | 17.552s | 17.009s | 17.280s |

The final mean is 7.2% above U1 and 3.5% above #218 on this workload. Two samples
are bounded observations, not a statistical general regression guarantee.
Compiler `.panack` source grew from 233,433 to 273,290 bytes (17.1%) over the same
interval. Self-compilation and compiler-importing tests therefore also process
larger inputs; comparing full checks alone conflates implementation overhead,
input growth, new tests and host variation.

### Where clean validation spends time

A fresh profiled baseline `make check` passed in **366s**: unit 274s, functional
6s, bootstrap 68s, quick-start 1s, plus native setup. The unchanged warm
`make check-compiler` passed in **33s**. Both exceed their 120s/15s budgets.
Profiles retain every executed test; no result caching or changed worker count.

Large unit costs include compiling driver and snapshot helpers (24s each),
compiler-contract tests (24s), instruction-source tests (23s), source-map tests
(21s), explanation tests (20s) and checker tests (15s). Most of these probes then
execute in under the profiler's one-second resolution. Native oracle coverage
includes a 50s fixture-runner execution, which itself compiles source and bytecode
fixtures. These observations are nested/overlapping and **must not be summed**.
Bootstrap's native seed-refresh transaction is also intentionally fresh.

A temporary native instruction counter attributed **265,754,650 of 342,311,954
VM instructions (77.6%)** to `record_type`, `guarded_type`, `variant_type`,
`function_type` and `enum_type` while the baseline seed compiled the fixed U1
source. This is dispatched-instruction count, not a CPU-time percentage. The
counter only incremented a per-function field at dispatch and printed totals on
successful exit; its binary was never used for elapsed comparisons or validation.
A separate `-pg` CPU sample indicated interpreter/value traffic, motivating the
language-function counter rather than a speculative native lookup change.

### Bounded improvement

`indexed_program` retains source-order declarations and builds immutable
per-kind declaration indexes plus variant-owner/type/payload metadata. Parsing
and module combination both construct fresh indexes. Checker and constructor
lookups use those indexes; malformed duplicate declarations preserve each old
scan's last-match result, while the resolver still rejects the duplicates.
Native Maps themselves use linear scans and persistent copying: this removes
repeated interpreted declaration traversal, not all linear cost. There is no
new CLI mode, skipped safety check, bytecode format, source-map or evidence loss,
dependency cache, test selection change or separate compilation.

The initial isolated prototype comparison on the fixed U1 source measured
6.131s and 6.042s around an unchanged 15.659s baseline run. All three produced the
same bytes above: about 61% lower compilation time in this comparison.

Final canonical `make check` after all implementation/test edits passed in
**186s**, versus the same-host 366s baseline (49.2% lower elapsed time).
Unit validation fell 274s to 138s; functional stayed 6s; bootstrap fell 68s to
23s. Native setup and package/quick-start also passed. Worker settings and test
coverage are unchanged, except the additional 19 lookup assertions and three
public-CLI checks. The full 120s and incremental/unit 15s budgets remain unmet;
this is a bounded improvement, not completion of #106.

The unchanged warm `make check-compiler` passed in **32s** versus 33s before:
there is no material warm-path improvement in these single samples, because
compiled-probe reuse already removes the expensive compilation work.

Final same-VM/source comparison using the refreshed seed:

| Workload / metric | Before | Indexed candidate |
| --- | ---: | ---: |
| Fixed U1 compiler source, elapsed | 16.7896s | 6.5460s |
| Same child process, peak RSS | 103,576 KiB | 103,692 KiB |
| Small program, five-run median | 58.7ms | 58.0ms |
| Small program, peak RSS range | 7,912 KiB | 7,844–7,912 KiB |

Elapsed observations include process launch; Linux `wait4` provides per-child
peak RSS, not a retained-AST measurement. The one compiler pair cannot establish
a general memory bound; the small timings show no material change beyond noise.
Every before/after artifact is identical. Small-program SHA-256:
`90570ceb9ef26fbc7e1355399fcf45027d19ee5018904180b4b91df8baba251d`.
The compiler seed itself grows from 308,735 to 309,613 bytes (+878 bytes), while
user-program artifacts stay unchanged. README/SPEC and source-map/explanation
contracts were reviewed: no public syntax, option, proof or attribution contract
changes require alterations there.

### Reproduction and scope

Use a detached `de26483` worktree and extract each revision's
`bootstrap/compiler-v9.bc` with `git show`. From the detached worktree, set
`PANACKELTY_STDLIB_PATH` to its absolute `src/stdlib`, then time the same current
native VM running each seed with `compile src/compiler/main.panack -o OUTPUT`.
Hash each output; alternate seed order and avoid concurrent builds. Time the
unmodified and candidate seeds with the same VM, source and environment.
For validation, set absolute `VALIDATION_PROFILE_FILE` and
`VALIDATION_PROFILE_RUN`, run `make clean && make check`, then
`make check-compiler` without cleaning. The profiling protocol above remains
unchanged; wall-clock one-second rows locate large costs, not tiny operations.

The previous seed produces the indexed compiler byte-for-byte; fresh stages
2/3/4 converge at
`5d02c622bebc4cfeed28e8a212b2c0dec86551371d486a8665281839364f0ee7`.
The standard-library fixed point remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
Expanded unit and imported public-CLI coverage preserve independently expected
results. Independent review found no actionable findings: 1,540 direct
comparisons against the original five scan implementations covered duplicate and
cross-kind names, empty/Unicode keys, declaration rotations and module merging;
79 existing sources had exact checking/explanation stdout/stderr/status parity;
all 22 accepted sources compiled to identical bytes. A custom imported generic
fixture preserved explanation/source-map bytes and runtime output. All 220
compiler-contract assertions passed independently. Review probes completed before
final timed validation. Broad cache invalidation and general performance budgets remain #106
follow-ups; compiler mode design is recorded separately in #220.

## Separate coverage host acceptance, 2026-10-02

PR #203 merged as `5381bc5`. Main Check `36935711159` passed all required native,
platform and website gates. Pages `36935939432` restored the browser-certified
website, skipped duplicate browsers and passed deployment/live verification.

| Observation | Result |
| --- | --- |
| Check-through-packaging validation | 182s conservative wall bound |
| Merge-to-verified-live | 212s wall time |
| Initial Check queue | 3s |
| Publication-only validation | 41s; excludes originating Check, not an end-to-end result |
| Website preparation / packaging | 20s / 19s |
| Deployment / verification | 10s / 6s |

This changed publisher code and used full validation. It is not a routine
website-only cold/warm acceptance sample. The 120s/180s targets remain unchanged.
The homepage, old `/coverage/` and `/coverage/html/` entry points matched merged
bytes via independent HTTP checks; website provenance identified `5381bc5` and
Check `36935711159`. The landing layout was inspected in the live browser.

Coverage workflow `publish.yml` was enabled and its main cron was
`7,22,37,52 * * * *`, but no scheduled run had appeared during investigation.
Manual run `36938575919` passed preparation, deployment and every-file live
verification in 51s. Its report advanced from core `9ef402d` / Check `36926148148`
to `5381bc5` / Check `36935711159`, artifact `11198500306`. Live website identity
remained unchanged and no new core Pages run appeared. No code fix was needed
for report selection, download or publication.

This establishes independent report refresh, not automatic schedule delivery.
The schedule's root cause is not established. GitHub's
[documented delay/drop behavior](https://docs.github.com/en/actions/how-tos/troubleshoot-workflows)
is a possible explanation, not proof of a particular service incident.
#187 retains scheduled-run, core-only production and routine cold/warm acceptance.

## Website publication dependency assessment, 2026-10-01

Assessment for [#187](https://github.com/sproates/panackelty/issues/187), after
PR #192 (`58a07bd`). The user authorised investigation and a design proposal;
this section does not implement or approve changing publication policy.

### Evidence and the actual dependency

| Production Pages run | Validation excluding observed dispatch | Merge-to-live wall | Artifact lookup | Check selection and coverage download |
| --- | ---: | ---: | ---: | ---: |
| [36910124129](https://github.com/sproates/panackelty/actions/runs/36910124129), PR #191 | 132s | 174s | 9s | 21s |
| [36912354959](https://github.com/sproates/panackelty/actions/runs/36912354959), PR #192 | 155s | 191s | 5s | 50s |

Both passed deployment and live byte/provenance verification. Both subsequent
automatic runs skipped duplicate publication. The 50s step includes API lookup,
polling and download; it is not a measurement of 50s idle time alone. PR #192's
103s PR validation excludes this production step and cannot establish the
production budget. Browser execution was 45s and image initialization 27s in
both production runs. These are two observations, not a latency distribution.

The dependency chain is visible in `.github/workflows/pages.yml`:
`publish` calls `pages_ready.cjs`, which calls `pages_source.cjs`. The selector
first fetches current main, then requires a successful **whole Check workflow**
for exactly that SHA before selecting any coverage report. Thus an already
available coverage artifact cannot unlock publication while packaging runs.

In [Check 36912354646](https://github.com/sproates/panackelty/actions/runs/36912354646),
coverage completed at 19:12:36 UTC; the `test` gate completed at 19:12:45;
macOS runtime packaging completed at 19:12:53; the last package compatibility
gate completed at 19:13:03. Website browsers had finished at 19:12:18. The Pages
selection/download step ran approximately 19:12:26–19:13:16. This explains why
reducing artifact lookup and polling did not remove the main bottleneck.

There is also a merge-time coupling: `ci_scope.sh` only has `docs` and `full`
routes. `validation_component` recognises website files, but every component
other than documentation/process still selects `full`. `check.yml` then runs
all seven native suites and ten platform/package slices. Changing a website
file therefore still invokes core validation, even though Pages never uses the
resulting native packages. Moving files alone would not fix the selector contract.

| Published component | Real inputs and required evidence | Current extra dependency |
| --- | --- | --- |
| Website/playground | `site/`, checksum-pinned browser v0.1.1 archive, assembly/publisher code, fingerprint, link/assembly tests and all 24 browser scenarios | Current-main whole Check, native packages and newly generated coverage |
| Native coverage | Report artifact from a trusted successful main Check, report identity/date, safe attachment and live verification | Selection requires current-main Check even when an older eligible report is already available |
| Release promotion | Explicit pin/checksum change and tests against that released browser artifact | No native build output is consumed by site assembly |

This follows `assemble_site.sh`, `fetch_playground.cjs`, `site/playground.json`
and `attach_coverage.sh`. Shared build/routing/publisher changes still need core
tests when they can affect core behavior. The classification boundary must be
reviewed, not inferred just from a file's directory or component name.

### Alternatives and recommendation

| Alternative | Benefit | Limitation / decision |
| --- | --- | --- |
| More polling/lookup tuning | Small bounded overhead reduction | Cannot remove the whole-Check dependency; not the next remedy |
| Wait only for the coverage job | Earlier fresh coverage | Changes the existing successful-whole-Check trust rule; could publish coverage from a subsequently failed run. Reject for this slice |
| Independent validation decisions, one publisher in core | Removes website-only core builds and waits; preserves coverage trust, URLs and one production writer | Recommended first implementation; requires explicit route and source-selection policy changes |
| Full website repository split #178 | Strong ownership separation | Still needs the same artifact/coverage contracts, plus permissions, previews, domain and rollback migration. Keep unscheduled until the smaller boundary is proven |

The recommendation changes **which evidence applies to which output**. It does
not remove native checks from core, mixed, shared or unknown changes; it does
not accept reports from incomplete or failed Check runs. All 24 browser scenarios
remain required for changed website inputs in this slice. It needs no new host,
domain, repository or self-hosted runner.

### Proposed contract and event behavior

1. Add a narrowly reviewed `website` route alongside `docs` and `full`. Its
   initial allowlist covers static `site/` assets and the explicit browser pin;
   file modes, deletions, renames and mixed changes must be checked. Publisher,
   routing, workflows, unknown paths and shared scripts retain `full` initially.
   Website-only changes run documentation, website automation/assembly, release
   integrity and full browser validation without native builds. Existing required
   compatibility gates must depend on successful applicable checks; skipped,
   missing or failed website validation must never yield a green gate. Audit
   required check names/rules before implementing; no branch-protection bypass.
   Concretely, extract preparation/browser validation into a reusable unprivileged
   workflow called by Check when website inputs change. Website-route compatibility
   gates depend on that result instead of native matrices; full-route gates retain
   native dependencies and include website validation where applicable. The
   privileged publisher consumes the exact successful main validation artifact,
   rather than running a second browser suite or making validation depend on
   deployment. Check never waits for publication, so there is no circular wait.
   PR artifacts remain ineligible for production. This also makes the required
   gate contract explicit without assuming permission to alter repository rules.
2. Split source selection into independent website and coverage decisions.
   Website evidence records immutable source SHA, input fingerprint, browser
   pin/test-suite identity and successful website validation. For `website`
   changes this is sufficient without current-main native Check. `full` changes
   continue to wait for exact-source successful Check before website adoption.
   Bind routing evidence to exact base/head revisions, not mutable labels or a
   caller-supplied claim. Inherited website-only classification must not allow a
   later mixed commit to bypass its full gate.
3. On a website publication, attach the latest eligible coverage from a trusted
   successful main Check at or before the selected website source's ancestry.
   Do not wait for a new report merely because main advanced. Keep coverage SHA,
   report timestamp and Check ID visible and distinct from website SHA. This
   intentionally extends the existing documentation-only reuse policy to
   independently validated website edits. Missing, expired, corrupt or untrusted
   required artifacts fail closed; preserve the existing live site and require
   an explicit successful rebuild, rather than silently deleting coverage.
4. On successful core Check completion, update coverage using the latest
   successfully published/validated website artifact. Do not promote changed
   website inputs from current main while their validation is pending or failed.
   The coverage SHA may be newer than that website SHA; record both honestly.
   Preserve every website/playground byte and skip browser provisioning. Native
   Check failure leaves previous coverage and website intact.
5. Keep the single production concurrency group and a single deploy operation
   that publishes the assembled site plus coverage. Re-select eligible sources
   after acquiring the writer slot and recheck identities before deployment.
   Stale queued triggers must not roll either component back. If sources advance,
   fail/retry explicitly; do not combine an unchecked website with fresh coverage.
   Preserve selected byte hashes and provenance in the deploy artifact and verify
   them live. Exact duplicate pairs skip deployment. Retain existing URLs.
6. Store website validation provenance independently from whole-Check identity.
   Retain an immutable coverage-free website artifact even when a newer core
   commit exists; automatic coverage refresh restores it by its recorded identity.
   Separate publisher revision, website source and coverage source in provenance.
   Version the provenance schema and test transition from today's fields. An old
   artifact with insufficient evidence requires revalidation, not guessed trust.

| Event | Website adoption | Coverage adoption |
| --- | --- | --- |
| Static website/pin-only edit | After applicable website tests; no native wait | Most recent eligible existing report |
| Core-only change | Keep previously accepted website bytes | New report only after whole Check succeeds |
| Mixed/shared/publisher change | Exact-source whole Check plus website tests when inputs changed | Eligible report after whole Check succeeds |
| Documentation-only change | No unnecessary website adoption or browser run | No publication unless selected report/component identity changed |
| Failed validation, expired artifact, API failure | Preserve live site; explicit failure | Preserve live report; explicit failure |

For manual refresh, select the same eligible identities; explicit cold rebuild
forces website tests without changing pins. The initial bootstrap must have both
a validated website and a successful coverage report. Do not rely on copying
unverified public bytes as the trust source. Rollback uses a retained, verified
component pair via the same writer and live checks; it must be explicit and
distinguishable from automatic monotonic selection.

### Acceptance and bounded delivery estimate

Estimate: **medium, two implementation PRs after this assessment**, potentially
a third if hosted race/transition evidence exposes defects. This is an estimate
for the same-repository boundary, not the full #178 migration.

- PR A: exact route/evidence model, narrow website-only validation and independent
  coverage selection for website publication. Preserve full routing for shared
  and publisher edits. Regressions must exercise complete route-to-gate decisions,
  fake API histories, wrong SHA/base, malformed modes, missing evidence and failed
  website tests. Update architecture, testing and provenance contracts together.
- PR B: coverage-only reuse of accepted website artifacts, race-safe single-writer
  integration and production acceptance evidence; remove superseded current-main
  coupling code/tests only once replacement invariants are covered. Verify
  schema transition, retained URLs, rollback and expiry/error behavior.

Neither PR closes #187 on implementation alone. Required evidence includes:

- Website-only change invokes no native builds and cannot merge/publish with
  failed website checks; core/mixed/shared/unknown changes retain native gates.
- Successful core-only Check publishes genuinely changed coverage through hosted
  artifact restoration with zero website assembly/browser provisioning. Compare
  every website file before/after; preserve report and website source identities.
- A core failure cannot publish its report; a failing/newer website cannot be
  adopted by coverage refresh. Test overlapping pushes, delayed completions,
  reordered API history, retries, duplicate triggers, missing/expired artifacts,
  corrupt downloads and main advancing before deploy. Check identity immediately
  before publication and demonstrate no rollback under stale queued triggers.
- Measure at least two cold and two warm website-only publications and a real
  changed-coverage refresh. Retain all samples, including misses. Keep the agreed
  120s validation / 180s merge-to-live budgets; also report merge-to-live wall,
  initial queue, observed dispatch, image pull, tests, assembly and live checks.
  Report mixed/full pipeline timing separately without silently weakening its
  acceptance. Confirm applicability of the original budgets to mixed maintenance
  changes with the user before claiming complete acceptance.

Subtracting the latest 50s selection/download step would give 105s validation
and 141s merge-to-live wall, but this is only a counterfactual lower bound: old
coverage still needs selection/download, scheduling varies and real production
measurements are mandatory. No budget achievement or hosted changed-coverage
reuse is claimed by this assessment.

The assessment is an intermediate part of #187, not a separate completed outcome.
Ledger remains 2/3; programme #180 stays paused. #178 remains an independent,
unscheduled ownership/migration proposal. Implementation requires acceptance of
the policy above and each later PR still requires explicit merge permission.

## Website prepared environment assessment, 2026-10-01

Issue #187 / PR #189. Agreed budgets: routine website validation 120s and
merge-to-live 180s, for cold and warm runs, excluding separately reported queue.
The prior Pages build in run 36893783723 lasted 784s (13m04s).

At `d6ffac7`, run 36898308883 used the official digest-pinned Playwright 1.63.0
image and all 24 scenarios with three workers. Attempt 1 passed: changes 4s,
prepare 10s, browser job 80s (including image initialization; test execution
44.2s), packaging 8s. First job start to packaging completion was 109s.
Attempt 2 passed on another fresh hosted runner: prepare 8s, browser 80s,
packaging 8s. Raw validation wall time was 148s; the job API recorded the first
job starting at 17:20:49 UTC but its first runner step at 17:21:26 UTC. Excluding
that observed 37s startup dispatch gives 111s, before any further dispatch
adjustment. Do not label this repeat run as a cached-container or production
artifact-reuse measurement: both PR runs executed the full browser suite.

The initial image trial rejected all Firefox launches because the mounted home
was owned by a different user. Aligning `/github/home` ownership with the
container user fixed it without redefining HOME or disabling browser tests.
Both successful samples preserve all test cases. Package installation was small
relative to browser execution/image initialization, so a derived Node-dependency
image is not justified by these samples.

Production website pushes now validate alongside core Check; publication waits
for the exact pinned source's successful Check and eligible coverage. Missing,
failed, superseded and API-error paths cannot publish. Final hosted checks of
that scheduling change, production artifact reuse, cold/warm merge-to-live and
live byte/provenance verification remain acceptance work. The issue stays open
until those measurements meet the agreed budgets; local and PR success alone do
not establish publication latency. Native validation retains its separate timing
warning and coverage requirements.


## Guard-fact repair and test hardening, 2026-10-01

Core repair for [#182](https://github.com/sproates/panackelty/issues/182), following
programme #180's baseline below. The initial focused checker runner passed 160 assertions:
23 fixed fixtures and 48 generated stale/fresh pairs, with all 48 freshly guarded
programs executed by the VM against a hand-calculated result table. All 20 fixed
unsafe inputs were independently accepted by the pre-fix compiler. CLI fixtures
exercise check/compile/run/disasm rejection, no output artifact, and a valid
source/saved-bytecode workflow.

Mutation sensitivity was checked in a temporary copy of the sources and tests;
the production working tree was not changed. Compile and run
`tests/runner/compiler_checker_unit.panack` separately with each of these
intentional defects, preserving all other code:

| Intentional defect | Independent assertion failures |
| --- | ---: |
| Replace `forget_written_fact`'s body with `facts` | 68 |
| Use `incoming_facts` directly instead of `facts_after_expression` at entry to `check_expression_scoped` | 7 |
| Omit the two pre-loop `facts_after_statement` calls, retaining the post-statement call | 4 |

Each mutant compiled successfully and its test run exited 1 with the listed
assertion failures. The unmodified implementation exited 0. These checks measure
sensitivity to specific omissions, not exhaustive proof of soundness.

Independent PR review added two direct regressions for mutation during a while
condition and a for iterable, bringing the checker runner to 162 assertions and
25 fixed fixtures. Both require the loop body to reject the stale subtraction
proof. The mutation counts above describe the initial 160-assertion suite.

`make regenerate-seed` produced identical stage-2/3/4 compiler artifacts with
SHA-256 `9888463f9310890f09c32439f9ca6ff66e6ba485cbdf150f69e7a3916a2af30f`
and identical standard-library artifacts. Full `make check` passed on the local
Darwin arm64 environment: 139s overall, unit 86s, functional 5s, bootstrap 23s,
release smoke 1s and quick start 1s. Overall and unit budgets (120s/15s) warned;
the roadmap retains the validation-cost reminder. Earlier runs found stale
hardcoded fixture-report totals; both independent report expectations were
updated to include the added cases before this successful run.

Paired compiler-only observations, alternating the old seed and fixed seed on
the same updated `src/compiler/main.panack` with no other validation running:

| Compiler | Three wall-clock samples (seconds) | Median |
| --- | --- | ---: |
| Pre-fix seed | 6.353, 6.288, 6.248 | 6.288 |
| Fixed seed | 6.339, 6.177, 6.255 | 6.255 |

The difference is within the sample variation; this limited observation shows
no material checking slowdown on this workload and is not a general performance
guarantee. Reproduce with the baseline seed from core `9b94096`, the fixed seed,
and `panack run SEED check src/compiler/main.panack`. Both check the same source;
do not compare different revisions' input programs.

## Compiler understanding probes, 2026-10-01

Initial evidence for [programme #180](https://github.com/sproates/panackelty/issues/180)
and the [architecture investigation](../docs/internals/ARCHITECTURE.md#compiler-and-runtime-understanding-initial-investigation-2026-10-01).
Baseline: `2952dd27bd8f48eedb09f173a60eab9f023d6aa6`, Darwin arm64, native
`make -j2` build. These are exploratory probes, not feature acceptance or a new
regression suite. No compiler/VM implementation was changed in this investigation.

Build and verify the current compiler independently of its driver seed:

```sh
make -j2
mkdir -p /tmp/panackelty-180-probes
./bin/panack compile src/compiler/main.panack -o /tmp/panackelty-180-probes/current-compiler.bc
shasum -a 256 bootstrap/compiler-v9.bc /tmp/panackelty-180-probes/current-compiler.bc
```

Both SHA-256 values were
`b8df915137e1e33355dd8baaa9219e2a3aa8dac28e0dc9d3442678dbacccc6b9`.
For each program below, run both `./bin/panack check FILE` and
`./bin/panack run /tmp/panackelty-180-probes/current-compiler.bc check FILE`.
For accepted programs, repeat with `run` instead of `check`.
Both compiler paths produced the same outcomes.

For the expression probes use this complete template, substituting the table's
body for `BODY`:

```panackelty
pure debit(balance: Nat): Nat { BODY }
main(): Void { print(debit(5)) }
```

| Case | BODY | Check exit | Execution / evidence |
| --- | --- | ---: | --- |
| Literal | `5 - 2` | 0 | Prints `3` |
| Lower bound | `if balance >= 2 { balance - 2 } else { 0 }` | 0 | Prints `3` |
| No fact | `balance - 2` | 1 | Nat subtraction may underflow |
| False-branch fact | `if balance < 2 { 0 } else { balance - 2 }` | 0 | Prints `3` |
| Conjunction | `if balance >= 2 && balance <= 9 { balance - 2 } else { 0 }` | 1 | Nat subtraction may underflow despite sufficient mathematical condition |
| Weakened fact | `if balance >= 1 { balance - 2 } else { 0 }` | 1 | Nat subtraction may underflow |

For the literal probe, omit the parameter and call `debit()` in `main`; this
matches the exact zero-argument program executed. Rejections emitted the unpositioned text
`error: Nat subtraction may underflow; prove the left side is large enough or use Int`.
Binary AST construction currently lacks the wrapper needed to attribute this
operation, even though positioned calls work.

The relational probe also rejects with that diagnostic:

```panackelty
pure debit(balance: Nat, amount: Nat): Nat {
  if balance >= amount { balance - amount } else { 0 }
}
main(): Void { print(debit(5, 2)) }
```

Two mutation probes expose [#182](https://github.com/sproates/panackelty/issues/182):

```panackelty
main(): Void {
  mut balance: Nat = 5
  if balance >= 2 {
    balance = 0
    print(balance - 2)
  }
}
```

Both `check` paths exit 0 with `ok`; both `run` paths exit 1 with
`error: VM trap: Nat underflow`. Replacing `balance = 0` with
`if true { balance = 0 }` has the same result. These observed acceptances are
known defects, not desired regression expectations. The fix must turn the
unsafe cases into checker rejections while retaining runtime protection.

The accepted lower-bound program's `disasm` includes:

```text
FUNCTION|debit|pure|balance
0|LOAD|balance
1|CONST|Nat:2
2|BINARY|>=
3|JUMP_FALSE|8
4|LOAD|balance
5|CONST|Nat:2
6|BINARY|-
7|JUMP|9
8|CONST|Nat:0
9|RETURN
```

There is no source/proof map in this output or the current `FunctionCode` schema.
It is a useful baseline for #173, not an explanation of the checking decision.

### Cross-module change probes

`debit.panack`:

```panackelty
pure debit(balance: Nat): Nat {
  if balance >= 2 { balance - 2 } else { 0 }
}
pure identity[T](value: T): T { value }
```

`order.panack` in the same directory:

```panackelty
import "debit.panack"
pure settle(balance: Nat): Nat { debit(identity(balance)) }
pure checkout(balance: Nat): Nat { settle(balance) }
pure unrelated(value: Nat): Nat { value + 1 }
main(): Void {
  print(checkout(5))
  print(unrelated(5))
}
```

The current-source compiler runs this program successfully, printing `3` and `6`.
Two independent edits to `debit.panack` (restore the original between them):

- Weaken the guard to `balance >= 1`: check exits 1 at the underflow obligation.
  It does not produce a transitive guarantee-impact report for the callers.
- Remove `pure` from `debit`: check exits 1 at `order.panack:2:34`, reporting
  `pure function cannot call impure function debit`, including a source excerpt.
  The declared pure signature of `settle` is still used at its call sites; the
  result is not a recursively inferred effect report.

These experiments establish useful boundaries for #174/#175. They do not prove
`unrelated` is unaffected, implement predictions or establish a runtime value
history. Those remain explicit prototype work.

### Timing baseline

Wall-clock observations on the existing local Darwin arm64 environment, including
process launch, with no claim of controlled hardware or cross-machine performance:

| Workload | Samples in seconds | Median |
| --- | --- | ---: |
| Fresh-source compiler checking `order.panack` | 0.0321, 0.0325, 0.0320, 0.0325, 0.0336 | 0.0325 |
| Fresh-source compiler checking `examples/euler001_iterative.panack` | 0.0335, 0.0297, 0.0300, 0.0308, 0.0305 | 0.0305 |
| `./bin/panack check src/compiler/main.panack` | 6.073, 6.012, 6.064 | 6.064 |

The small programs are dominated by fixed costs and cannot justify an overhead
budget. Use repeated compiler-as-input and practical-program samples when adding
evidence collection. Proposed budgets and remaining evaluation decisions are
recorded in the architecture investigation. No #180 acceptance box is checked
by these timings.

## Browser ownership and provisioning — 2026-10-01

Core PR #158 and [browser PR #5](https://github.com/sproates/panackelty-browser/pull/5)
move the full suite rather than dropping coverage. The historical core baseline
is [run 36785380904](https://github.com/sproates/panackelty/actions/runs/36785380904),
job 110125464499. The downstream cold/warm samples use the exact same browser
commit `60d5d512fe13392650f9b0893376fda18d1245b5` and Ubuntu 24.04:
[run 36800287161](https://github.com/sproates/panackelty-browser/actions/runs/36800287161),
attempt 1/job 110172851594 and attempt 2/job 110173866101. Both passed all 20
Node tests (including 145 VM corpus cases) and 21 real-browser scenarios.
The first attempt missed both caches; the second restored their exact keys.
Durations below are whole seconds from Actions step timestamps.

| Phase | Previous core workflow | Downstream cold | Downstream warm |
| --- | ---: | ---: | ---: |
| SDK restore | — | 0 | 4 |
| SDK download/verification/extraction | 5 | 4 | 4 |
| npm install | 2 | 2 | 1 |
| Two deterministic builds | 4 | 3 | 4 |
| Native oracle and runtime contracts | 5 | 5 | 5 |
| Engine cache restore | — | 0 | 8 |
| Engine/OS provisioning | 278 | 81 | 40 |
| Complete browser tests | 101 | 98 | 104 |
| Archive packaging | — | 0 | 0 |
| Total browser job | 402 | 213 | 182 |

Warm engine restore plus installation took 48s versus 81s cold; the complete job
was 31s shorter. These are single hosted samples, not a guaranteed speedup. The
old-to-cold difference cannot be attributed to caching: download and runner
conditions varied. SDK caching showed no time saving in this sample (8s including
restore versus 4s cold); its small pinned archive is reverified before extraction.
Missing or checksum-invalid SDK archives are downloaded again. Engine installs
still run on hits; missing executables are installed, and unusable engines fail
the actual tests. No cache contains a test result. Keys include OS/architecture
and the installer or complete package lock; there are no broad restore keys.

The primary structural saving is removal of the duplicate core browser build
and duplicate downstream publisher. Core PRs with only native/example components
no longer provision engines for the independently pinned browser product. The
shared selector regressions cover independent components, mixed/unknown inputs,
renames and missing history; website/shared inputs keep browser integration.
Production Pages still runs the full suite, then deployed-byte/provenance checks.
This is not a claim that skipped tests run faster or that production avoids all
engine setup. Dependency upgrades require downstream compatibility validation.

Final local implementation `make check` passed in **132s** against the 120s
budget. The native full/unit budget backlog remains open; browser separation
does not claim to solve native validation performance. The older observations
below are historical snapshots of their then-current routing.

## Modular validation route — 2026-09-30

The bounded slice of [#106](https://github.com/sproates/panackelty/issues/106)
separates audited process prose from native validation. On the local macOS arm64
host, an isolated archive of baseline `574e41b` received the new selector/runner
and a contributor-instructions prose edit. Each sample ran
`bash scripts/validate_change.sh --run BASE_SHA` under the normal restricted
sandbox, with no prior build directory. Three sequential `/usr/bin/time -p`
samples measured **0.81, 0.81 and 0.80 seconds**. Each printed `route=docs`,
`components=process`, `checks=documents,links,whitespace`, passed local links and
whitespace, and left no `build` directory or `panack-vm` artifact. No compiler,
package download or socket permission was required.

| Representative change | Previous selection | Current selection |
| --- | --- | --- |
| Roadmap prose | Docs | Docs |
| Contribution/roadmap-process/PR-template prose | Full | Docs |
| Compiler, bytecode, VM/TCP, library or examples | Full native validation | Full native and browser integration envelope |
| Playground/package/shared/unknown inputs | Full Check; separate browser path filters | Full Check and both browser consumers via the shared selector |
| Mixed prose/code, executable or symlink documents | Full | Full |

Replaying the complete five-file diff of grooming PR #143 with the new selector
now selects `docs`, including its PR template; the previous selector chose full.
The earlier process-document change had taken 94 seconds with socket access
and failed native contracts under restriction. That is historical context,
not a controlled speedup ratio. The development full check for this slice
passed in **103 seconds**, including unit, functional, bootstrap and packaged
quick-start evidence. Its unit phase still exceeded the 15-second target;
full-validation optimization remains a recorded follow-up, not a claim made by
this change. Final-head validation is recorded in the delivery PR.

`make ci-check` tests independent expected components, conservative integrations,
local/committed parity, staged reversals, untracked changes, failure propagation,
renames/deletions and stable result gates. A fixture executes the actual local
runner and Makefile without compiler sources and with compiler/network commands
forbidden. Browser workflows use the shared selector for PR validation; existing
production Pages publication is separate and can still build after a docs merge.

No per-component code-test savings or incremental-cache benefit was measured.
The [dependency map](README.md#component-dependencies-and-retained-coupling)
records remaining compiler/VM, probe, bootstrap and packaging coupling. Full code
validation keeps all existing checks and now conservatively reaches browser
consumers for shared/unknown changes as well.

## Clean validation comparison — 2026-09-29

Investigation: [issue #104](https://github.com/sproates/panackelty/issues/104).
Two clean checks ran serially on the same Linux x86-64 workspace, with GCC
13.3.0, `CFLAGS=-O2` and `VALIDATION_JOBS=2`. The container exposed nine online
processors with an eight-CPU quota (`cpu.max` = `800000 100000`); no other builds
or validation ran alongside these samples. Baseline `30b584a` predates async;
current `e71449f` is merged PR #103. Each checkout used `make clean` first.

| Inclusive measurement | Before async (s) | Merged async (s) | Bounded overlap (s) |
| --- | ---: | ---: | ---: |
| Complete `make check` | 341 | 362 | 346 |
| Unit phase | 231 | 245 | 224 |
| Functional phase | 2 | 2 | 3 |
| Bootstrap phase | 54 | 60 | 61 |
| Final quick-start phase | 1 | 1 | 1 |
| Harness within unit | 73 | 75 | 80 |
| Native contracts within unit | 105 | 113 | 115 |
| Nested functional runner within native contracts | 48 | 53 | 54 |
| Compiler integration probe within unit | 39 | 43 | 48 |
| Isolated seed-refresh proof within bootstrap | 53 | 60 | 61 |

Every top-level phase passed. The complete check increased by 21s (6.2%);
most of the six-minute cost existed before async. This is one paired sample,
not a statistical estimate or proof that all 21s are caused by async machinery:
PR #103 also adds compiler/runtime tests and changes harness isolation. Earlier
macOS samples around 104s are a different environment and cannot establish a
regression of that size. The merged Linux checks at 358s and 360s corroborate
that the current wait is repeatable on this workspace, not a universal duration.

Rows are whole wall-clock seconds and include nested/overlapping work: do not
add them together. The functional phase reuses the successful complete runner
transcript produced inside native contracts; it is not a two-second standalone
functional suite. Policy, native prerequisites and packaging outside the named
top-level phases account for the remaining check time. Nonzero nested profile
rows deliberately injected by harness controls do not denote a failed check.

The bounded candidate reuses CI's existing harness/compiler overlap in canonical
`unit-impl`. With two workers each branch gets one worker; runtime follows only
after both succeed. With one worker execution stays serial. No tests, bootstrap
proofs, sanitizers or budgets are removed or relaxed. The existing isolation
checks protect the shared VM from harness relinks. A real-recipe regression
checks suite multiplicity, worker allocation, overlap, ordering and each failure
at one, two and three workers.

The candidate (merged async plus this PR's scheduling and regression changes)
passed a clean full check in 346s, 16s (4.4%) below the merged baseline. Unit time fell from 245s to 224s
(8.6%). All 1,390 reported PASS observations matched after normalising temporary
cleanup paths; the new recipe failure controls also passed. This is one clean
candidate sample, not a guaranteed saving. Concurrent compiler/harness work
increased some individual probe durations; total improvement is modest. The
bootstrap sample of 61s also exceeded its 60s warning budget, alongside the
existing full-check and unit warnings. No budget was widened. Subsequent edits
to this result report and roadmap are informational and use `make docs`.

Independent module builds are a follow-up candidate raised during review of
these results. Native C objects already rebuild separately and focused compiler,
bytecode and VM targets exist. Panackelty source modules, however, are loaded and
combined into one program before checking/emission; source organisation is not
separate compilation. First measure the payoff from dependency-scoped probe
cache keys and cached frontend work. Separately compiled module artifacts would
then need explicit interface/signature rules, dependency invalidation, linking,
type/effect preservation and deterministic bootstrap evidence. Neither approach
is implemented or authorised by this timing investigation.

Reproduce each revision in a separate Git checkout/worktree, serially, using an
absolute report directory outside either build tree:

```sh
make clean
export CFLAGS=-O2 VALIDATION_JOBS=2
export VALIDATION_PROFILE_FILE=/absolute/report-dir/variant-profile.tsv
export VALIDATION_TIMINGS_FILE=/absolute/report-dir/variant-budgets.tsv
export VALIDATION_PROFILE_RUN=variant-clean
sh tests/profile_command.sh variant/check make check
```

Use distinct empty report files for each variant. Preserve the host/toolchain,
revision, exit status and phase rows, and compare measurements with matching
parent labels. The 120s clean and 15s focused targets remain open; deeper
compiler/nested-runner or isolated seed-refresh optimisation needs its own
bounded investigation rather than weakening those proofs.

## Async source-to-VM slice — 2026-09-29

Baseline: `30b584a`, preserved before implementation. Candidate: issue #102's
v9 compiler/VM with direct and indirect await and typed fake-read completions.
Both VMs use the same C compiler and `-O2`; measurements ran serially without
other validation jobs. One warm-up per variant preceded five alternating runtime
pairs and three alternating compiler pairs. These are local samples, not a
throughput or wall-clock responsiveness guarantee.

| Workload | Baseline median ms | Candidate median ms | Change |
| --- | ---: | ---: | ---: |
| calls | 155.406 | 163.327 | 5.10% |
| iteration | 109.534 | 106.031 | -3.20% |
| compiler | 17887.878 | 19064.506 | 6.58% |


Runtime sources are `tests/fixtures/execution/calls.panack` (Fibonacci 24,
expected stdout 46368) and `iteration.panack` (100,000 indirect calls, stdout
100000). Each compiler emitted its own supported-format artifact from the same
source; their execution semantics are unchanged. Time `VM run ARTIFACT` with a
monotonic clock around each child process and check stdout on every sample.
The compiler workload compiles the baseline checkout's complete compiler source
with each seed, keeping source and library inputs identical. Run with that
checkout as cwd and its absolute src/stdlib as PANACKELTY_STDLIB_PATH:
`VM run SEED compile src/compiler/main.panack -o OUTPUT`.

All three medians remain below the 10% investigation threshold. Extra effect
checks and metadata add work; these samples do not establish a significant
speedup for the small negative iteration difference. Validation's existing
15-second unit budget remains a separate non-blocking concern.

Raw measured milliseconds (warm-ups excluded):

```text
calls baseline: 173.992, 149.093, 155.406, 147.782, 161.293
calls candidate: 165.552, 156.086, 169.487, 163.327, 152.702
iteration baseline: 95.747, 95.601, 114.303, 128.285, 109.534
iteration candidate: 97.790, 106.031, 128.923, 104.847, 124.247
compiler baseline: 17928.145, 17887.878, 17859.829
compiler candidate: 19064.506, 19126.477, 19019.967
```

Correctness evidence is in the compiler effect contracts, public CLI async case,
fixed v9 malformed vectors, native async call matrix/completion tests and typed
allocation-failure sweeps. Real OS I/O, resource scopes and producer quiescence
remain outside this evidence. Full validation and hosted platform/sanitizer gates
remain required before merge; local command outcomes are reported in the PR.
The local full sanitizer invocation is blocked by LeakSanitizer failing to read
`/proc`. A supplemental ASan/UBSan VM run with `detect_leaks=0` passed 176 of
177 contracts; the native-module command exceeded its 20-second harness limit.
Running that instrumented module executable directly passed, including the new
async lifecycle tests. This is partial local evidence, not a substitute for the
unmodified hosted sanitizer gates.


This report measures validation performance for the self-hosted toolchain.
No assertions, validation stages or timing budgets are removed or relaxed.
See [the reproduction procedure](README.md#detailed-validation-profiling).

## Task/lifecycle feasibility — 2026-09-29

Baseline: merged resumable-execution PR #94 (`d6988b6`). This change adds an
internal fake-host session; ordinary CLI execution still uses the same synchronous
dispatcher, source syntax and bytecode v8. It is a lifecycle correctness experiment,
not a throughput or OS-I/O benchmark. Environment: macOS arm64, Apple Clang,
default `-O2`; sanitizer builds use `-O1 -g` with AddressSanitizer/UBSan.

The independent contracts cover nested scope joins, retained results, failure and
sibling cancellation, cancellation around wait/enqueue/delivery/join transitions,
virtual deadline inheritance, CPU-task fairness, bounded queues with retry, stale
operation generations, wrong-session ids and destruction while pending. A nested
bytecode call and an indirect builtin call both suspend while retaining frames.
Three verified corpus programs replay through queued acknowledgements and retain
the original independently expected stdout. The VM probe now has 177 assertions.

Allocation sweeps cover session/task creation, repeated completion, host failure,
queued cancellation and pending destruction, asserting balanced live allocations
and input references. The complete native fault suite reports 1,844 injected
allocation failures; this total includes existing VM/numeric/host contracts, not
1,844 new scheduler cases. Native unit, full sanitizer VM/oracle/runner suites and
final instrumented module contracts passed locally. Compiler and stdlib bootstrap
identity, ordinary source/bytecode functional behavior and packaged quick-start
remain part of canonical validation.

A clean development `make check` sample completed in 103s (unit 69s), below the
120s full-check budget but above the unit target of 15s. This sample preceded the
last focused admission/nested-call test refinements; final canonical validation is
required after those edits and recorded in the PR. The unit warning remains in
[the non-blocking backlog](../ROADMAP.md#rm-123).
No earlier Linux measurement is directly comparable to this macOS sample.

Reproduce with `make clean && make check`, `make native-fault` and
`make native-sanitize`. `make native-unit` runs the direct lifecycle contracts;
`make native-vm-contracts` additionally runs the three queued-host corpus replays.

Limits: task slots/results remain reserved until session destruction; task and
ancestor scans are intentionally simple, with no production-scale performance
claim. Budgets bound bytecode dispatch only. The fixed service returns a typed
Void acknowledgement or static error and has no external producer. Real sockets,
producer quiescence, thread handoff, reusable task slots, arbitrary resources,
async finalisers and public syntax/ABI remain separate work. No successor stage
is authorised by these results. See the
[precise lifecycle contract](../src/vm/README.md#internal-task-lifecycle-experiment).

## Resumable VM feasibility — 2026-09-29

Baseline: `a66ef9a89c21eb39f1ed2268a068d6c87a6d6656` (merged design PR #92).
Candidate: this PR's owned-frame dispatcher and internal execution API, with
unchanged bytecode v8 and synchronous CLI. Measurements preceded PR review.
Environment: Linux x86-64, GCC 13.3.0, default `-O2`, shared development host.
These are small feasibility workloads, not a claim about all applications.

Each CLI workload received one warm-up per binary, then five baseline/candidate
pairs, alternating which binary ran first. An external monotonic subprocess
timer included launch, decoding, verification and execution. No other project
benchmark/build ran concurrently. Every sample checked successful exit, exact
stdout and empty stderr. Fixed bytecode files were shared between binaries.

| CLI workload | Baseline median ms (range) | Candidate median ms (range) | Change |
| --- | ---: | ---: | ---: |
| Recursive Fibonacci(24) | 88.930 (85.454–89.354) | 88.716 (86.675–90.399) | -0.24% |
| 100,000 indirect calls in a range loop | 61.783 (58.906–65.692) | 62.859 (57.151–65.337) | +1.74% |
| Compile the compiler using the v8 seed | 11902.091 (11811.118–12286.262) | 11961.911 (11804.149–12217.326) | +0.50% |

All three CLI medians are below the predeclared 10% investigation threshold;
the small differences do not establish a speedup or a statistically significant
regression. The same unit-test executable also ran the two runtime workloads
through its fake immediate host, with one warm-up and five samples per budget.
These budget samples were collected sequentially after the paired CLI trials.

| Workload | Budget 1 median ms | Budget 1,000 median ms | Budget 1 versus 1,000 |
| --- | ---: | ---: | ---: |
| Recursive Fibonacci(24) | 99.357 | 96.254 | +3.22% |
| 100,000 indirect calls in a range loop | 68.579 | 64.371 | +6.54% |

Budget 1 is about 11–12% slower than the baseline CLI. This crosses the
investigation threshold, but is not an isolated measurement of yield overhead:
the driver uses a different executable and captures printing in memory. Within
that same driver, returning after every instruction is 3–7% slower than after
1,000 instructions. Each return repeats the caller/advance/status checks; this
stress mode deliberately maximizes those transitions. Use larger budgets for
throughput experiments. No wall-clock responsiveness guarantee follows from an
instruction count: a pure builtin or trusted host callback may take arbitrarily
long. Pending I/O and scheduling remain future work.

### Reproduction and raw observations

Build baseline and candidate with the same `CC`/`CFLAGS` in separate checkouts.
Run `make native native-module-build` in the candidate. Compile the two sources
under `tests/fixtures/execution/` once using the preserved baseline VM:
`panack-vm run bootstrap/compiler-v8.bc compile SOURCE -o ARTIFACT`.
Set `PANACKELTY_STDLIB_PATH` to the absolute `src/stdlib` directory for compiler
commands. Time each binary's `run ARTIFACT` command in alternating pairs as
above; expected output is `46368` for calls and `100000` for iteration, each with
a final newline. The compiler workload is
`panack-vm run bootstrap/compiler-v8.bc compile src/compiler/main.panack -o OUTPUT`.
For budget trials use `build/vm/test_modules resume ARTIFACT 1` and then `1000`.
An external monotonic timer or `/usr/bin/time -p` suffices; the latter reports
coarser precision. The timing harness is not a project runtime/build dependency.

All recorded samples below are milliseconds, in observation order within each
series. They include slower samples; no outliers were removed.

| Workload | Mode | Five samples (ms) |
| --- | --- | --- |
| calls | before | 89.120 / 86.964 / 85.454 / 89.354 / 88.930 |
| calls | after | 90.399 / 89.132 / 88.716 / 86.675 / 87.553 |
| calls | budget1 | 98.179 / 99.357 / 104.798 / 99.055 / 103.443 |
| calls | budget1000 | 94.807 / 96.254 / 94.638 / 101.261 / 98.411 |
| iteration | before | 60.500 / 58.906 / 65.692 / 63.264 / 61.783 |
| iteration | after | 57.151 / 63.581 / 62.859 / 65.337 / 59.350 |
| iteration | budget1 | 65.871 / 69.522 / 68.579 / 66.937 / 73.256 |
| iteration | budget1000 | 62.555 / 64.371 / 64.772 / 67.353 / 62.624 |
| compiler | before | 11902.091 / 11892.323 / 11811.118 / 12286.262 / 12212.327 |
| compiler | after | 11804.149 / 11877.342 / 12131.195 / 12217.326 / 11961.911 |

Correctness evidence includes forced yields through direct/indirect calls and
array/bytes/range iteration, independent interleaved sessions, frame growth,
suspended destruction, sticky terminal states, fake-host re-entry rejection,
exit interception, unsupported-service traps, and allocation-failure cleanup.
The public CLI fixture also exercises 20,000 recursive calls. Allocation-failure
sweeps check 1,776 failures across the native suite.

Canonical `make check` passed in 150s (unit 105s, functional 1s, bootstrap 37s),
including release smoke and quick-start validation. Native prerequisites were
prepared immediately after `make clean`; their build time is outside that
150s. Existing full/unit budget warnings remain tracked in the roadmap.
Two earlier full attempts stopped with launch failures because the generated
`test_modules` executable had mode 0644; a clean rebuild produced mode 0755,
passed its direct contracts and passed the complete suite without source changes
or assertion overrides. The permission change's cause was not established;
local syscall tracing is also blocked by ptrace restrictions.

Local GCC LeakSanitizer cannot inspect `/proc/.../task` in this environment and
terminates with its ptrace limitation; Clang is not installed locally. This is
not a sanitizer pass. The existing unmodified hosted sanitizer, coverage and
cross-platform gates must pass before merging.

## Focused VM check investigation — 2026-09-28

Measured revision: `8e13d54` (merged PR #76). This investigation changes no
validation behavior or budget. It identifies persistent collection copying in
the compiler workload as the first optimisation candidate; it does not claim
that a focused check already meets 15 seconds.

### Repeated local measurements

Environment: macOS 26.5 arm64, Apple Clang 21.0.0, default `-O2`, two validation
workers. Commands ran sequentially with no other project benchmark running.
Native prerequisites were built once after `make clean` (2.52s). The initial
check had no probe/compiler cache. Subsequent unchanged checks kept that cache.
Each edited run appended a different comment to
`tests/runner/host_runtime_unit.panack`, then ran the complete check. Original
source bytes were restored afterwards. This measures a test-source edit, not a
native C edit or a compiler semantics change.

| Scenario | Full `make check-vm` elapsed seconds | Result |
| --- | ---: | --- |
| Native prepared, initially empty probe cache | 36.156 | passed |
| Unchanged rerun 1 | 26.219 | passed |
| Unchanged rerun 2 | 26.137 | passed |
| Unchanged rerun 3 | 26.325 | passed |
| Test-source edit 1 | 35.588 | passed |
| Test-source edit 2 | 37.051 | passed |
| Test-source edit 3 | 36.338 | passed |

The unchanged median is **26.219s**; the edited median is **36.338s**.
All seven runs preserve the same 275 visible PASS observations, including
multiplicity after normalizing temporary workspace names. The nested runner
also checks its complete expected 273-test report internally. Every run warns
about the unchanged 15-second focused-check budget.

Totals above use an external monotonic subprocess timer around `make check-vm`,
including prerequisite checks. Existing profile rows use whole wall-clock
seconds; these inclusive observations overlap and must not be added together.

| Profile label | Cached runs (seconds) | Edited runs (seconds) |
| --- | --- | --- |
| Native contracts, including bootstrap preparation | 24 / 23 / 24 | 32 / 33 / 32 |
| Native oracle, within native contracts | 22 / 22 / 23 | 23 / 23 / 22 |
| Nested functional runner, within native oracle | 17 / 17 / 17 | 17 / 18 / 18 |
| Stage-2 compiler preparation, within native contracts | 0 / 0 / 0 | 7 / 8 / 8 |

The probe fingerprint includes all Panackelty source files. Even this comment
edit invalidates the compiler probe cache; the 7–8-second compiler rebuild
explains most of the edited-run penalty. Narrowing that fingerprint would need
proof of complete dependencies and is not part of this measurement change.

### Compiler work versus runner overhead

Separate unprofiled component runs kept the prepared stage-2 compiler available
through `PANACK_TEST_COMPILER`. Each compiler-source command checked the exact
expected usage output; each compiled runner execution passed all 273 tests.

| Component | Elapsed seconds, three runs | Median user / system CPU seconds |
| --- | --- | --- |
| `./bin/panack run src/compiler/main.panack` | 7.627 / 7.621 / 7.651 | 7.471 / 0.142 |
| Compile `tests/runner/main.panack` | 0.305 / 0.314 / 0.317 | 0.297 / 0.008 |
| Execute that runner bytecode | 17.139 / 16.950 / 17.580 | 13.373 / 1.288 |

CPU figures include reaped child processes. They separate user execution and
system work, but do not isolate fork/exec overhead from other system calls or
attribute the entire elapsed-minus-CPU difference to process management.
Compiler-source execution is already a fixture inside the runner, so those
rows cannot be summed. Caching the runner's own compilation would save only
about 0.31 seconds in this experiment. Skipping the compiler-source fixture
would remove a required public-CLI observation and is not an optimisation.

A separate three-second macOS `sample` capture, starting approximately 0.2s
into native execution of the compiler-source command, collected 2,541 samples.
Its largest exclusive stack leaves were `release` (595), `value_sequence`
(591), and the platform `strcmp` implementation (462). The first two comprise
46.7% of this short sample. It is an early execution window, not a whole-program
allocation count or a promise of a 46.7% speedup.

Source inspection explains a plausible avoidable cost: array `append` allocates
and copies a temporary pointer array, `value_sequence` allocates another array
and retains every element, and replacement later releases the previous array.
Repeated growth therefore performs linear work per append. The next PR should
first investigate reducing that copying while preserving persistent value
semantics, aliases, iteration, failure handling and bytecode compatibility.
Name lookup is a secondary candidate; the sample alone does not identify every
`strcmp` caller or justify changing dispatch yet.

### Hosted platform cross-check

The existing [focused profiling workflow](https://github.com/sproates/panackelty/actions/runs/36395124883)
passed on both platforms at the same revision. These are one initial/cached
pair per platform, not repeated medians. The workflow measures compiler and
bytecode checks before VM checks, so its cache state differs from the isolated
local initial run. Do not compare absolute times across different hardware.

| Hosted platform | Initial VM check | Cached VM check | Cached nested runner |
| --- | ---: | ---: | ---: |
| Ubuntu 22.04 x86-64 | 61s | 45s | 30s |
| macOS 14 arm64 | 64s | 52s | 30s |

The run's `focused-profile-*` artifacts contain the raw TSV observations,
budget records, source revision, compiler version and runner image identity.
Both confirm that the nested runner dominates. A single scheduling change
cannot credibly promise a 15-second check when that block alone takes 30s.

### Reproduction and next PR acceptance

Use an otherwise idle checkout at the measured revision. Unset inherited
`PANACK_CHECK_RUNNER_REPORT`, `PANACK_TEST_RUNNER_REPORT`, and
`PANACK_TEST_CAPTURE_RUNNER_REPORT`. Set `VALIDATION_JOBS=2` and an absolute
`VALIDATION_PROFILE_FILE` outside `build/`, then:

1. Run `make clean` and `make native native-module-build native-fault-build`.
2. Time `make check-vm` once as initial and three times unchanged, setting a
   distinct `VALIDATION_PROFILE_RUN` for each. An external monotonic timer or
   `/usr/bin/time -p` includes the complete command; the built-in phase timer
   begins after the native prerequisites.
3. Back up `tests/runner/host_runtime_unit.panack`. Before each of three further
   runs, append a distinct comment to the original bytes. Restore the backup
   even if a check fails. Retain every timing and failure rather than retrying
   away slower observations.
4. Time `./bin/panack run src/compiler/main.panack` separately. Compile
   `tests/runner/main.panack` to a temporary `.bc` path, then time its execution
   with `PANACK_TEST_COMPILER` set to the absolute prepared stage-2 compiler.
   Keep report-reuse variables unset and check status, stderr and expected output.
5. For a CPU sample on macOS, start `./panack-vm run bootstrap/compiler-v8.bc run
   src/compiler/main.panack` with an absolute `PANACKELTY_STDLIB_PATH`, then use
   `sample <that-process-id> 3 1 -file <temporary-report>`. Keep this separate
   from benchmark trials; sampling changes execution cost.
6. Run `make clean` and confirm source restoration and a clean working tree.

The optimisation PR must preserve every existing assertion, add aliasing and
allocation-failure regressions for changed ownership paths, and pass full
`make check`, sanitizers, coverage and both platform gates. Repeat unchanged
and edited-source measurements against this baseline, retaining standalone
compiler execution and all oracle compilation/verification/execution. Report
remaining distance from 15 seconds rather than relaxing the target or claiming
that the local result applies to hosted runners. Full-pipeline timing must also
be checked for a regression.

## Pipeline critical-path improvements — 2026-09-28

The final implementation at `8934654` partitions sanitizer work
into VM contracts, ordinary oracle programs and the nested functional runner.
Compiler jobs run the harness alongside compiler probes, with a three-worker
budget (one plus two); long compiler probes start first. Runtime validation
uses two workers to overlap the native corpus with independent host/bytecode
probes. Native conformance runs complete programs through two isolated workers,
keeping each program's source/compile/bytecode assertions together. Bootstrap
overlaps the ordinary fixed-point check with the isolated seed-refresh proof,
retaining separate stages, hashes and comparisons. The macOS matrix retains
five jobs, avoiding an extra runner queue.
Distribution builds own their temporary executable and verify that the shared
VM inode and bytes remain unchanged, keeping compiler commands safe during
overlap. Every partition uses fresh native builds; no persistent cache or transferred
test result is used. The complete standalone commands retain all proofs.

The baseline sample comprises runs [36253029490](https://github.com/sproates/panackelty/actions/runs/36253029490),
[36252658731](https://github.com/sproates/panackelty/actions/runs/36252658731) and
[36252221963 attempt 2](https://github.com/sproates/panackelty/actions/runs/36252221963/attempts/2).
Their median required-check completion was **2m28s**, with a range of
2m27s–2m31s; median summed job duration was
19m45s. The table contains every attempt of the final source revision,
including any timing misses. All runs use the full PR merge-ref route against
`main`, with both packaging platforms, sanitizers, coverage and stable gates.

| Cold full run | All required checks complete | Summed job duration | Result |
| --- | ---: | ---: | --- |
| [Attempt 1](https://github.com/sproates/panackelty/actions/runs/36390450065/attempts/1) | 2m03s | 16m40s | passed |
| [Attempt 2](https://github.com/sproates/panackelty/actions/runs/36390450065/attempts/2) | 1m42s | 16m16s | passed |
| [Attempt 3](https://github.com/sproates/panackelty/actions/runs/36390450065/attempts/3) | 1m43s | 16m30s | passed |
| [Attempt 4](https://github.com/sproates/panackelty/actions/runs/36390450065/attempts/4) | 1m44s | 16m36s | passed |
| [Attempt 5](https://github.com/sproates/panackelty/actions/runs/36390450065/attempts/5) | 1m42s | 16m14s | passed |

Median completion is **1m43s**, a **30.4% reduction**. The
slowest run is 2m03s;
4/5 runs finished below two minutes.
Median summed job duration is **16m30s**, a 16.5% reduction.
These are elapsed runner durations, not CPU consumption or billing estimates;
platform multipliers and rounding are excluded.

Elapsed time runs from each attempt's `run_started_at` to the last job's
`completed_at`, including classification, runner queue/setup, uploads and final
required-result gates. Initial attempts start at workflow creation; reruns use
their new attempt start. Workflow `updated_at` can include later bookkeeping and
is not the endpoint. Hosted runner availability can still cause slower outliers;
the target is an observed operating result, not a guarantee of queue latency.

All 1,296 baseline PASS observations on each Linux validation path and 1,294 on
macOS remain, including multiplicity. Three additional harness observations cover
sanitizer partition equivalence, suite concurrency/failure propagation and
shared-executable isolation. Temporary workspace names are normalized before
comparing PASS observations; labels and multiplicity remain unchanged. The
sanitizer VM and coverage paths retain all 174 native PASS observations. The
oracle partition controls compare every selected compile, verify and execute
operation against the standalone sequence and inject each failure category.
The suite scheduler's FIFO controls verify overlap, bounded worker allocation,
serial behavior, invalid input rejection and failures in either branch.

The 2m03s outlier was held up by the Linux runtime packaging job: it started
52 seconds after the attempt began and then ran for 63 seconds, with the final
gate completing at 123 seconds. Four runs finished below two minutes. Keep
queue latency visible; this sample establishes a median, not an every-run cap.

The final native coverage summary is byte-for-byte identical to the baseline:
86.91% lines, 80.09% branches and 100% functions. Both platforms retain all
46 source conformance observations and 92 compile/bytecode observations,
including multiplicity. Negative fixtures, CLI contracts, archive checks and
both bootstrap proofs pass; no source, bytecode or instrumentation path was
substituted with a saved result.

The final clean local `make check` passed in 117 seconds (unit 77s,
functional 1s, bootstrap 24s, quick start 1s, with native setup included
in the total). The functional phase still verifies its session-local captured
runner report; the complete runner executes in the native corpus. Complete
native conformance, a fresh standalone bootstrap proof and the complete
standalone sanitizer sequence also passed during implementation. The unit-phase
warning remains; this work does not claim the separate focused-VM 15-second
target has been met.

### Earlier measurements and the shared-executable correction

An earlier [five-run sample](https://github.com/sproates/panackelty/actions/runs/36386916198)
before the conformance/bootstrap overlap took 112, 126, 129, 126 and 120 seconds
(median 126). Those misses motivated the remaining scheduling changes.
The next [sample at `88493f2`](https://github.com/sproates/panackelty/actions/runs/36388078564)
took 143, 105, 115, 103 and 113 seconds (median 113); its 143-second outlier
included a macOS compiler runner starting 32 seconds later than its peers.

The subsequent [documentation-head run](https://github.com/sproates/panackelty/actions/runs/36389380876)
failed five Linux compiler integration assertions. Distribution tests rebuilt
the root VM while compiler commands used it, making that overlap unsafe.
Distribution builds now use a copied executable in their temporary checkout;
a regression checks the shared VM inode and bytes remain unchanged. Reinstating
the root archive build makes that regression fail. Compiler integration failures
now include the actual exit status, signal and streams. The final five-run table
above measures the corrected source revision and replaces those earlier
samples as the merge evidence.

## Concurrent CI suites — 2026-09-26

The baseline main run `36249712860` at `9f0da42` completed in 408 seconds
(6m48s), including startup and result gates. Its summed job durations were
1,145 seconds (19m05s of runner time, before billing multipliers/rounding).
The Linux/macOS package commands took 377/345 seconds: their complete checks
took 202/189 seconds, followed by package validation taking 175/155 seconds.
That second pass repeated bootstrap for 46/38 seconds. Full Ubuntu validation
also sequenced project checks (194s), sanitizers (117s) and coverage (58s,
plus 10s tool installation).

CI now partitions shared canonical targets into compiler/harness,
runtime/functional and bootstrap suites. Both packaging platforms add
source and bytecode conformance suites, and Ubuntu runs sanitizers and coverage
independently. Bytecode conformance also builds and checks the archive.
Each suite starts in a fresh checkout; no persistent cache or transferred test
result is required. Bootstrap and seed-refresh independence remain intact.
Only the successful runner observation within runtime/functional is shared.
The standalone full commands and their warning budgets remain available.

The initial partitioned hosted runs passed in 166s and 185s, with 1,148s and
1,214s summed runner time. The second run exceeded the three-minute target
because macOS conformance took 157s. Source and bytecode conformance now run
in separate jobs, retaining both complete executions without sharing reports.

The final code at `71bf486` passed two complete cold runs, including both
platforms, sanitizers, coverage and stable gates. No Actions cache was restored.
Elapsed time includes classification, runner startup/queue delays and result
gates; summed job duration counts parallel runner time separately.

| Run | Elapsed | Summed runner time | macOS portion |
| --- | ---: | ---: | ---: |
| [Baseline](https://github.com/sproates/panackelty/actions/runs/36249712860) | 6m48s | 19m05s | 5m53s |
| [Final, attempt 1](https://github.com/sproates/panackelty/actions/runs/36252221963/attempts/1) | 2m20s | 20m41s | 7m10s |
| [Final, attempt 2](https://github.com/sproates/panackelty/actions/runs/36252221963/attempts/2) | 2m28s | 19m45s | 6m23s |

This is a 64–66% elapsed reduction with 3–8% more raw runner time on these
observations. Raw durations exclude billing rounding and platform multipliers;
they are not a billing estimate. Conformance jobs took 61–78s. Sanitizers took
100–127s and are the main remaining execution bottleneck; one Linux bootstrap
job also experienced 36s more startup delay than its peers in attempt 1.
At that point the two-minute stretch goal remained open; the September 28
measurements above supersede that pipeline baseline.

Both Linux paths preserve all 1,296 baseline `PASS` observations and macOS
preserves all 1,294, including multiplicity and normalizing temporary paths.
The complete hosted native coverage summary is byte-identical to the baseline:
86.91% lines, 80.09% branches and 100% functions. Dispatch/failure controls and
source/bytecode partition equivalence tests also pass.

The final clean local macOS `make check` passed in 131 seconds; an earlier
complete isolated conformance/archive run took 76 seconds. Serial local
validation still exceeds its 120-second budget. Native conformance now records
each source, compile and bytecode step to expose its remaining cost.

## Reuse and bounded workers — 2026-09-26

Same local arm64 host, macOS 26.5, Apple Clang 21.0.0, default `-O2`.
The before revision is `8cd16e2`; after measurements include this change. No
other builds ran concurrently with the timed checks. These are local wall-clock
observations, not a cross-platform speed claim. The two-worker setting remains
the default; four workers provided only a small further improvement.

| Check | Before | After | Budget |
| --- | ---: | ---: | ---: |
| Clean `make check`, two workers after | 176s | 127s | 120s |
| Clean `make check`, four workers after | 176s | 123s | 120s |
| Cached `make check-compiler` | 56s | 15s | 15s |
| Cached `make check-bytecode` | 11s | 2s | 15s |
| Cached `make check-vm` | 37s | 28s | 15s |

Focused measurements run compiler, bytecode and VM checks in that order after
the complete check, with no source edits between them. Before measurements
reuse native outputs; after measurements also reuse compiled probes. Earlier
after runs measured 14/2/27 seconds, so the compiler target has little headroom.

The two-worker clean run reduced time by about 28%. Unit time changed from
106s to 83s; functional time from 27s to 1s; bootstrap remained 31s. These phase
figures reflect work sharing: the oracle smoke executes the real full runner
once, then the functional phase checks that successful observation through its
source and bytecode smoke modes. Compiler stage 2 is also prepared before the
oracle corpus and shared. No test result survives the check session.

Compiled probes reuse bytecode only when all source/toolchain inputs match;
every invocation executes the tests. Invalidating a key causes recompilation,
so cached timings are not a promise that arbitrary source edits finish equally
quickly. The shell harness reuses its compiled runner across failure scenarios,
and the native oracle compiles its bounded command supervisor once per run.
Independent probes use a bounded worker pool with deterministic output.

All 1,276 baseline `PASS` observations remain (normalizing temporary workspace
names), with 18 additional regression observations. Native LLVM coverage was
run separately on both revisions: the entire per-file summary is identical,
including 86.97% line, 80.29% branch and 100% function coverage.
AddressSanitizer/UndefinedBehaviorSanitizer validation also passed. Coverage builds
retain separate selected-VM compilation and execution; no corpus was removed.

Remaining work: the clean total and full-unit warning budgets are still
exceeded. The standalone VM target must execute its own complete oracle runner;
its source compilation and subprocess work remain a priority. The independent
seed-refresh staging proof remains intact. Cross-platform initial and cached
profiles are collected by the profiling workflow; assess hosted results
separately from these local observations.

## Earlier profiling baseline: measurement boundaries

The base revision is `9975186` (alpha.9), plus this profiling change. Clean
checks include native compilation, unit and functional suites, fixed-point
bootstrap, seed refresh and quick-start gates. Warm checks start with ordinary
native prerequisites built. Package validation is recorded separately from the
clean check, and full CI duration also includes setup, sanitizers and coverage.
Parent observations are inclusive and cannot be added to their children.

The failure-injection seed-refresh check and native staging proof test different
contracts. Their separate labels are not evidence that either can be removed.
Source-probe measurements include compilation and execution; a slow probe needs
further measurement before attributing its cost solely to compilation.

## Local clean baseline — 2026-09-26

Linux x86-64 workspace, Ubuntu GCC 13.3.0, default `-O2`, serial `make check`
after `make clean`. The run passed all unit, functional, bootstrap and packaged
quick-start checks. This is one instrumented observation, not a speed claim or
a comparison with different CI hardware. The earlier 239-second baseline is
historical context. Whole-second values include profiling overhead.

| Phase | Seconds | Budget | Result |
| --- | ---: | ---: | --- |
| Complete check | 240 | 120 | Passed; timing warning |
| Unit phase | 146 | 15 | Passed; timing warning |
| Functional phase (including stage-2 build) | 37 | 75 | Passed |
| Bootstrap (including native seed refresh) | 52 | 60 | Passed |

The remaining approximately five seconds include native prerequisites, policy
checks and packaging/quick-start overhead. Rounding and nesting prevent exact
attribution by adding individual observations.

| Observation | Seconds | Included in |
| --- | ---: | --- |
| Native oracle contracts | 44 | Unit phase |
| Native seed-refresh staging proof | 38 | Bootstrap |
| Compiler integration probe | 26 | Unit phase |
| Functional fixture runner | 24 | Functional phase |
| Development harness | 22 | Unit phase |
| Harness fixture-runner contracts | 14 | Development harness |
| Compiler contracts probe | 14 | Unit phase |
| Bytecode probe | 13 | Unit phase |
| Stage-2 compiler build | 13 | Functional phase |
| Stage-3 compiler build | 13 | Bootstrap |

## Local warm component baselines

Same workspace and flags, immediately after the clean run, in compiler,
bytecode, VM order. All three targets passed; all exceeded the 15-second target.
These top-level measurements include Make prerequisite checks. Native outputs
were already built; source probes still compile their inputs as usual.

| Target | Seconds |
| --- | ---: |
| `make check-compiler` | 83 |
| `make check-bytecode` | 16 |
| `make check-vm` | 50 |

## Final instrumentation verification

The final full `make check` also passed with existing build outputs. Its finer
oracle observations measured **36 seconds in
`tests/functional/cases/runner_smoke/main.panack`**, within a 43-second oracle
suite. That program launches the full functional runner when no captured report
is supplied. This is evidence for investigating repeated runner work, not
permission to remove the corpus or its instrumented execution.

## Follow-up investigations

1. Break down native oracle compilation and bounded subprocess calls. Additional
   `oracle/compile/...`, `oracle/run/...` and `oracle/command/...` labels support this investigation;
   they were added after the initial clean observation above. Evaluate reuse of
   the command supervisor and compatible compiled fixtures, retaining every
   byte-exact observation and instrumented run.
2. Separate compilation from execution inside the compiler integration/contracts
   and bytecode probes before choosing caching or algorithm changes. Their
   current rows include both.
3. Inspect repeated compiler work in the 38-second native seed-refresh proof.
   Preserve its isolated staging, hashes, fixed-point comparisons, failure
   controls and publication guarantees; ordinary bootstrap artifacts cannot
   simply substitute for these checks.
4. Investigate fixture-runner subprocess and compilation costs in both the
   harness and functional suite, retaining independent failure-injection cases.

The warm compiler/bytecode/VM baseline workflow and the Check packaging matrix
provide independent Linux/macOS evidence. Their artifacts identify each run;
focused profiles include source and runner/compiler metadata. Hosted results
must be assessed separately from this local observation. Timing budget warnings
remain active until the optimization work demonstrates the existing targets.

Rows with nonzero status can be expected failure-injection commands nested in a
successful harness group; use the outer check result to determine suite success.
Do not interpret every negative-control observation as a CI failure.

## Persistent array append experiment — 2026-09-28

The implementation reduces repeated array copying using at most two views of
one backing store. A prefix and one extension retain separate visible lengths;
branches, possible ownership cycles and exhausted inspection budgets copy.
The [value model](../src/vm/VALUE_MODEL.md#persistent-array-append-storage)
defines allocation, bounded ownership inspection and prompt suffix reclamation.
No assertion, standalone validation stage, bytecode contract or timing budget
is removed or relaxed.

The comparison uses the same macOS 26.5 arm64 development environment, Apple
Clang 21.0.0, `-O2`, and two workers as the focused baseline at merged `8e13d54`.
Native prerequisites are prepared before the initial check; unchanged trials
reuse valid artifacts. Each edited trial appends a distinct comment to the
original host-runtime probe, then runs the complete check. Source bytes are
restored after the experiment. Totals include the whole Make invocation and
were measured by an external monotonic subprocess timer. Runs are sequential;
these are local observations, not cross-platform speed guarantees.

| Scenario | Before (seconds) | After (seconds) |
| --- | --- | --- |
| Initial, empty probe cache | 36.156 | 33.904 |
| Unchanged run 1 | 26.219 | 25.598 |
| Unchanged run 2 | 26.137 | 25.613 |
| Unchanged run 3 | 26.325 | 25.595 |
| Test-source edit 1 | 35.588 | 33.529 |
| Test-source edit 2 | 37.051 | 32.993 |
| Test-source edit 3 | 36.338 | 32.043 |

The cached median changes from **26.219s to 25.598s** (2.4% lower); the edited
median changes from **36.338s to 32.993s** (9.2% lower). All seven after runs
pass and retain the same visible PASS observations. The cached improvement is
small and should not be presented as a large general VM speedup. **The 15-second
focused target remains unmet.** Compiler execution and the complete nested
functional runner still need further measured work.

A controlled append workload isolates the changed operation: compile a program
that appends integers `0..20000` into an initially empty array, then prints its
length and final element. Run the same bytecode on old and new `-O2` VMs,
alternating version order across three trials. Both produce exactly `20000`
and `19999`, with empty stderr and success status.

| Append-only bytecode execution | Trial 1 | Trial 2 | Trial 3 | Median |
| --- | ---: | ---: | ---: | ---: |
| Before | 0.3667s | 0.3468s | 0.3473s | 0.3473s |
| After | 0.0076s | 0.0077s | 0.0072s | 0.0076s |

This approximately 46x result applies to repeated unbranched append, not the
entire compiler or validation pipeline. Shared snapshots and large child graphs
can deliberately take the copying path. The optimisation trades spare buffer
capacity and a bounded ownership inspection for reduced repeated allocation
and retention work; it does not promise constant-time append for every value.

Validation before publication:

- Clean `make check` passes in 107s (unit 72s, functional 1s, bootstrap 19s).
  All 1,297 baseline PASS observations remain, including multiplicity after
  normalizing temporary paths. The unit-phase warning remains recorded.
- Complete standalone AddressSanitizer/UndefinedBehaviorSanitizer validation
  passes, including the original 174 native observations and full oracle corpus.
- Native regressions compare 256 deterministic branching updates with independent
  copied arrays, retain snapshots in different release orders, check both
  prefix/extension lifetimes and prompt hidden-child reclamation, reject direct
  and indirect storage cycles (including a hidden suffix), exercise growth,
  bounded inspection and overflow, and sweep every append allocation failure.
- The public collections fixture covers aliases, nested arrays/records and append
  during iteration in both source and bytecode modes. Its existing assertions
  remain and the persistent-append check is added to its expected output.

The initial conservative experiment allowed sharing only for sequence-free
children and measured a 24.551s cached median. The final version admits small
independent nested collections through bounded ownership inspection and measured
25.598s. These experiments ran at different times, so the difference is not an
isolated estimate of inspection overhead. The final measurements above are the
reported result; the faster preliminary sample is not substituted for them.

### Hosted validation of the append implementation

The [focused profiling workflow](https://github.com/sproates/panackelty/actions/runs/36398315858)
passes on Linux and macOS at implementation `1a545b4`. Compared with the
[baseline workflow](https://github.com/sproates/panackelty/actions/runs/36395124883):

| Platform | Initial VM check before / after | Cached VM check before / after |
| --- | --- | --- |
| Ubuntu 22.04 x86-64 | 61s / 55s | 45s / 41s |
| macOS 14 arm64 | 64s / 41s | 52s / 31s |

These are single initial/cached pairs on hosted runners, not repeated medians
or isolated hardware comparisons. They support the direction of the local
result but do not establish those percentages as repeatable speedups. Both
hosted focused targets still exceed 15 seconds.

Full hosted validation preserves every baseline PASS observation on both Linux
paths and macOS. Native coverage changes from 86.91% to 87.43% of lines and
80.09% to 80.65% of branches, with 100% function coverage retained. The changed
`value.c` has 95.98% line and 92.04% branch coverage. The ownership tests check
retains per distinct backing store and verify every visible retained version;
they no longer assume every snapshot must own a separate buffer.

The first full CI run passed in 153s while the additional profiling workflow
was active. Its macOS runtime job started at 79s, versus 20–21s for the other
macOS package jobs. That observation is retained here; it is not the comparison
for an otherwise idle pipeline. The following cold runs occur after profiling
finished, with the same full validation and platform gates.

| Cold full pipeline run | Required gates complete | Summed runner duration | Result |
| --- | ---: | ---: | --- |
| [Attempt 2](https://github.com/sproates/panackelty/actions/runs/36398315862/attempts/2) | 1m48s | 16m16s | passed |
| [Attempt 3](https://github.com/sproates/panackelty/actions/runs/36398315862/attempts/3) | 1m44s | 15m07s | passed |

Both observations retain full pipeline completion below two minutes. This pair
is a regression check, not a replacement five-run median or a guarantee about
hosted queue latency. Timing uses attempt start through the last completed job,
including classification, setup, uploads and aggregate gates, as in the earlier
pipeline report. Summed job durations are not CPU use or billing estimates.


## Pipeline scheduling and coverage setup — 2026-09-28

The follow-up starts from merged `d24b8f2`. GitHub job timestamps distinguish
three quantities: time from a dependency completing to a dependent job starting,
step execution, and time from the last step completing to the job completing.
The first includes scheduling/dispatch overhead and is not a direct measurement
of runner queue time. The last is completion/reporting overhead, not test work.
Overlapping jobs must not have these quantities added to obtain wall time.

The earlier five-run sample at `8934654` remains 123/102/103/104/102 seconds.
Its 123-second attempt had a Linux runtime job starting 39 seconds after the
classifier completed. During the append profiling workflow, a macOS runtime job
started 67 seconds after classification and the full run took 153 seconds.
That overlap is evidence of contention, not proof of a specific account limit.
The later idle attempts took 108 and 104 seconds.

The [post-merge main run](https://github.com/sproates/panackelty/actions/runs/36416131575)
took 125 seconds. Its package result step finished at 11:32:38 UTC, but the Linux
package job completed at 11:33:17 UTC: a 39-second completion tail. Its latest
heavy job started only nine seconds after classification. Treating this miss as
slow tests or changing test parallelism would not address the observed delay.
Required checks must still finish successfully before a merge.

The same run spent ten seconds installing the unversioned `clang`, `llvm` and
`llvm-runtime` metapackages. Its Ubuntu 24.04 image already contained LLVM 18;
coverage compilation and reporting used that toolchain after installation.
The follow-up pins the existing validation image to Ubuntu 24.04 and directly
uses `/usr/bin/clang-18`, `/usr/bin/llvm-cov-18` and `/usr/bin/llvm-profdata-18`.
All three version commands must succeed before coverage. There is no fallback
installation, cache restoration, reduced corpus or changed result gate.
The [runner image manifest](https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2404-Readme.md)
documents the preinstalled compiler family; the hosted runs verify the actual
binaries and retain the coverage summary for comparison.

Five sequential cold full runs measure candidate `c681014` without deliberately
overlapping profiling workflows. Every attempt, including a timing miss, belongs
in the sample. This change removes avoidable package-network setup; it cannot
guarantee a bound on hosted scheduling or completion reporting.

Local clean `make check` passes in 104 seconds (unit 70s, functional 0s at the
whole-second timer resolution, bootstrap 18s). The unit warning remains visible;
this change does not address the separate 15-second focused-check target.
The first hosted coverage summary is byte-for-byte identical to the main
baseline: 87.43% lines, 80.65% branches and 100% functions. The workflow contract
checks retain the complete native coverage command, pin the image/tool family,
and reject a return to package installation in this validation job.

All five [cold attempts](https://github.com/sproates/panackelty/actions/runs/36418279295)
passed every required check on the same candidate commit:

| Attempt | Full completion | Summed job time | Coverage job | Latest heavy-job start after classification | Final gate completion tail |
| --- | ---: | ---: | ---: | ---: | ---: |
| [1](https://github.com/sproates/panackelty/actions/runs/36418279295/attempts/1) | 88s | 934s | 66s | 9s | 3s |
| [2](https://github.com/sproates/panackelty/actions/runs/36418279295/attempts/2) | 106s | 880s | 44s | 10s | 2s |
| [3](https://github.com/sproates/panackelty/actions/runs/36418279295/attempts/3) | 107s | 916s | 43s | 9s | 3s |
| [4](https://github.com/sproates/panackelty/actions/runs/36418279295/attempts/4) | 103s | 955s | 65s | 10s | 2s |
| [5](https://github.com/sproates/panackelty/actions/runs/36418279295/attempts/5) | 97s | 885s | 73s | 9s | 2s |

Full completion is attempt start to the last job completion, including setup,
uploads and required result gates. Every attempt used fresh hosted runners;
there is no Actions cache or transferred build artifact. Summed job time is
neither CPU time nor a billing estimate. Timing uses the same API timestamps as
the earlier samples; `created_at` is not reused as the start of later attempts.

The median is **103 seconds**, with all five below 120 seconds and a worst
observation of 107 seconds. The median matches the earlier five-run sample;
there is no demonstrated median pipeline speedup. The absence of a slow tail in
five runs does not prove that queueing or reporting tails are fixed. The observed
benefit is removal of a roughly ten-second package installation/network step;
version verification took 0/1/0/1/1 seconds. Coverage execution itself varied
from 36 to 64 seconds, so its entire time difference cannot be attributed to
setup removal. macOS packaging determined completion in attempts 2–4.

The first attempt reports Clang, llvm-cov and llvm-profdata **18.1.3**. All 174
coverage-corpus PASS observations match the main baseline, as does the complete
coverage summary. Canonical validation, all sanitizer partitions, both package
platforms and all three stable required gates remain enabled. Future timing
misses must still be recorded; do not increase job count or serialize independent
PRs solely on the basis of these small samples.

## Archived roadmap performance history — 2026-09-28

The following preserves earlier roadmap observations, milestones and proposed
follow-ups. It is historical evidence across different revisions/environments,
not the active priority order or a claim that all present budgets are met.
See `ROADMAP.md` for current priorities and the condensed timing baseline.


**Non-blocking backlog:** CI now has a 103-second median and the latest clean
local check takes 107 seconds. Defer further focused-check optimisation while
publishing public coverage reports, then progressing the REPL. Keep the
15-second focused target, existing timing warnings and measured misses visible;
revisit optimisation when feedback delays become disruptive.
The public-coverage publication checkout passed a clean local `make check` in
145 seconds (unit 99s, functional 1s, bootstrap 37s) on September 28. This
environment still exceeds the clean and unit budgets; retain those warnings
as backlog evidence, not a blocker for publishing existing coverage.
Strong coverage remains more important than speed;
do not drop assertions, failure cases, sanitizer checks or platform gates,
move required coverage out of canonical validation, or widen timing budgets.

The current pipeline optimisation separates the sanitizer corpus into VM,
oracle, and nested-runner jobs, overlaps harness/compiler validation in one
three-worker job, schedules long compiler probes first, and overlaps independent
runtime probes. Native conformance runs independent programs through two
isolated workers; ordinary fixed-point and isolated seed-refresh proofs overlap
without sharing their stages. The macOS matrix retains five jobs to avoid runner queueing.
Five cold full runs now have a 103-second median, down from 148 seconds,
including classification, queue/setup and required result gates. Four finished
below two minutes; the 123-second outlier included a Linux runtime job
starting 52 seconds into the run. Median summed runner time fell 16.5%, with every baseline test
observation retained and an identical native coverage summary. See
[the complete profiling evidence](VALIDATION_PROFILE.md).

- [x] Bring the median full cold pipeline below two minutes with all validation
      and platform gates retained; record all five runs, including the outlier
- [ ] Investigate hosted-runner queue tails before treating 120 seconds as an
      upper bound: one of five runs still took 123 seconds. Keep that timing
      miss visible rather than presenting only the four faster runs.
      The follow-up also separates job completion delays from queue and step
      time, and removes redundant LLVM metapackage installation from coverage.
      Five follow-up cold runs pass in 88/106/107/103/97 seconds (103s median),
      with identical native coverage. This sample does not establish a hard
      upper bound on hosted-runner scheduling or completion delays. See
      [the reliability follow-up](#pipeline-scheduling-and-coverage-setup--2026-09-28).

The focused VM investigation at merged PR #76 records a 26.219-second local
cached median and 36.338-second median after a test-source edit. Hosted cached
checks took 45s on Linux and 52s on macOS in one profile pair per platform.
The nested functional runner dominates, and a short compiler CPU sample points
to collection copying and release work. Prioritize persistent array append
allocation/copying while preserving aliases and failure behavior; keep the
broad probe fingerprint intact until dependency completeness can be proved.
See [the focused investigation](#focused-vm-check-investigation--2026-09-28)
for all trials, measurement limits and the optimisation PR acceptance criteria.

- [x] Refresh the focused VM baseline with repeated unchanged and source-edit
      runs, component CPU measurements and a hosted platform cross-check
- [ ] Reduce measured collection-copying costs in compiler execution; preserve
      persistent values and add ownership/failure regressions before claiming
      a focused-check improvement

The historical CI baseline from PR #64 is 275 seconds for `make check`:
169 seconds for units, 42 for functional tests and 59 for bootstrap. Use fresh
measurements of the current toolchain to guide validation improvements.

The initial isolated local check passed in 239 seconds: units took
146 seconds, functional tests 37 seconds and bootstrap 50 seconds. This is a
local baseline, not a comparison with CI hardware. Later work records a clean
117-second local check; the full-unit warning and focused-VM timing follow-up
remain open. Preserve every assertion when investigating the remaining cost.

- [x] Profile clean and incremental validation on Linux and macOS, separating
      native builds, probe compilation, subprocess overhead and bootstrap stages
- [x] Make CI validation proportional to the change. Roadmap and other purely
      informational documentation edits should run lightweight document/link
      checks without rebuilding the compiler or running the full test,
      packaging, sanitizer and coverage suites. Classify changes conservatively:
      documents used as executable fixtures or packaged inputs (including the
      README quick start), specification changes, mixed code/document changes,
      and validation/workflow changes must retain the relevant behavioral and
      release gates; unknown impact must fall back to full validation
- [x] Keep a stable required CI result for both lightweight and full validation,
      so documentation-only PRs can merge promptly without bypassing protection
      or waiting for checks that do not apply. Test change classification,
      including additions, deletions, renames and mixed changes, and document
      which gates each class requires; retain full release validation
- [x] Reuse compiled probes using complete source/toolchain content keys, verify
      cached artifact digests, share one successful runner observation within
      each canonical check, and run independent probes with bounded workers
      while preserving assertions and instrumented corpus execution
- [x] Partition CI across compiler/harness, runtime/functional, bootstrap and
      native conformance jobs on both packaging platforms; run sanitizers and
      coverage independently, retaining stable aggregate gates and every proof
- [x] Demonstrate full cold CI below three minutes across repeated hosted runs,
      tracking queue/setup overhead and total runner time as well as elapsed
      duration: final runs took 2m20s and 2m28s versus 6m48s, with 3–8% more
      raw runner time. Later September 28 work reaches a 103-second median
      with lower runner time; the recorded queue-delay outlier remains a follow-up
- [ ] Reduce the remaining standalone VM-runner and compiler-build costs. The
      September 2026 macOS comparison reduced clean checks from 176s to 127s
      with two workers (123s with four), still above the 120s target. The full
      unit phase also retains its warning. Prioritize the measured remaining
      work without weakening standalone targets or isolated bootstrap proofs;
      see `tests/VALIDATION_PROFILE.md` for warm timings and coverage comparison
- [ ] Demonstrate clean `make check` within 120 seconds and focused incremental
      checks within 15 seconds on the reference environments; retain visible
      per-phase timing, warnings and CI reports to catch future regressions

Informational-only changes now use lightweight documentation/local-file-link
checks through an explicit conservative allowlist. Existing named check results
remain present and fail if routing or documentation checking fails. Full code,
packaging, sanitizer, coverage and release gates remain for relevant changes.
See [change-aware CI](README.md#change-aware-ci) for the exact boundary.

Detailed opt-in profiling now separates native builds, harness groups, source
probes and bootstrap stages. Both packaging platforms retain clean suite
profiles, while a separate targeted workflow records focused warm checks.
See [the profiling report](VALIDATION_PROFILE.md) for evidence and the
next measured investigations. This instrumentation does not claim a speed fix.

**README positioning routing — 2026-10-08.** The README refresh merged from
`main` in PR #339 changed only introductory positioning and feature copy, but
the path-only package rule selected full validation: the clean check took 199s
against the 120s target. The root README now marks its positioning-copy section
before the first executable example. Change selection compares the entire
remaining README byte-for-byte; only a change confined to that marked section
uses document, local-link and whitespace checks. The local selector checks the
base, index and worktree snapshots, and historical unmarked bases use the fixed
first-example heading as a migration boundary. Quick-start, examples, release
instructions, packaged content, unmatched or duplicate markers, and mixed
changes stay on full validation. The canonical checks and hosted
package/platform gates are unchanged for those routes.

The persistent-array append optimisation reduces the measured local cached VM
median from 26.219s to 25.598s and the test-source-edit median from 36.338s to
32.993s. A clean full check passes in 107s. The focused 15-second target remains
open; these measurements do not establish a hosted-runner target. See
[the append experiment](#persistent-array-append-experiment--2026-09-28)
for every trial, the ownership tradeoff and the unchanged validation corpus.

Prioritize unit and bootstrap costs during this follow-up.
The native harness preserves process bounds, archive/installation checks and
runner fault injection; profile repeated compilation without dropping evidence.
The initial isolated native harness passed in 33 seconds against its 15-second
warning budget.
The seed-refresh gate adds isolated compiler stages to the bootstrap phase;
profile that cost separately and preserve its digest, fixed-point and failure
evidence when reducing repeated compilation. Keep the existing phase and total
budgets and record refresh-migration timings in its PR. The
new native oracle target retains the full program corpus under sanitizers and
coverage; profile its compilation work and reuse verified artifacts without
removing observations. The 15-second unit and 120-second clean-check budgets
remain unchanged. The first oracle-retirement check passed in 129 seconds
(unit 94, functional 26, bootstrap 7); unit and total warnings remain. Record
final ordinary and instrumented measurements in the migration PR.

The resolver migration exposed the compiler fixture's 20-second subprocess
limit on this environment: unchanged compiler source execution succeeded in
21.8 seconds when measured separately, while the first full run failed its
source and compile commands. These two compiler-building commands now use the
existing compiler-driver build allowance of 90 seconds; ordinary fixture
commands and phase warning budgets are unchanged. The failed run took 183
seconds overall (unit 171). Profile compiler self-compilation as part of the
prioritized timing work; increasing a command allowance is not a speed fix.

The September 2026 clean local check after the lexer unit migration took 125
seconds (120-second budget); its unit phase took 71 seconds (15-second budget).
Profile the native unit harness and build/bootstrap on this
environment while retaining all compiler unit assertions. CI timings remain
the reference for the cross-platform validation budget.
The host milestone adds process and filesystem boundary cases without
changing the 15/120-second budgets. Profile native oracle runs and
byte-exact host process assertions if the warning persists; keep all failure
cases and sanitizer coverage.
The VM milestone adds portable execution/loader and native-wrapper probes.
Its local focused `make check-vm` passed in 48 seconds against the 15-second
budget in the historical measurement, which included the then-active
differential tests. Keep process-launch and fixture-decoding costs in the same prioritized
unit-budget investigation; the 120/15-second targets are unchanged.
The bytecode milestone adds two portable codec/native command probes; a local
focused check took 19 seconds against its 15-second warning budget. Profile
fixture decoding, redundant process launches and native oracle work
without dropping malformed inputs or changing the timing budgets.

The unit timer now includes all seven Panackelty compiler probes as well as
the native unit tests. Keep their compilation and execution cost visible
when profiling the existing unit-budget warning. The final compiler migration
adds a direct driver build, source/bytecode commands and snapshot checks; profile
these separately from the native oracle before increasing allowances.

Current environment follow-up: the September 2026 testing-library branch
reported a 21-second unit phase against its 15-second warning threshold, also
observed on the unmodified checkout in this environment. With the expanded
fixture runner, clean checks observed 32–36 seconds for units and 79–84 seconds
overall. Profile the unit phase here and address its dominant cost without
reducing coverage; the earlier full check remained within its 120-second budget.
The compiler `source.path` fixture raised one clean check to 177 seconds (unit
97 seconds, functional 63 seconds). The cleanup failure unit test now selects
one fixture, reducing the next clean unit phase to 68 seconds. Next, reuse the
compiler result across the remaining integration checks
without dropping the source, bytecode, or path containment assertions.
The example migration adds twenty source and bytecode checks to each full runner
invocation. Profile that added work as part of the same prioritized timing fix.
The failure migration adds forty-one check and compile diagnostic pairs plus
artifact assertions; measure the full runner and remove redundant invocations
without weakening the new negative coverage.
The final functional migration's first clean run took 251 seconds (unit 147,
functional 86), with warnings at all three budgets. Its checkout-with-spaces
unit regression redundantly reran the complete functional suite; that test now
checks the stage-two compiler path and byte-identical output directly. Continue
profiling the remaining sequential runner work and reuse verified artifacts
to recover the 15/75/120-second budgets without removing assertions.
The functional runner took 24.6 seconds and each smoke invocation repeated its
full work (23.8 seconds for source). The functional recipe now captures one
successful report and checks it byte-for-byte from the smoke source and saved
bytecode; a focused run fell from about 73 to 25 seconds. Keep the standalone
smoke path and the remaining unit/full-check timing follow-up.

Validation speed is an internal nonfunctional requirement because slow feedback
discourages frequent checking and compounds the cost of every implementation
change. On the reference CI or development environment, a clean `make check`
should finish within 120 seconds and a focused incremental check with an already
built native toolchain should finish within 15 seconds. Exceeding a budget must
produce a visible warning and a tracked follow-up rather than silently becoming
the new baseline. Coverage must not be weakened to meet either budget.

The suite reports stable per-phase and total wall-clock timings. A September
2026 clean run after adding source locations completed its unit phase in 13
seconds, functional phase in 80 seconds, and complete `make check` in 132
seconds. The functional and complete phases therefore exceed their 75- and
120-second budgets; the warnings remain visible until the regression is
removed.
A September 2026 macOS checkout baseline after fixing paths containing spaces
passed 227 unit tests and 17 functional tests, but reported 322 seconds overall:
12 seconds for unit tests, 71 for the functional phase, and 238 for bootstrap.
Rebuilding stage 3 immediately afterwards took 37.31 seconds elapsed,
36.55 seconds of user CPU time, and 0.60 seconds of system CPU time. The
238-second result was not reproduced; the validation timer measures wall-clock
time and can include host interruptions.

Component-focused compiler, bytecode, and VM checks retain representative
public-CLI coverage. CI publishes and archives each timing row.

- [x] Add stable wall-clock timing for the complete suite and its unit,
      functional, and bootstrap phases
- [x] Emit a warning when a clean `make check` exceeds 120 seconds or a focused
      incremental check exceeds 15 seconds
- [x] Define fast, component-focused incremental targets that preserve the
      relevant internal and end-to-end evidence for a change
- [x] Run the fixed-point bootstrap proof exactly once per complete validation
- [x] Compile the self-hosted compiler once per validation and safely reuse its
      checked artifact across compatible functional cases
- [x] Remove redundant semantic compilation while retaining representative
      coverage of every public CLI workflow and failure behavior
- [x] Record timing trends in CI so regressions are visible before they compound
- [x] Reach both budgets without skipping, weakening, or relocating required
      coverage outside the canonical validation workflow
- [x] Restore the functional phase below its 75-second budget by running each
      program's source and compiled forms in one balanced worker task,
      parallelizing independent invalid cases, and reusing the already-verified
      stage-2 artifact for the compiler program's compiled execution
- [x] Recover the clean validation budgets after file-aware token and expression
      positions increased self-hosted compiler build time, without reducing
      fixed-point, functional, or diagnostic coverage; use repeated elapsed and
      CPU measurements to distinguish compiler cost from host interruptions

- [x] Recover the remaining Linux CI budgets after optimisation: the full
      check fell from 134 to 38 seconds (budget 120), unit tests from 29 to 10
      seconds (budget 15), and package bootstrap from 75 to 19 seconds (budget
      60), retaining all coverage and cross-platform bootstrap evidence.

### CI feedback improvements

The Check workflow runs once per pull-request update, with pushes limited to
`main`, and cancels superseded runs for the same PR. CI partitions the canonical
check into shared suites without repeating focused developer checks.
Both required platform packaging checks and their complete validation gates remain.

The native VM now defaults to `-O2` with standard overridable build flags. A
macOS compiler benchmark took 38.77 seconds without optimisation and 13.16
seconds with `-O2`; the generated compiler artifacts were byte-identical. An
optimised clean `make check` passed 229 unit tests and 17 functional tests in
54 seconds, compared with the preceding 140-second local baseline. Full
validation still includes the stage-2/stage-3 fixed-point proof. Cross-platform
CI timings remain the measure of PR feedback speed; compiler-only benchmarks
must not be presented as full-workflow savings.

### Linux validation follow-up

A unit-test profile found repeated compilation of self-hosted probes. The lexer,
resolver, checker, purity, emitter, driver, and codec tests now compile each
parameterised probe once per class and run every input in a fresh VM. Local unit
validation fell from 13.50 seconds to 6.65 seconds, with all prior assertions
retained and new regression coverage included.

The native VM now records string code-point counts and ASCII metadata once,
avoiding repeated scans for length and ASCII offsets. A paired compiler build
measured 12.79 seconds before and 5.85 seconds after, producing byte-identical
compiler artifacts. Hosted CI passed all three required jobs: tests in 43
seconds, Linux packaging in 49 seconds, and macOS packaging in 63 seconds.
The complete workflow finished in 73 seconds. Linux phase timings were 10
seconds for units, 18 for functional validation, 9 for the remaining bootstrap
phase, and 38 for the complete check; separate package bootstrap took 19
seconds. Every measured phase met its budget, with no platform checks or
fixed-point evidence skipped.

## Browser-playground feasibility — 2026-09-30

Issue [#110](https://github.com/sproates/panackelty/issues/110), native baseline
`a35e4e11da9412a7ede03d0c12e826d9428cb2ff`. See the
[architecture and reproduction record](../docs/internals/ARCHITECTURE.md#browser-playground-feasibility--2026-09-30)
for the pinned toolchain, adapter and exact build flags.
This is an isolated research profile; the repository's build/test targets,
compiler seed, VM sources and fixed fixtures are unchanged.

### Execution evidence

Linux x86_64, Node 24.19.0, Emscripten 6.0.10, `-O2`, 256 MiB maximum linear
memory per instance and 2 MiB C stack. Node runs the actual generated Wasm;
the worker harness substitutes local-file reads for browser fetch/importScripts.

- Of 145 existing fixed bytecode cases, **131 match native exit status, stdout
  and stderr exactly**. Fourteen forged host-operand cases still exit 1 with
  empty stdout, but deliberately report unavailable host capability instead of
  the native path/duration/UTF-8/process operand diagnostic. Both groups of
  seven cases are preserved individually in the experiment's evidence file;
  original fixtures and their expected results were not changed.
- The unchanged v9 compiler seed compiles new source on the Wasm VM. One
  exact-arithmetic program produces byte-for-byte identical output bytecode to
  the native CLI compiler. This is one cross-target compiler sample, not a
  full Wasm bootstrap fixed-point proof.
- Actual worker tests pass for greeting output, rational/decimal/large-natural
  exactness, a logical stdlib import, a typed source diagnostic, unsupported
  host rejection, output overflow, overlong source and empty output.
- An infinite program is terminated after reaching execution; a fresh worker
  subsequently compiles and runs a greeting. The final local sample took
  7.19 ms to terminate after the request, excluding the prior 50 ms test delay.
  This is Node worker evidence, not an iPhone cancellation measurement.
- Memory growth beyond 256 MiB throws `RangeError`; a version-8 header mutation
  is rejected with status 1 and the unsupported-bytecode-version diagnostic.
  No total-browser-memory, allocation-exhaustion or full async-host proof is
  claimed.
- DOM-stub tests pass for start, duplicate-start prevention, stop, stale-response
  rejection, literal text output, the 15-second timeout, worker-load errors,
  source bounds and example selection. JavaScript syntax checks pass. Actual
  rendering, browser asset loading and browser-specific timer behavior remain
  unverified because browser automation was unavailable.

The initial output-limit design threw from the output callback. A real infinite
printing test timed out because that did not reliably abort the C runtime. The
corrected protocol posts one terminal response and has the owner terminate the
worker; the repeated overflow test passes. The first stdlib test also exposed
late environment initialization; setting its path in `preRun` fixes the test.
These are experiment findings, not native-toolchain regressions.

### Size and latency observations

| Asset | Uncompressed bytes | Local gzip level 9 bytes |
| --- | ---: | ---: |
| VM WebAssembly | 70,743 | 29,870 |
| Generated JavaScript runtime | 63,041 | 17,876 |
| Existing compiler seed | 261,561 | 50,149 |
| Standard-library source JSON | 12,420 | 3,533 |
| Initial page, scripts, styles and all runtime assets | 418,513 | 106,064 |

Totals exclude optional license/source downloads. Gzip sizes are measurements
of local files, **not** a verified CDN transfer policy or cold-download timing.
The native audit's executable size is not a like-for-like packaging comparison.

Final local worker sample, milliseconds; each case has a fresh worker and VM
instances, but the OS caches local files and no HTTP request occurs:

| Program | Compilation | Execution | Total worker request |
| --- | ---: | ---: | ---: |
| Greeting | 29.85 | 0.43 | 76.12 |
| Exact arithmetic | 31.21 | 0.74 | 57.77 |
| Standard-library suffix helper | 73.48 | 0.63 | 94.94 |
| Type error | 26.17 | Not executed | 40.13 |

These are individual feasibility samples, not medians, speedup comparisons or
browser latency promises. Phone performance, cold network loading, background
cancellation, peak total memory and cross-browser compatibility still need
measurement before public-site integration. The existing native validation
performance backlog and 120s/15s budgets remain unchanged by this experiment.

## Implicit core methods: 2026-09-30

Local macOS/Apple silicon comparison against the previous v9 seed at main
73e0e8f, using the same native VM and pinned WASI SDK 34.0 build. Seven warm
samples per variant followed one warm-up, alternating old/new order. Programs
print a greeting or test the same literal suffix; the older suffix source
imports stdlib/text, the new source calls `.ends_with()`. These are small local
compilation measurements, not end-to-end browser/network or phone timings.

| Workload | Old native median | New native median | Old WASI median | New WASI median |
| --- | ---: | ---: | ---: | ---: |
| hello | 4.67 ms | 21.67 ms | 2.05 ms | 15.00 ms |
| suffix | 15.60 ms | 24.66 ms | 9.02 ms | 14.50 ms |

Implicit loading parses and checks the source-defined core even for tiny
programs. The measured regression is roughly 17 ms native / 13 ms WASI for the
greeting, and 9 ms / 5 ms for suffix matching. This is an explicit latency cost,
not a speed improvement. Emitting only reachable core algorithms keeps greeting
bytecode unchanged at 46 bytes and reduces suffix bytecode from 886 to 350 bytes.
If larger programs or slower devices make the fixed core cost material, assess
cached/prevalidated core frontend work in the existing incremental-build backlog;
do not skip checking user code or silently expand implicit library loading.

| Asset | Old bytes | New bytes | Old gzip-9 bytes | New gzip-9 bytes |
| --- | ---: | ---: | ---: | ---: |
| compiler | 261561 | 265217 | 50078 | 50902 |
| stdlib_json | 12420 | 11349 | 3551 | 3358 |

VM/Wasm sources and the bytecode format are unchanged. Gzip values are local
compression measurements, not verified CDN transfer sizes. Browser runtime
contracts pass 13/13; real Chromium, Firefox and WebKit tests pass 18/18,
including import-free construction, chained methods and wrong-receiver errors.
The full functional runner passes 297 assertions. These results precede the
final clean canonical check; its result is recorded in the PR validation summary.


## U1 source-mapping experiment, 2026-10-02

Reproduce with `make source-mapping-experiment`. Measured on macOS arm64 with
Node 26.0.0, native release build and the existing v9 seed, based on `c6eadb0`.
Hosted experiment tooling pins Node 24. The final bounded suite reports 111
assertions. All five fixture artifacts are byte-identical to public CLI output.
The sidecar binds all six source files in the fixture corpus, including files
not loaded by a particular entry. Tiny-program size ratios are not representative
of real projects.

| Case | Executable bytes | Sidecar bytes | Embedded candidate total bytes |
| --- | ---: | ---: | ---: |
| local | 101 | 990 | 1099 |
| imported | 119 | 1002 | 1129 |
| generic | 161 | 1002 | 1171 |
| nested | 132 | 993 | 1133 |
| conditional | 143 | 1003 | 1154 |

Five warm samples in milliseconds, rounded to three decimal places:

| Operation | Raw samples | Median |
| --- | --- | ---: |
| compile_plain | 31.258, 28.940, 28.881, 28.612, 28.736 | 28.881 |
| compile_mapped | 31.788, 32.527, 29.888, 30.916, 29.424 | 30.916 |
| run_bulk | 2.678, 2.536, 2.550, 2.723, 2.501 | 2.550 |
| run_observed | 2.413, 2.334, 2.111, 2.247, 2.263 | 2.263 |
| serialize | 0.290, 0.333, 0.252, 0.269, 0.351 | 0.290 |
| lookup | 0.432, 0.379, 0.262, 0.332, 0.353 | 0.353 |

The compile median difference is +2.035ms; metadata serialisation and lookup are
separate costs. Runtime compares the same executable's bulk and single-step
modes over 1,000 successful calls and a final trap. The observed median difference
is -0.287ms, below startup/noise at this scale; it does not show an optimisation
or establish a production tracing budget. Probe build, disassembly and the whole
validation command are outside these samples. Production compiler/VM sources
and emitted executable bytes do not change. No production overhead is introduced.

The appended candidate is rejected by v9; a versioned embedded consumer was not
implemented. Optional sidecars are the recommended U2 direction. Source-span
retention, exact dependency closure, producer trust and larger realistic-program
budgets remain production work. The malicious recomputed-digest counterexample
is retained as evidence that integrity alone cannot authenticate attribution.
Independent review requested corruption protection, comparable timing and
variable-PC/nested-index regressions; those changes are included in this run.


## U2 frontend source spans, 2026-10-02

The first U2 slice retains complete expression spans and replaces the U1 range
recovery workaround. Reproduce frontend tests with `make check-compiler`, the
bounded attribution experiment with `make source-mapping-experiment`, and full
unit/functional/bootstrap validation with `make check`.

The focused compiler check passed in 47s against a 15s target; the existing #106
validation-cost reminder remains active. After the seed refresh, full validation exposed 15 old failure transcripts
(46 command assertions) with changed locations. Their rejection and error text
were preserved while precise locations/excerpts were updated. No tests were
removed or relaxed. The new span
runner has 33 literal range expectations; six public CLI integration assertions
check local and imported compound diagnostic locations. The 111 experiment
assertions pass with direct retained spans. Independent read-only review found
no actionable issue after ten extra range probes, five accepted byte-identical
programs and stale-guard/purity rejection probes.

`make regenerate-seed` verified fresh stage-2/3/4 compiler and standard-library
fixed points before updating the v9 seed and digest. The compiler digest is
`ad72e9e53f7431cc0acaadedc0dc6c8a230b6e01a09f387821fe27376b251d22`;
the conformance artifact digest is
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
The bytecode format and language syntax are unchanged.

Three warm, alternating baseline/candidate compile samples on macOS arm64, using
the `de26483` seed and refreshed seed with the same native VM and source files:

| Input | Baseline seconds | Candidate seconds | Executable bytes |
| --- | --- | --- | ---: |
| `src/compiler/main.panack` | 7.093, 7.045, 7.110 | 7.426, 7.195, 7.282 | 272798 |
| `tests/functional/cases/callables/main.panack` | 0.034, 0.033, 0.034 | 0.036, 0.035, 0.036 | 800 |

Every paired artifact was byte-identical. Each sample runs `./bin/panack run SEED
compile INPUT -o OUTPUT` in a fresh process with stdout redirected. The compiler
input is the candidate compiler source in both cases. Its median rose by 0.189s
(about 2.7%); the tiny callable case differs by 2ms and includes process startup.
These observations do not establish a general overhead budget, memory cost or
realistic-program acceptance. Further U2 metadata collection must measure its
additional cost separately. Production instruction attribution remains unfinished.

## U2 instruction-source emission, 2026-10-02

The optional emitter path retains sparse original ranges at actual function-local
instruction indices. Ordinary emission disables entries; serialization and v9
instructions are unchanged. Tests distinguish direct expression operations,
lowered machinery and unavailable origins without borrowing nearby mappings.

Acceptance evidence:

- `make check` passed in 158s with native host operations available: unit 100s,
  functional 4s, bootstrap 25s, quick start 1s. All 36 new mapping assertions and
  the complete public-CLI nested lowering fixture pass. The 120s full/15s focused
  budgets remain exceeded and the #106 reminder is retained in ROADMAP.md.
- The initial sandboxed check failed native module/host-fault groups; both passed
  unchanged with host permissions available. No coverage was skipped or weakened.
- `make source-mapping-experiment` passed 121 assertions against real VM traps,
  including inner indexes, initializers, earlier expressions, imported/generic
  bodies and a collection callback. Missing/stale/malformed metadata checks remain.
- Fresh stage-2/3/4 compiler and standard-library artifacts converged exactly.
  Seed: `ca2f027ee8f1afce1660d1bd35c72532422a360bbcc495ae614ec805d3272dfb`
  (283151 bytes, previously 272798). Standard-library artifact SHA-256 remains
  `614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
- Independent read-only review found no actionable defect. A separate nested
  if/match/map/reduce probe checked 93 instructions at offset 13 and 21 manually
  specified exact source-range/kind checkpoints. Exact constructor-origin tests
  were added following the reviewer's optional coverage suggestion.

Three sequential warm samples compiled identical current sources using the
previous frontend-span seed and the refreshed seed. A third path used the
source-mapping experiment compiler with opt-in emission and INDEX_GET row output.
All three paths produced identical executable bytes in every sample. Commands:
`panack-vm run SEED compile SOURCE -o OUTPUT` and
`panack-vm run build/experiments/source-mapping-compiler.bc SOURCE OUTPUT map`.
These include loading, checking, emission, serialization and process startup;
the mapped probe also includes row output, so this is not an isolated emitter
benchmark. Samples were taken after full validation, without another test run.

| Source | Previous seed seconds | Ordinary new seed seconds | Mapped probe seconds |
| --- | --- | --- | --- |
| Compiler `src/compiler/main.panack` | 8.041, 8.111, 7.987 | 8.220, 8.216, 8.120 | 8.349, 8.176, 8.202 |
| Nested lowering fixture | 0.037, 0.037, 0.040 | 0.038, 0.040, 0.038 | 0.038, 0.047, 0.040 |

Compiler compilation medians were 8.041s before, 8.216s ordinary after (+2.2%)
and 8.202s with the mapped probe. The small difference between the two new paths
is measurement variation, not evidence that retaining maps is free or faster.
The fixture medians were 37/38/40ms. These bounded measurements establish neither
general overhead/memory budgets nor whole-programme realistic-program usefulness.

## U2 validated source-map CLI, 2026-10-02

The final U2 delivery replaces the experimental checksum sidecar with exact local
replay. Current reproduction is `make source-mapping-experiment`; it no longer
uses the historical `source-mapping-compiler.bc` adapter or JavaScript metadata
serializer. Earlier U1 bulk/single-step and serialization timings above describe
the retired experiment, not the current production contract.

Focused results: 51 self-hosted source-map unit assertions, 45 public-CLI
assertions, and 121 native observer/forgery assertions pass. Existing span and
emission suites remain registered. The independent reviewer found a directory
symlink output alias, fixed by checking the second destination after the first
write and verifying both resulting files. Its regression proves the bytecode
still executes after rejection. The reviewer also found that the initial timing
helper performed two lookups; the corrected samples below contain one each.
No further production correctness issue was reported.

Warm macOS development measurements, native optimised VM, process startup
included (milliseconds, five samples):

| Operation, local indexing fixture | Samples | Median |
| --- | --- | --- |
| Ordinary compilation | 28.36, 28.63, 28.43, 30.22, 29.40 | 28.63 |
| Compilation with source map | 31.47, 34.26, 30.72, 30.82, 31.61 | 31.47 |
| Reproduced lookup | 34.27, 30.89, 33.95, 31.31, 31.52 | 31.52 |

| Fixture | Executable bytes | Sidecar bytes |
| --- | ---: | ---: |
| Callback | 287 | 3,464 |
| Local | 101 | 2,746 |
| Imported | 119 | 2,853 |
| Generic/Unicode | 161 | 3,106 |
| Nested | 132 | 2,947 |
| Conditional | 143 | 3,048 |

A compiler-sized multi-module observation used `src/compiler/main.panack` as the
entry, `/usr/bin/time -p`, fresh output filenames, and `locate` for
`source_map_arguments` instruction 0. Ordinary compilation took 8.28 s; mapped
compilation took 10.47 s; validated lookup took 10.48 s. Ordinary/mapped artifacts
were byte-identical at 298,386 bytes; the sidecar was 1,493,879 bytes. This is one
warm sample each, not a stable performance guarantee. Lookup has compilation-scale
cost, and full source snapshots make maps larger than executables. These results
support the bounded local tool while leaving programme-wide usefulness and
later runtime retention budgets open. Serialisation uses balanced chunk joining.

Fresh stage-2/3/4 compiler SHA-256:
`164bb5899ce98dfd02d4b26be112c01a0756220e2c443b5de6cc8965174f81d9`.
All three standard-library artifacts match
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
and execute with the expected output. Bytecode remains v9.

Final clean `make check` passed in 163 s, including unit, functional, bootstrap,
package smoke and quick-start checks. This exceeds the existing 120 s budget;
the #106 roadmap reminder includes the measurement. No coverage was skipped.
The original pre-U2c seed also reproduces the final 298,386-byte compiler exactly.
Documentation/link and diff checks pass.

## U3 first subtraction explanation query, 2026-10-02

Base: `cbae41b` (merged #218). Candidate branch:
`feat/guarded-subtraction-explanations`. The query retains the actual checker
subtraction decision and bound origin; normal checking omits evidence. The
[contract](../docs/guides/COMPILER_EXPLANATIONS.md) defines scope and honest unavailable
results. This is the first U3 query, not acceptance of all #134 or #180.

Focused acceptance passed: 96 self-hosted unit assertions, including expected
proof outcomes, source origins, diagnostic parity and disabled retention; 26
public-CLI assertions in the new functional case, which passed both from source
and compiled bytecode. Existing checker mutation fixtures retain exact diagnostic
parity. The canonical `make check` remains the final implementation gate; its
final execution result and hosted gates are recorded in the delivery PR/#180.

Independent review reproduced seven mutation counterexamples against the base
seed, new ordinary checking and explanation mode; all kept the same diagnostics
and omitted stale guard origins. Additional probes covered return-type rejection,
shadowing, nested invalid operands and weaker replacement guards. Review found
mixed numeric-domain operands mislabelled as unproved/unsupported, fixed using
the ordinary compatibility predicate, and an unguarded environment read masking
missing stdlib configuration, fixed with the loader's guarded lookup convention.
Both gained regression tests and were independently rechecked on the refreshed
seed. No actionable findings remained.

The original base seed reproduces the final candidate byte-for-byte. Fresh
stage-2/3/4 compilers converge at
`5df1c9f258cd7607c5c076115ac8e025f14f0da645ed186e4d410736f84d8f56`;
the standard-library artifact remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
The candidate compiler is 308,735 bytes versus 298,386 at base. This is compiler
implementation size, not overhead added to user artifacts; bytecode remains v9.

### Same-workload measurements

Linux x86-64 development container, native VM built with `-O2`. Both seeds compile
an isolated `cbae41b` checkout's `src/compiler/main.panack`, using the same VM and
stdlib. The resulting baseline-program artifacts are byte-identical. Wall-clock
samples include process startup, loading, checking, emission and writing.

| Sample | Base seed | Candidate seed | Interpretation |
| --- | --- | --- | --- |
| Initial three alternating pairs, before review fixes | 22.669 / 21.672 / 21.106s | 22.257 / 19.795 / 20.862s | Medians 21.672 / 20.862s; limited noisy samples |
| Final reviewed-seed pair | 21.331s | 22.583s | +5.9% in this single observation; no general zero-overhead claim |

Final `explain` of the baseline compiler's `condition_facts` function took
17.296s and emitted 445 bytes, including the guarded `value - 1` proof. This
checks the whole compiler project before filtering presentation; it does not
compile or execute it. A small `remaining(n)` guard fixture took
50.7 / 50.0 / 58.8 / 51.3 / 53.0ms (median 51.3ms). No hard explanation latency or
memory guarantee is established by these examples. The existing #106 validation
budget concern remains; no tests were dropped or timing targets relaxed.

Reproduction: preserve the base seed and source checkout; run each seed with
`panack-vm run SEED compile BASE/src/compiler/main.panack -o OUTPUT.bc`, alternating
order and comparing bytes. Run the final CLI's `explain` against the same entry
with `--function condition_facts`. Use the complete example in the query contract
for small-fixture measurements. `make regenerate-seed` independently verifies
fresh compiler and stdlib fixed points; `make check` covers the canonical suites.

The first full U3 run caught a stale runner-smoke aggregate count: adding one
functional case adds its source/compile/bytecode assertions, so the independent
expected total changes from 340 to 343. The case list was already updated; the
footer is now corrected as well. That failed run took 300s (unit 281s) and did
not complete functional/bootstrap acceptance. The final canonical rerun is
reported separately in the delivery PR; no test was skipped or weakened.

## U0 runtime provenance retention — 2026-10-03

The [reproducible experiment](experiments/runtime_provenance/README.md#cost-and-decision)
records five process-CPU samples for bulk VM, single-step baseline, bounded prefix
and bounded ring observation. GCC 13.3.0 `-O2`, Linux x86_64; a 30,000-iteration
scalar/call fixture produces 570,010 events and 1,260,000. Ring medians are
54.612ms versus 27.676ms single-step and 24.764ms bulk. All observed modes produce
the same value. These short synthetic measurements are not production budgets.

At 1,024 events the complete requested provenance allocation is 238,648 bytes,
including fixed shadow frame/stack/local metadata; no retained runtime values
or dynamic rendering allocations. First-run RSS was 4,431,872 bytes in every
mode, a noisy whole-process high-water figure that does not isolate retention.
The linked report defines timing exclusions and bounds, retention trade-offs,
redaction limits and separately estimated production work. No compiler seed,
bytecode/runtime semantics, production source or published feature changes.

Final clean canonical `make check` passed in 151s (unit 114s, functional 4s),
including all 343 functional cases, native retention units, compiler/library
bootstrap fixed points and package/release/quick-start checks. The 120s total
and 15s unit budgets remain #106 concerns. The separate focused experiment passes
65 assertions. Independent review reproduced an out-of-bounds pre-instruction
inspection on a verified function-fallthrough path; the observer now delegates
the bounds check to the VM before dereferencing the instruction. Both scalar
and already-unsupported frontier regressions pass; independent ASan verification
confirms the repair. No production source or seed changed.

## Runtime performance assessment — 2026-10-03

This is a read-only research assessment requested after an external Gemini
performance critique. It records source inspection and existing measurements,
not a new benchmark run, performance guarantee, optimisation commitment or
priority change. The inspected baseline is
[`8b9c45c478b93d111807a0d6d7f6a20458b0aa5d`](https://github.com/sproates/panackelty/tree/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d).
Pinned source links below refer to that revision. The current work record remains
[#141](https://github.com/sproates/panackelty/issues/141), **Idea; unscheduled**,
as recorded in [the roadmap](../docs/roadmap/records/groomed-development-and-engineering-work.md#performance-and-benchmarking).

### Assessment and limits of the criticism

The critique described performance as adequate for scripting, tool integration
and structural validation, but rejected raw number-crunching, high-throughput
backends and CPU-bound graphics as fundamental fits. Those negative claims are
too categorical, and the positive adequacy claims are also unmeasured. An interpreted, boxed, reference-counted VM with exact arithmetic
can have significant overhead; its importance depends on workload size, value
sizes, operation mix, I/O waits and latency requirements. Equally, the repository
does not yet establish that performance is adequate for representative production
applications. Neither a negative universal verdict nor a positive adequacy claim
is supported by the current small set of measurements.

Exact numerical algorithms are an explicit language design target. Panackelty
deliberately provides exact numeric semantics. Comparing its growing
integers, rational normalization or exact decimals directly with fixed-width
IEEE floating-point arithmetic measures different contracts. A floating-point
graphics kernel is therefore a poor sole acceptance test for the existing exact
numeric design. This does not make graphics performance irrelevant: an integer
image workload with a checked output is a useful controlled probe, while a real
floating-point rendering workload would require a separately selected numeric
and platform contract. Exactness is not a reason to avoid measuring costs or a
license to promise competitive throughput.

See the pinned [numeric specification](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/SPEC.md#values-and-numeric-semantics)
and [rational contract](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/SPEC.md#rational-arithmetic-and-exact-conversions).
These are semantic requirements, not evidence about achievable runtime speed.

### Costs visible in the current implementation

| Source evidence | Likely cost and what remains unmeasured |
| --- | --- |
| [`Value` representation and ownership](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/value.h), [allocation/retain/release implementation](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/value.c) | Boxed values, allocation and reference-count ownership can dominate tiny operations and produce cache traffic. Their share of real-program cost needs profiles; reference counting alone does not prove a prohibitive slowdown. |
| [Dispatcher, `local_get` and `local_put`](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/execute.c) | Stack-machine dispatch adds work per instruction. Local names are found by linear scans with `strcmp`, so larger local sets can add lookup work. Source inspection identifies a hypothesis, not a measured ranking of bottlenecks. |
| [Map/Set builtins](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/builtins_collections.c) | Map and Set membership scan sequences; updates can allocate/copy while preserving persistent semantics. Repeated growth or lookup at larger sizes can amplify cost. Small collections can behave differently, and equality cost depends on keys. |
| [`pn_big_mul` and `pn_big_divmod`](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/bigint.c) | Multiplication has nested limb loops. Division performs per-limb quotient search and temporary big-integer operations. Numeric magnitude, not just source loop count, controls work and allocation. |
| [`big_gcd` and rational operations](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/numeric.c) | Exact rational operations invoke multiplication/division and GCD normalization. Repeated rational work can be expensive, particularly with growing numerators/denominators; input distributions and reduction opportunities matter. |

Array append already has a bounded sharing optimization, described in the
pinned [value model](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/VALUE_MODEL.md).
Immutable semantics therefore do not imply copying everything.

These observations justify targeted experiments. They do not demonstrate that a
JIT, new execution engine, tracing collector, numeric-semantic change or broad
rewrite is necessary. Several costs could be reduced within the existing VM.

### Concurrency and networking are bounded capabilities

The existing transport is a finite TCP experiment/development capability, not a
production HTTP stack. The pinned [exchange contract](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/SPEC.md#native-tcp-exchange-development-toolchain)
uses numeric IPv4, sends a bounded request, shuts down the write side and reads
a bounded response until peer EOF. It offers neither DNS nor IPv6, TLS, HTTP
framing or general connection reuse. Source async activation does not itself
spawn parallel work. Supported native development behavior must not be confused
with the older alpha.10 downloads or browser capabilities.

The [finite server contract](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/SPEC.md#native-tcp-server-development-toolchain)
allows **1–256 total admissions** and **1–32 concurrent clients**, with explicit
request/response limits and timeouts. Those admission and concurrency bounds
are different quantities; neither is measured requests per second. The
[server owner](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/tcp_server.c)
cooperatively advances bounded child instruction budgets around socket polling.
That is useful for interleaving I/O, but it is not evidence of multicore CPU
parallelism, unlimited service lifetime or production tail-latency guarantees.

A current VM execution context is single-threaded and cooperatively advanced;
separate contexts can be interleaved by a host. The
[resumable dispatcher](https://github.com/sproates/panackelty/blob/8b9c45c478b93d111807a0d6d7f6a20458b0aa5d/src/vm/execute.c)
counts instructions, not elapsed time inside one instruction. A large exact
arithmetic operation, destructor or native callback cannot be preempted by that
instruction budget. Consequently, a CPU-heavy handler could delay other work on
the same pumping thread even when network operations are nonblocking. This is a
specific latency risk to measure, not proof that every I/O workload is slow.

### Existing evidence: one targeted compiler improvement

The [compiler lookup investigation](#compiler-lookup-and-validation-cost--2026-10-02)
already demonstrates that implementation choices can matter materially without
changing exact semantics or replacing the VM. On fixed U1 compiler source, the
recorded final pair fell from **16.7896s to 6.5460s**, producing byte-identical
output. It replaced repeated interpreted declaration scans with per-kind
indexes; native Maps still have linear lookup. This is a measured improvement
for that compiler workload, not proof that all collection access is fast.

Peak child RSS in that pair moved from **103,576 KiB to 103,692 KiB**. One pair
does not establish a memory regression, general allocation bound or broad
speedup distribution. Compiler implementation, source size, startup, test inputs,
cache state and repeated build work are distinct costs. The existing validation
and compiler measurements must not be extrapolated into claims about image
rendering, arbitrary user-program arithmetic, network throughput or service
latency. No new measurement was performed for this assessment.

### Proposed six-group baseline, still unscheduled

The next useful evidence would be a small correctness-checked baseline spanning
these groups, subject to separate scope and priority agreement:

| Group | Representative experiment | Evidence to retain |
| --- | --- | --- |
| Startup and execution | Tiny saved-bytecode program and a bounded pure loop; separate source compilation from execution | Cold/warm startup, wall/CPU time, peak memory, artifact size and exact output |
| Structural validation | Small, medium and large document or AST validation workloads with realistic key distributions; retain the compiler as an additional real workload | Known expected answers, dataset sizes, latency and peak memory; separate compiler compilation and build-validation costs |
| Exact numerics | Small and growing Nat/Int operations, multiplication/division, rational reduction and finite decimals | Magnitudes/bit sizes, operation counts, exact expected values, CPU/allocation or RSS evidence and growth behavior |
| Collections and text | Map/Set lookup and persistent updates across sizes; arrays and Unicode string processing | Correct output, collection/key sizes, hit/miss patterns, sharing behavior and scaling curves |
| Network throughput and tail latency | Finite loopback TCP run with controlled fast, slow and CPU-heavy handlers, within admitted/concurrent bounds | Completed/error counts, throughput, latency distribution including tails, timeouts, resource cleanup and fairness observations |
| Integer image computation | Fixed dimensions and deterministic integer-only pixel calculation, with output checksum | Correct checksum, compute-only versus encoding/I/O time, memory and operation/input dimensions |

Correctness must be checked outside the timed region where possible, while
retaining enough end-to-end checks to detect skipped or changed work. A checksum
validates the chosen image output; it does not establish visual quality or
floating-point rendering performance. Network measurements must disclose the
finite protocol, peer behavior and limits rather than label the result as an
HTTP-server benchmark.

Pin source/seed/runtime revisions, compiler flags, workload inputs and expected
outputs. Record hardware, OS, architecture, power settings where available and
measurement tools. Use repeated samples, alternating revision order where
appropriate, warmups and explicit cold/warm definitions; report variability and
unavailable metrics. Separate compile/startup/run and wall/CPU/peak-memory
quantities. Avoid concurrent benchmark or validation interference. Compare
identical workloads and equivalent semantics, including exactness, overflow,
normalization, Unicode and persistent-collection behavior; otherwise label the
semantic difference instead of presenting a language ranking. Cross-language
results should use comparable exact-number/data contracts and disclose libraries.
Define application-specific acceptance only after observing baseline noise.

### Optimisation hypotheses, not selected implementation

If profiles confirm the relevant costs, candidates include resolved/indexed
local slots in place of repeated string lookup; lower allocation/refcount churn
while preserving ownership; small-number representations with transparent
big-number promotion that preserve exactness; better collection representations with unchanged
persistent/equality behavior; and improved bigint division, multiplication or
normalization algorithms. Dispatch specialization or carefully scoped native
primitives might help a demonstrated hotspot, but need separate safety, code-size
and maintenance evaluation. Network fairness may require budgeting work inside
long operations or an explicitly designed scheduling boundary; instruction
counts alone cannot provide a wall-clock preemption guarantee.

Every candidate needs semantic-equivalence checks, targeted failure tests and
before/after measurements. Preserve exactness, proof rules, runtime verification,
purity/effect boundaries and stable bytecode/CLI contracts unless a separately
approved migration requires otherwise. Choosing silent floating-point
approximation to improve a score would answer a different question.

The resulting position is deliberately evidence-limited: there are concrete
optimisation opportunities and real capability limits; broad practical adequacy
remains unmeasured. This record adds research context to #141 without starting
the six-group suite, selecting an optimisation, closing an issue or changing
programme priority. It changes no release or website capability claim.

## U3 per-function effect recovery — 2026-10-03

The recovery feature retains function validity only in explanation mode; ordinary
compilation keeps its type-first diagnostic gate. Rejected explanation queries
may now run a filtered effect traversal; no extra type-analysis pass is added.
This improves availability, not proof power or transitive effect inference. The
semantic-impact report's original measurements are historical and do not measure
the newly recovered traversal.

Fresh seed stages 2/3/4 converge at compiler SHA-256
`75b4d7cd92596ef6c5be871dfdda243b7ee02ff404f5adba2a21e94b814a6224`
(318,005 bytes), with unchanged standard-library artifact
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
Focused explanation probes pass 266 unit assertions and 53 public-CLI assertions.
Exact baseline parity against the prior seed holds for all 227 compiler-contract
fixtures: 43 accepted bytecode artifacts and 184 rejections have identical exit
status, stdout and stderr (40.529s comparison). This is correctness evidence, not a
performance comparison.

Clean canonical `make check` passed in 154s: unit 116s, functional 5s (343 cases),
bootstrap 19s, with compiler/library fixed points, seed refresh, release-smoke and
quick-start validation. The updated semantic-impact experiment passes 25 assertions.
The 120s full and 15s unit budgets were exceeded; existing GI#106 remains the
performance reminder. These are environment-specific observations, not an
attributed recovery overhead benchmark. Final informational acceptance edits are
checked with `make docs`.


## Platform installation instructions — 2026-10-03

[RM#117: Platform-specific installation instructions](../docs/roadmap/records/platform-specific-installation-instructions.md#rm-117) /
[GI#249: Platform-specific installation instructions](https://github.com/sproates/panackelty/issues/249)
implements download and extraction improvements. This is author verification,
not a usability study.

Fresh release API inspection confirmed the published `v0.1.0-alpha.10` Linux
x86_64 and macOS arm64 archive/checksum names used by the README. On Ubuntu
24.04.3 x86_64, `sh tests/release_install_readme.sh` downloaded the real Linux
archive and checksum into a fresh temporary directory and executed the marked
README blocks without substituting their URLs or commands. SHA-256 reported
`OK`; the local executable produced this exact transcript:

```text
panack 0.1.0-alpha.10 (bytecode 9)
ok
Hello, Ada. The answer is 42.
wrote hello.bc
Hello, Ada. The answer is 42.
```

The optional home-directory move and command link also returned the expected
version using an isolated temporary home. No source build or global installation
was used for this released-archive check. The test extracts the current README
program, commands and expected output, and cleans its temporary files.

Six local failure probes executed the unchanged Linux and macOS installation
blocks with controlled curl failures on the first or second download, or a
mismatching checksum. All exited nonzero before invoking tar. The macOS shell
block and `shasum` failure probe on Linux do **not** establish macOS native support.
Hosted Check runs the real-release test once in each existing platform's
`conformance-bytecode` job. On 2026-10-03 UTC, both native hosted platform jobs
passed the exact README installation step at head `1607f577623ad02d4298ca73a258556a792d264e`:
[Linux x86_64](https://github.com/sproates/panackelty/actions/runs/37160525736/job/111312898639)
and [macOS arm64](https://github.com/sproates/panackelty/actions/runs/37160525736/job/111312898647).
This online check is deliberately separate
from the offline canonical `make check`.

README minimum OS versions agree with `docs/releases/RELEASE_POLICY.md`; alpha.10 migration,
archive layout and upgrade/removal guidance remain applicable. Website inspection
found truthful alpha.10 links, separate platform extraction and local check/run
paths. Optional direct-download/fail-fast parity is recorded as unscheduled
[RM#118: Website installation command parity](../docs/roadmap/records/independent-website-publishing.md#rm-118), without
changing the live site, release pins.

Canonical `make check` passed after the README harness assertion was updated to
expect the direct local executable path: 119s total, unit 84s, functional 4s,
with bootstrap, release smoke and packaged quick start passing. The unit phase
exceeded its 15s budget; the existing RM#28 / GI#106 reminder records this sample.
The first clean attempt exposed the outdated PATH-only text assertion; no
coverage was removed to resolve it. The successful run reused that build.


## Website installation command parity — 2026-10-04

[RM#118: Website installation command parity](../docs/roadmap/records/independent-website-publishing.md#rm-118) /
[GI#250: Website installation command parity](https://github.com/sproates/panackelty/issues/250)
updates `site/index.html#start` to match the README delivered by
[PR#251: Platform-specific installation instructions](https://github.com/sproates/panackelty/pull/251).
Native alpha.10 and `site/playground.json` remain unchanged.

Decoded both HTML platform code blocks and compared them byte-for-byte with the
README's marked installation blocks: Linux x86_64 and macOS arm64 both match.
The website greeting matches the README program apart from surrounding blank
lines. Executed the website's Linux download/verification/extraction/version,
local check/run and compile/bytecode blocks against a freshly downloaded public
alpha.10 archive in a temporary directory on Ubuntu 24.04 x86_64. Every command
returned zero, checksum reported `OK`, version was
`panack 0.1.0-alpha.10 (bytecode 9)`, check printed `ok`, and both execution paths
printed `Hello, Ada. The answer is 42.`. The temporary installation was removed.
The identical macOS commands already passed native macOS arm64 CI in PR#251,
linked in the preceding installation record; no new local macOS execution is
claimed. That record also covers the six fail-before-extraction probes for these
same shell blocks.

`bash scripts/validate_change.sh --run origin/main` selected `route=website`:
document/link/whitespace checks, all 38 website automation tests and Pages
assembly/failure handling passed. The website-only route deliberately requires
no new native `make check`. Hosted release-integrity and browser checks, visual
preview acceptance before merge, and live verification after authorised deployment
remain required. A clean preview can be built with
`node scripts/preview.cjs build /absolute/fresh/output`; see
[the preview workflow](https://github.com/sproates/panackelty-website#develop-and-preview) for local review and remote-workspace access.
Neither a workspace HTTP check nor this local test report establishes iPhone
access or user visual approval. The delivery author owns those outstanding checks
and must keep GI#250 open until live acceptance is recorded.

### Website installation live acceptance

PR#253 merged as `81b5a4d7a2b901bd27135afd96c1839d4c70c3c3` after
owner preview approval, independent source review and successful current-head
checks. Main Check 37163114763 and production Pages 37163232362 succeeded.
On 2026-10-04 (Europe/Gibraltar), a fresh fetch of `https://panackelty.com/`
with a verification query confirmed that the complete `#start` section matched
merged `site/index.html` exactly, including both release download/checksum links,
alpha.10 labels, fail-fast blocks and local first-program commands.
This completes GI#250 / RM#118 acceptance.


## Optional installer and website follow-up — 2026-10-04

[PR#258: Optional one-command installer](https://github.com/sproates/panackelty/pull/258)
merged as `28f36052034ab6cb94bba23553b1017f744ad62d`.
[Main Check 37169413177](https://github.com/sproates/panackelty/actions/runs/37169413177)
succeeded, including the actual published-release installer acceptance on
[Ubuntu x86_64](https://github.com/sproates/panackelty/actions/runs/37169413177/job/111339164694)
and [macOS arm64](https://github.com/sproates/panackelty/actions/runs/37169413177/job/111339164685).
These jobs execute the merged installer against alpha.10, verify the exact README
Hello World/check/source-run/compile/saved-bytecode output, repeat installation
and remove the installer-owned files.

After merge, the delivery maintainer fetched the public raw `main/scripts/install.sh`
and verified that its bytes match the merged reviewed script, then executed the
documented public one-command installation and complete greeting workflow on Linux.
The macOS evidence is the merged-script CI acceptance above; a separate public
shell-pipeline invocation on macOS is not claimed. The stale README availability
note is therefore removed. The installer remains optional; native release version,
platform support and all manual installation steps remain unchanged.

The RM#122 website follow-up adds the optional command, script inspection and
setup-guide links, explicit command-path substitution and opt-in PATH instructions.
The website's new installer command matches the README exactly; the text of all
manual command blocks is byte-for-byte unchanged from merged `28f3605`. Copy
controls wrap those blocks without changing their command text.
All 38 website automation tests and Pages assembly/failure handling pass locally.
Owner preview acceptance, successful current-head hosted checks and authorised
merge are required. The delivery maintainer must verify the live command, links
and preserved manual instructions after deployment before recording RM#121/RM#122
Done or completing GI#256. This record does not claim live website acceptance.

Canonical `make check` also passed for the follow-up in 152s: unit 115s,
functional 5s, bootstrap 18s, release smoke and packaged quick start passed.
The full-check and unit budget warnings remain under the existing GI#106
profiling reminder; no coverage was removed. Documentation/link checks passed.

The installer command also has a labelled, keyboard-focusable copy button with
visible live-region feedback. Its actual inline event handler passed focused
checks for exact README command text, disabled/pending state, resolved writes,
rejected writes and an unavailable clipboard API; these use simulated DOM and
clipboard objects, not browser acceptance. The incremental HTML/CSS change takes
the website validation route; all 38 automation tests and Pages assembly passed.
Local Playwright Chromium installation failed because its CDN download returned
a truncated/non-ZIP archive, so real clipboard permission, keyboard interaction
and narrow-screen acceptance remain for the browser preview. The button reports
success only after the write resolves and otherwise offers manual copying.


The shared copy control now covers all six installation-guide code boxes plus
the greeting program and its output. Each of the eight controls has its own
accessible name, target and live feedback region. All displayed `pre` text,
including multiline commands, indentation and trailing newlines, matches the
preceding revision byte-for-byte; only wrappers and controls change. Focused
checks execute the shared handler for every target and verify exact copied text,
pending/success/reset behavior and independent failure feedback. These remain
simulated DOM/clipboard checks; real phone/browser clipboard and layout acceptance
remain pending as described above. The incremental website gate again passes
all 38 automation tests and Pages assembly/failure handling.


### Installer and website final acceptance — 2026-10-04

This final record supersedes the pending acceptance statements above.
PR#259 merged as `3ee554fbb532120e996f332f1c9a07c3b2592f39` after
current-head checks passed or were intentionally skipped and independent review
of tree `db9918c643a8f06d31b1cffc5ede06d6b2354c56` found no blockers.
[Main Check](https://github.com/sproates/panackelty/actions/runs/37171515647)
and [production Pages](https://github.com/sproates/panackelty/actions/runs/37171626046)
completed successfully. A fresh HTTPS retrieval from `https://panackelty.com/`
matched merged `site/index.html` byte-for-byte, including all eight copy controls,
manual commands and optional installer links. The public raw installer likewise
matched merged `scripts/install.sh`. Earlier post-merge native release acceptance
passed on Linux and macOS; the isolated public-script Linux Hello World/check/
run/compile/bytecode/removal workflow also passed.

After receiving the live installer and multiline copy/paste plus phone layout
check instructions, the owner responded “Lgtm”. This is owner acceptance, not a
claim that the unavailable local browser automation was run. RM#121 and RM#122
are complete; this informational update closes GI#256 on merge. Existing manual
installation remains supported. No executable or website source changes here.

## Namespace module/binding foundation — 2026-10-04

P2 / [RM#41: Language namespaces](../docs/roadmap/records/language-namespaces--idea.md#rm-41) first intermediate
slice; executable namespace semantics and source migration remain pending.
On this Linux x86-64 development workspace, the existing v9 seed compiled the
new frontend. `make regenerate-seed` independently verified identical fresh
stage-2/3/4 compiler artifacts, SHA-256
`a607e6accab5166b7f0fe2be15231d11a3d4f6b47d13c4ba3bb2af138a279f8f`
(330,562 bytes), and the unchanged standard-library artifact SHA-256
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
No bytecode format or release version changed.

Validation:

- `sh tests/run_probe.sh tests/runner/compiler_module_bindings_unit.panack`:
  59 assertions, covering syntax/spans, tagged identities, local binding/export
  inventory, private/variant selection, relocation, core origins and fail-closed
  compiler APIs. Regressions distinguish three duplicate declarations and a
  function sharing a variant's spelling.
- `compiler_integration_unit.panack`, through `make check`: 91 assertions,
  including `panack check/run/compile` rejection of staged syntax, absence of
  emitted artifacts, and actual per-module conflict locations.
- Canonical `make check`: **passed in 126s**, unit **91s**, functional **5s**,
  bootstrap **20s**; all **343** functional cases pass, along with compiler/library
  fixed points, isolated seed-refresh proof and package/quick-start smoke tests.
  This successful invocation reused the native build and probe cache. An initial
  clean run exposed two old location-free stderr expectations; they were updated
  to assert the new exact source locations and carets before this passing run.

The full 120s and unit 15s budgets are exceeded. Preserve the prioritized
[GI#106: Validation performance](https://github.com/sproates/panackelty/issues/106)
reminder and profile build/probe invalidation before changing coverage. These
observations establish this slice's acceptance evidence, not a controlled
before/after performance comparison or complete namespace acceptance.

## Namespace raw references and binding resolution — 2026-10-04

The intermediate P2 slice retains raw dot calls and qualified type/reference/
pattern spellings, resolves explicit module binding graphs and keeps execution
fail-closed. A layered diamond checks one completed visit per module. Lexical
regressions cover default import basenames and enum-spelled value receivers,
including parameters, sequential locals, loops and patterns, without globally
suppressing other functions' namespace references. Guarded-type implicit `value`
participates in imported binding collision checks.

The first clean canonical attempt took 115s and stopped in the unit harness on a
legacy `result` parameter mistaken for its default import basename. The fix tracks
lexical value scope in both the gate and raw resolver. That failed attempt's unit
phase took 100s against the 15s budget; it is not passing acceptance evidence.
Keep the prioritized GI#106 validation-performance reminder. Namespace unit and
public-CLI boundary assertions remain in canonical `make check`; no coverage is
skipped to meet the budget.

After the lexical fix, fresh seed stages 2/3/4 converge to compiler SHA-256
`ef788384cb2d33d7d908253fd7311bb1e52cebc4483e69d7ca649118090187df`;
stdlib conformance remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
The bytecode version is unchanged. Checked namespace identities and coordinated
source migration are not established by this intermediate fixed point.

The next complete canonical run passed all 153 namespace assertions and all 343
functional cases, including the diagnostic case's 21 assertions (18 namespace
check/compile/run boundary checks and absent-bytecode output). Timings were 216s
overall (120s budget), unit 173s (15s), functional 5s, bootstrap 27s, release smoke
1s and quick start below one second. These timings represent a material increase
from the foundation's recorded 126s run, not a validation-performance acceptance.

A narrowly reviewed follow-up filters the temporary gate's lexical set to names
that can be namespace receivers. Membership of all other names is never queried,
so scope order and receiver semantics are unchanged; all 153 assertions pass
again. Avoidable lexical set work is a hypothesis for some of the increase, not
an established full-profile attribution. No comparable isolated before/after
probe timing was recorded. GI#106 retains the remaining performance investigation.

Final filtered-source `make check` passes: **211s total**, unit **168s**,
functional **5s**, bootstrap **28s**, release smoke and quick start each below
one second. All 153 namespace assertions and all 343 functional cases pass. The
120s full and 15s unit budgets remain exceeded. Both complete passing runs were
incremental full validations after source/seed changes with native build artifacts
already present; probe/source artifacts were refreshed. The observed 216s-to-211s
difference is not an isolated or controlled attribution of the filter's benefit.
No performance acceptance or removal of the GI#106 reminder is claimed.

Only this evidence record and roadmap timing prose changed after that final code/
seed validation; they are informational allowlist files validated with `make docs`.

<a id="reproducible-build-baseline"></a>

## Reproducible build and validation baseline — 2026-10-04

The bounded [baseline harness](README.md#reproducible-build-and-validation-baseline)
implements the first measurement step under
[RM#28: Incremental and modular builds](../docs/roadmap/records/independent-website-publishing.md#rm-28) /
[GI#106: Incremental and modular builds](https://github.com/sproates/panackelty/issues/106).
It changes measurement tooling, not compilation, caching or test selection.
Three clean full validations, three unchanged warm compiler checks and three
observations of each isolated probe state use the same source/toolchain/worker
configuration. The tiny probe imports a direct dependency that imports a second
module; the direct/transitive edits change the expected answer from 42 to 43,
while the unrelated edit retains 42. This separates correctness and rebuild
observations without attributing fixture latency to the complete compiler suite.

The archived candidate includes tracked edits, deletions and untracked additions;
its base Git commit alone is not the measured tree. The archive/content manifest,
seed and VM identities, toolchain/host metadata, sample-level logs, instrumented
rows and success marker remain in the external report directory. OS caches are
uncontrolled; clean means project outputs removed. Trials are sequential with two
normal internal validation workers and no concurrent builds. Component durations
are inclusive whole seconds, and their sums can overlap; POSIX elapsed observations
and min/median/max are the top-level comparison. Counts represent completed
instrumented calls, not all compiler-internal operations. No assertion about an
optimisation speedup or causal comparison with historical machines is made.

Measured host: `macos-arm64-local`, Apple M5 Pro / Mac17,8, macOS 26.5
(Darwin 25.5.0), Apple Clang 21.0.0 (`clang-2100.1.1.101`), GNU Make 3.81,
`-O2`, serial Make and two validation workers. The base revision is
`68d8ee0ca5bc28d62d8d3e2607eb204d1ce2ccbd` (tree
`8ccf99323e5c81f045548f8f24741f92063def50`) plus the archived baseline-tooling
candidate. The source archive SHA-256 is
`203fe2da07cd11315938f85b2304ec8dfb21967b77e30271a9e9c58cd1a59b20`;
its relative-path content-manifest SHA-256 is
`a027c6113b9814973c849c5a2aafb905ef32d1d771786e5ebbf14696b1c7d831`.
The bootstrap seed SHA-256 is
`ef788384cb2d33d7d908253fd7311bb1e52cebc4483e69d7ca649118090187df`.

The measured harness preceded the review fix that clears four inherited
budget variables and the CI portability fix that explicitly invokes external
POSIX `time -p` in the C locale. The archived macOS harness used the shell
`time -p` form with the same real elapsed-time definition and decimal output;
the final restricted-PATH regression verifies the external timer on sh and dash
when available. The native-tool allowlist now includes that executable; it adds
no language interpreter. The actual trials used the repository's unchanged
120/15/75/60-second full/focused/functional/bootstrap budgets, verified in their
timing output; the final regression explicitly supplies four conflicting overrides
and requires them to be removed. These fixes normalize the environment and timer lookup without changing the
recorded workloads or the elapsed-time meaning of these observations. The extra
external timer process and final independent workload-status recording can
change the last digits for tiny fixtures; the table
retains the archived measurements and does not claim a rerun of the final timer.
The final timer wrapper also records the workload exit status separately from
the timer exit status, preserving failures even if a timer wrapper normalizes
the child status. Normalization is an injected robustness case, not an observed
BSD timer behavior. The final dispatch resolves an absolute executable and
disables implicit shell exit only while explicitly capturing the timer result. Regression mocks reproduce both normalized failure and a timer
failure after a successful workload. Final candidate validation is separate from
the archived measurement snapshot.

Measured VM SHA-256:
`d0b2bd45d05e89391e64bdfa586fb1ca58bcca186fdb2254e5c9e5a2df722934`.
The stage-2 compiler is byte-identical to the recorded bootstrap seed. All
18 command observations and all exact probe outputs passed; the report has its
`COMPLETE` marker.

| Workload | Three elapsed samples (seconds) | Min / median / max (seconds) | Applicable target |
| --- | --- | --- | --- |
| Clean full `make check` | 133.98, 134.42, 136.10 | 133.98 / 134.42 / 136.10 | 120s; all three exceed |
| Unchanged warm `make check-compiler` | 27.77, 26.40, 26.46 | 26.40 / 26.46 / 27.77 | 15s; all three exceed |
| Unchanged tiny probe | 0.04, 0.04, 0.04 | 0.04 / 0.04 / 0.04 | Diagnostic workload only |
| Unrelated source edit | 0.11, 0.11, 0.10 | 0.10 / 0.11 / 0.11 | Diagnostic workload only |
| Direct imported dependency edit | 0.10, 0.10, 0.11 | 0.10 / 0.10 / 0.11 | Diagnostic workload only |
| Transitive imported dependency edit | 0.11, 0.10, 0.10 | 0.10 / 0.10 / 0.11 | Diagnostic workload only |

Counts were identical across each workload's repeats:

| Workload | Ordinary probe-driver compile / execution calls | Cache-contract fixture compile / execution rows | Native build/link command rows |
| --- | ---: | ---: | ---: |
| Clean full | 24 / 21 | 12 / 13 | 118 |
| Warm focused compiler | 0 / 16 | 12 / 13 | 23 |
| Unchanged tiny probe | 0 / 1 | 0 / 0 | 0 |
| Each edited tiny probe | 1 / 1 | 0 / 0 | 0 |

Raw sample totals include deliberately adversarial `harness/probes` work:
its mock toolchain contributes 12 compile and 13 execution rows per full/focused
sample. These are cache-contract observations, not production compiler invocations
or evidence of unnecessary warm recompilation. The raw full totals are therefore
36/34 and the raw warm totals 12/29. All 23 warm native command rows belong to
`harness/bootstrap`: that contract deliberately builds an isolated VM (22 objects
and its link). They are not ordinary workspace invalidation. The complete logs
retain other compiler/oracle/bootstrap labels; the table is not a total count of
all compiler-internal work or individual assertions.

Raw inclusive probe compile/run seconds were 49/16, 48/16 and 51/18 for the clean
samples, and 0/12, 0/11 and 0/11 for warm focused samples. Concurrent workers and
nested timings prohibit interpreting these as an additive elapsed breakdown.
The tiny probe's component rows mostly round to zero, with one transitive compile
crossing a whole-second clock boundary despite a 0.10s elapsed observation.
Use the higher-resolution top-level samples for latency, and the rows for counts.

The unchanged tiny probe reuses its compiled artifact while every invocation
executes. Unrelated, direct and transitive changes each rebuild once; dependency
changes execute the new answer. This establishes the current conservative
invalidation behavior. The approximately 0.07s median unrelated-edit penalty on
this tiny fixture cannot explain either full-suite budget miss or predict savings
for a larger compiler probe. Warm ordinary compiler probes already reuse their
artifacts; removing safety fixture work is not an optimisation proposal.

**Proposed performance disposition for delivery approval:** accept the finite
measurement baseline while keeping both measured budget misses open under GI#106.
The delivery owner retains the concern until a baseline maintainer accepts
handover. The next bounded action is to attribute the representative full/focused
critical path from these pinned observations, then compare any separately selected
reuse candidate with this matrix and unchanged correctness coverage. Review that
comparison/remediation scope before the next affected compiler delivery. No cache
optimisation, budget increase, test removal or claim of regression causation is
part of this delivery. The 120s/15s targets remain unchanged; historical 211s/225s
runs and a built-checkout 112s sample have different conditions and are not paired
speedup/regression evidence. Runtime/resource baseline and combined independent
scorecard acceptance remain separate, unstarted tasks.

## Namespace checked signatures — 2026-10-04

The next GI#198 slice adds a staged-only declaration/signature pass. Legacy
execution does not invoke it, but the extra compiler source can still affect
bootstrap, compiler-probe and ordinary compilation costs, even without signature
traversal on legacy inputs. Focused coverage passes 206 namespace
assertions: distinct same-spelled nominals, alias/re-export identity, lexical and
alpha-renamed type parameters, capture-free substitution, callable effects,
recursive public-type reachability, core identity ownership and direct/receiver/
function-reference guard privacy. Review additionally covered reserved core-method
lowering, private aliases of implicit core types/constructors, and variants
reachable through selective enum exports without reverse type leakage. The public CLI retains its execution gate and
checks positioned private-signature failures without writing artifacts.

The GI#106 review trigger is reached for this compiler delivery. Inspection of
the retained controlled baseline profile and `Makefile`/`tests/harness.sh`
sequencing attributes the largest recorded warm serial component to the initial
harness: 17/16/15s within focused wall observations of 28/27/26s. Nested runner
work records 9/9/9s and installer work 4/4/3s; later functional-failure contracts
record 4/5/4s. Nested or overlapping rows are not added into a purported elapsed
breakdown. Warm ordinary probes already compile zero times: the 12/13 mock
compile/run rows and 23 native build rows are deliberate safety contracts.

Proposed disposition: preserve the known 120s full and 15s focused targets and
all safety coverage. The performance delivery owner retains GI#106 and the next
bounded attribution action: obtain subcommand timings for repeated runner
compiler/runtime subprocess work, then compare a separately selected reuse
candidate without weakening negative-artifact or cleanup semantics. Review this
remediation scope with this delivery; no fixture deletion or claimed cache
speedup is justified. The staged signature graph currently scans declarations
and export paths, so small-fixture evidence does not establish large-graph
scalability. Identity indexes remain a possible follow-up when measured.

The refreshed compiler seed is 394,040 bytes versus the 380,205-byte alpha.11
input: +13,835 bytes (about 3.64%). Compiler stages 2/3/4 agree at
`aa82e3d6114e66ab1515b9e39586b111da568d2b5454e2926953660a841cd625`;
standard-library bytecode/output retains its existing fixed point. Size growth
is recorded separately from runtime/compile latency, not treated as its cause.

The final paired comparison used the same candidate source and VM, three
sequential before/after pairs per workload, no competing builds and uncontrolled
OS caches. A monotonic host timer measured each compiler subprocess; successful
outputs were compared byte-for-byte. The baseline seed came from
`56103f60e29d49b21a16e7dc9c0ce8ae6ba8cb90`:
`ef788384cb2d33d7d908253fd7311bb1e52cebc4483e69d7ca649118090187df`.
Candidate seed SHA-256 is recorded above. VM SHA-256 was
`67675eab5af136c85751d3e695a4f875623ec38b174dce4029a393f484485911`.
The source manifest digest was
`4b9f7c73581b2318ea8d3764a39f03ea3b5e28487e83f7f896812870cd9d60dc`,
computed over JSON pairs of sorted repository-relative `src/**/*.panack` paths
and their SHA-256 hashes; source bytes were checked unchanged after measurement.

Reproduce the workload with `PANACKELTY_STDLIB_PATH=src/stdlib`, alternating the
retained baseline seed and candidate seed three times for each source:

```sh
build/vm/panack-vm run "$seed" compile "$source" -o "$output"
```

The compiler input is `src/compiler/main.panack`; the tiny input is exactly
`main(): Void { print(42) }` followed by a newline. Use distinct output paths,
measure subprocess wall time, require successful status and compare all six
outputs of each workload. The one-off measurement helper and raw logs remain
external; no interpreter dependency or new production harness is introduced.

| Workload | Baseline samples (s) | Candidate samples (s) | Median change |
| --- | --- | --- | --- |
| Compiler source | 4.019560, 5.098041, 4.226154 | 4.542555, 4.205131, 4.300726 | 4.226154 → 4.300726s; +1.76% |
| Tiny legacy program | 0.031859, 0.032426, 0.036565 | 0.036646, 0.035602, 0.027375 | 0.032426 → 0.035602s; +3.176ms / +9.79% |

All outputs were byte-identical. Compiler output matches the candidate seed;
tiny-program SHA-256 is
`c67b2c08c5482dc52179d1b0569ac595641a51f1a3dffea79070a8edeb207a1d`.
Three-sample ranges overlap and OS cache state was uncontrolled. This is bounded,
noisy comparison evidence, not proof of no regression or a scaling result. These
individual compilations are not the full/focused validation workloads and do not
satisfy their 120s/15s budgets.

Proposed delivery disposition: accept this staged identity slice with the measured
seed growth and uncertain ordinary-compilation cost disclosed, while retaining
the GI#106 owner, unchanged targets/coverage and bounded next attribution action
above. Final canonical `make check` passed in 136s, including the unit and
functional suites, bootstrap checks, release smoke and quick-start. This exceeds
the 120s target and remains within the same open GI#106 disposition; it is not a
paired full-suite regression measurement. The subsequent changes are confined to
allowlisted informational delivery records and validated with `make docs`.

## Namespace bound function bodies — 2026-10-04

This proposed GI#198/P2 intermediate slice replaces the staged full-module raw
reference walk with a structural body representation and bounded identity-type
checks. Legacy input still skips the staged signature/body graph passes. Added
compiler code and seed size can nevertheless affect ordinary compilation and
bootstrap costs. The checked subset does not claim complete inference, guard
proofs, effects or emission; unsupported checks retain explicit deferred spans.
A fresh seed, focused public CLI regressions and canonical validation are required
before delivery acceptance. Final candidate timings are recorded separately from
the attribution observations below.

The GI#106 review trigger for this delivery was addressed with bounded additional
attribution on an isolated tracked `5241bb5` checkout. The seed was
`aa82e3d6114e66ab1515b9e39586b111da568d2b5454e2926953660a841cd625`
and native VM SHA-256 was
`d0b2bd45d05e89391e64bdfa586fb1ca58bcca186fdb2254e5c9e5a2df722934`.
With a precompiled `HARNESS_COMMAND` from `tests/runner/harness_command.panack`
and one cache-priming pass, three sequential `tests/unit/harness/runner.sh` samples passed in
9.047664, 9.116305 and 9.155647s. An external native fork/wait wrapper recorded
parent IDs and inclusive command wall times; its source and raw logs stayed
outside the repository, with no production instrumentation or interpreter added.

The failure corpus was the largest measured root subprocess: 4.680/4.662/4.719s.
Each sample made 138 direct CLI calls (55 check, 55 compile, 14 run, 14 disasm),
whose elapsed times summed to 4.251614/4.225311/4.281346s. The next largest root
was `cli_environment_files`, at 1.635/1.658/1.644s. Each whole runner sample had
249 CLI invocations including nesting; nested timings must not be summed as a
wall-time breakdown. Wrapper overhead and uncontrolled host caches limit this
attribution. These are neither budget samples nor a before/after comparison, and
they do not explain the complete 26.46s controlled focused baseline.

Source inspection identifies a repeated path: `driver.panack` prepares and loads
the project before distinguishing check from compile; failed checks return before
emission. `loader.panack` reconstructs state and loads bundled core on every
invocation. The observations do not separate startup, core loading, parsing and
checking, or establish which dominates.

Proposed disposition for review: retain the established 134.42s clean/full and
26.46s warm/focused baseline misses, unchanged 120s/15s targets and every safety
contract. The performance delivery owner retains GI#106. The next bounded
comparison separates startup/loading from checking for representative repeated
check/compile failures, identifying any reusable immutable cost before proposing
a cache. Preserve all public command statuses, diagnostics, artifact absence and
cleanup assertions. No optimisation is selected here; review that comparison and
candidate scope before the next affected compiler delivery. The body layer still
uses linear signature/declaration searches: small fixture coverage does not prove
large-graph scalability. Final candidate cost and bootstrap evidence must inform
merge approval, without claiming these attribution samples establish no regression.

Focused identity/binding coverage passes 279 assertions, including original-ID
qualified calls, same-spelled nominal rejection, lexical assignment reuse,
explicit nested generic substitution, Nat-to-Int and PureFn-to-Fn compatibility,
Void non-values, core-method target priority and deferred core-alias constructors.
Fresh compiler stages 2/3/4 agree at
`9944c75c33c7bbac4311190f198f82b3870e5ad7f12619f2bbecfa35ec80839e`.
The seed is 418,426 bytes versus 394,040: +24,386 bytes (about 6.19%). Standard-library
bytecode remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
with unchanged expected output. Size growth is not an attribution of latency.

The public CLI integration suite passes 103 assertions against the refreshed
seed, including check/run/compile rejection of incompatible nominal arguments at
the owning source position and absence of bytecode. The existing namespace
migration gate remains in every invocation.

The final candidate comparison used the same candidate source and native VM for
both seeds. Baseline revision was `00940c68f2756ca5e2da31df4ad5edb9e0ae1c5b`,
with the baseline seed and VM digests recorded above. Candidate source-manifest
SHA-256 was
`3a53300a9993762044f01ec6b38db38dd0ff93b1cff967dfcf017c4859c1081e`;
the manifest contains sorted repository-relative `src/**/*.panack` paths and
SHA-256 hashes. Candidate seed digest is recorded above. Source and binary pins
remained unchanged for both sets of measurements.

A monotonic host timer measured subprocess wall time for two workloads:
`src/compiler/main.panack` and a tiny legacy source containing exactly
`main(): Void { print(42) }` followed by a newline. Reproduce each invocation with
`PANACKELTY_STDLIB_PATH=src/stdlib` and separate output paths:

```sh
build/vm/panack-vm run "$seed" compile "$source" -o "$output"
```

The first set ran three sequential baseline/candidate pairs for each workload.
Its compiler median increase of 11.37% prompted one bounded confirmation set:
five pairs per workload, alternating pair order, starting candidate/baseline,
then baseline/candidate. No other builds ran concurrently. OS caches and other
host activity remained uncontrolled. All invocations succeeded; every output was
compared byte-for-byte, rather than treating timing success as correctness.

| Set / workload | Baseline samples (s) | Candidate samples (s) | Median change |
| --- | --- | --- | --- |
| Initial / compiler | 4.228602, 4.655732, 4.313250 | 5.519993, 4.672491, 4.803714 | 4.313250 → 4.803714s; +11.37% |
| Initial / tiny legacy | 0.029225, 0.031352, 0.035327 | 0.038955, 0.032519, 0.032430 | 31.352 → 32.519ms; +1.167ms |
| Confirmation / compiler | 4.852288, 4.333690, 5.164779, 6.196833, 5.900958 | 4.311501, 5.543759, 5.185563, 5.786047, 5.237086 | 5.164779 → 5.237086s; +1.40% |
| Confirmation / tiny legacy | 0.031481, 0.035283, 0.032383, 0.031975, 0.037358 | 0.038058, 0.037518, 0.036485, 0.032977, 0.036850 | 32.383 → 36.850ms; +4.467ms / +13.79% |

Both sets produced identical bytes for both workloads. Compiler output matches
the candidate seed; tiny-program SHA-256 is
`c67b2c08c5482dc52179d1b0569ac595641a51f1a3dffea79070a8edeb207a1d`.
Broad compiler ranges and conflicting median changes do not bound the regression
or establish no regression. The confirmation does not replace the initial signal.
These individual compilations do not satisfy or measure the 120s full / 15s
focused validation budgets. Raw measurement helpers and logs remain external.

Proposed candidate disposition: accept this bounded staged slice with the 6.19%
seed growth and uncertain ordinary-compilation cost explicitly disclosed. Retain
GI#106 ownership, unchanged targets and all coverage. The next startup/loading
versus checking comparison above must improve noise control before selecting a
reuse optimisation or claiming a latency result. Review that scope before the
next affected compiler delivery. Final canonical `make check` passed in 140s,
including unit and functional suites, bootstrap, release smoke and quick-start.
The 120s full-validation target remains breached under the same disposition;
this is not a paired full-suite regression measurement. Subsequent changes were
confined to this allowlisted informational record and passed `make docs`.
No further repetition of the noisy measurements is justified for this slice.

## Core website retirement validation — 2026-10-05

The website-retirement branch passed canonical `make check` with exit status 0.
The final reported workload took 140 seconds against the 120-second reference
budget. Functional acceptance reported 343 fixtures with zero failures and a
5-second phase; bootstrap took 14 seconds, release smoke 0 seconds and quick
start 1 second. These are observed phase timings, not a controlled before/after
comparison or evidence that website retirement caused the budget overrun.

Disposition: preserve every remaining native/package gate and accept this
bounded retirement change without claiming a performance improvement. The
existing [RM#123 performance record](../docs/roadmap/records/standing-performance-engineering--ongoing.md#rm-123) and
[GI#106 validation work](https://github.com/sproates/panackelty/issues/106)
retain the core validation maintainer as owner; the next controlled baseline
comparison should investigate the budget exceedance before asserting timing
acceptance. No optimization work or new performance guarantee is added here.
Focused CI routing, cancellation/result guards, partition dispatch and
conformance-equivalence regressions also passed. Website/browser validation has
moved to the website repository; native coverage is not replaced or skipped.

## Namespace ordinary expressions — 2026-10-05

This P2 checklist slice adds ordinary identity-type expression and
control-flow checking while namespace execution remains gated. It shares scalar
numeric result rules and string decoding/interpolation parsing with the legacy
checker/emitter rather than introducing a second spelling-based type model.
Ordinary legacy inputs skip the bound graph pass, but compiler/seed growth can
still affect compile and bootstrap cost. Focused evidence covers numeric
acceptance/rejection, lexical scopes, conditions/loops, interpolation identities,
Void non-values and propagation of deferred child checks. Known type evidence is
not proof/effect acceptance. Nat subtraction, guarded operations, mixed Rat/integer
branch joins and later-slice inference remain explicit obligations.

The existing GI#106 validation budget concerns and uncertain prior ordinary-
compilation cost remain open. Proposed disposition: assess this bounded compiler
change with fresh seed fixed points, canonical correctness validation and a
paired final candidate/baseline compile comparison, retaining the 120s full and
15s focused targets and all safety coverage. Do not infer cost neutrality from
skipping the staged pass, or attribute elapsed changes to source size alone.
The validation maintainer owns the next GI#106 action: a controlled external
experiment comparing startup-only, loader-only and full-check phases using the
same instrumented bytecode and identical loader/core inputs. Only subtract paired
costs after verifying phase boundaries and controlling instrumentation overhead
and host noise. Preserve every public failing-command status, diagnostic,
artifact-absence and cleanup assertion. Remove the external experimental harness
after retaining the evidence; no production profiler, cache or optimisation is
selected here. This phase experiment remains pending, not completed attribution.
The broader RM#134 investigation is outside this delivery.

Focused namespace coverage passes 344 assertions. The public CLI integration
suite passes 118 assertions against the refreshed seed, including source-owned
while/interpolation diagnostics and positive ordinary expressions still rejected
by the namespace migration gate, with no bytecode artifact. A complete functional
program checks rational/integer/decimal results, loops, repeated interpolation
and runtime short-circuiting around division-by-zero expressions. Its source-run
output matches both baseline and candidate seeds byte-for-byte, including the
existing `4.0` decimal representation.

Fresh compiler stages 2/3/4 agree at
`385edbaa8c5c537ddb128cfeb61d51ee0d16ca46d9dfc2e4242acc2e04266491`.
The seed is 430,101 bytes versus 418,426: +11,675 bytes (about 2.79%). The
standard-library artifact remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
with unchanged expected output. These fixed points establish bootstrap reproducibility for these inputs;
correctness is covered by the separate tests. They do not establish a latency bound.

The final paired comparison used macOS 26.5 arm64, the same candidate source and
VM, and the baseline seed from `fbb8270`:
`9944c75c33c7bbac4311190f198f82b3870e5ad7f12619f2bbecfa35ec80839e`.
VM SHA-256 was
`d0b2bd45d05e89391e64bdfa586fb1ca58bcca186fdb2254e5c9e5a2df722934`;
the sorted relative-path/source-digest manifest SHA-256 was
`7273f49ac00ae0c11e86c310bf58c80ac5e0b556abf16f5d75b87c6a0f8866a1`.
Candidate seed SHA-256 is recorded above. Both workloads used
`PANACKELTY_STDLIB_PATH=src/stdlib` and separate output files:

```sh
build/vm/panack-vm run "$seed" compile "$source" -o "$output"
```

Inputs were `src/compiler/main.panack` and a tiny source containing exactly
`main(): Void { print(42) }` followed by a newline. One predeclared baseline/
candidate warm-up pair per workload was excluded from medians; five measured
pairs then alternated order, starting candidate/baseline. The external harness
recorded monotonic wall time and child CPU time; all rows and outputs were
retained. No competing builds ran, but OS caches and unrelated host activity
remained uncontrolled. All outputs, including warm-ups, matched byte-for-byte:
compiler output matched the candidate seed, and tiny-output SHA-256 was
`c67b2c08c5482dc52179d1b0569ac595641a51f1a3dffea79070a8edeb207a1d`.

| Workload / measure | Baseline samples (s) | Candidate samples (s) | Median |
| --- | --- | --- | --- |
| Compiler wall | 5.665413, 4.822285, 4.975184, 5.294808, 5.282367 | 4.968326, 5.057569, 4.524919, 4.483809, 4.642352 | 5.282367 → 4.642352s; −12.12% |
| Compiler CPU | 5.657842, 4.813588, 4.968686, 5.288069, 5.275473 | 4.961559, 5.050766, 4.514637, 4.477574, 4.636104 | 5.275473 → 4.636104s; −12.12% |
| Tiny wall | 0.032055, 0.037356, 0.035791, 0.032686, 0.037077 | 0.033091, 0.038361, 0.032525, 0.031950, 0.036359 | 35.791 → 33.091ms; −7.54% |
| Tiny CPU | 0.031145, 0.036420, 0.034842, 0.031788, 0.036141 | 0.032174, 0.037443, 0.031493, 0.031060, 0.035414 | 34.842 → 32.174ms |

Warm-up wall/CPU seconds, baseline then candidate: compiler
4.661376/4.655615 then 4.874094/4.866922; tiny 0.032396/0.031134 then
0.037122/0.036174. Measured ranges overlap. Lower observed medians are not proof
of an improvement, absence of all regressions or attribution to the shared
helpers. This comparison is not the full/focused validation workload and cannot
satisfy its 120s/15s budgets. The 2.79% seed growth and uncertain broader cost
remain disclosed. Proposed disposition: accept this bounded internal slice
with passing canonical validation, preserving GI#106 ownership and the pending
phase comparison above; no additional benchmark repetition or optimisation is
selected from this noisy sample.

Canonical `make check` passed for this source and seed in 142s (unit 96s,
functional 5s, bootstrap 16s). The final clean host-access run after handover
updates also passes in 146s (unit 100s, functional 5s, bootstrap 15s). A preceding
sandboxed run failed native host/socket tests; the host-access rerun passes those
same tests without source changes. The full 120s target remains missed; the aggregate
unit phase is not a focused incremental sample and is not assessed against 15s.
The budget concern remains open under the owned disposition above.

## Bounded startup/loading/checking phase comparison — 2026-10-05

The GI#106 phase follow-up uses base commit `1ffd023`, before aggregate/inference changes. One external compiler artifact has two environment-selected exits: startup exits in main before the driver; loader exits after recursively loading/parsing the bundled core and entry modules, before constructing combined-program indexes, cross-module signature/body checking, name resolution, type checking and effects. The loader phase includes per-module binding collection/diagnostics, namespace execution-gate diagnostics, core reparse/internalization and legacy lowering; it is not pure file I/O or parsing. Full mode uses the original driver/check path. The loader exit returns loader diagnostics through the same driver; it constructs an empty unused Program. Startup prints the same small success output. Exit/return and diagnostic-rendering cost make phase differences approximations, not exact internal timers. No product source or permanent profiler was changed.

Commands are `PANACK_PHASE=MODE PANACKELTY_STDLIB_PATH=ABS_STDLIB panack-vm run INSTRUMENTED.bc check SOURCE`, with MODE startup/loader/full. Control uses the unchanged base seed. Fixtures: `spans/binary.panack`, `spans/imported.panack`, `namespaces/body_identity.panack`, `namespaces/expression_valid.panack`, `imports/import_cycles_are_rejected-1/first.panack` under `tests/fixtures/compiler_contracts`, plus `main(): Void { print(42) }` with final newline. These six cases deliberately cover ordinary/imported checking errors, nominal identity rejection, the namespace gate, import failure and a valid tiny program. This is a bounded representative sample, not the full 138-command corpus. All measured full/control exit statuses match per fixture. The harness retained and asserted stdout/stderr equality for each fixture in the final round only; earlier stream outputs were overwritten, so their equality is not claimed. Only check commands ran; no compiler outputs or test assertions were removed.

Same VM and loader/core inputs for all phases. macOS 26.5 arm64; one warm-up round excluded, then eight measured rounds rotating/reversing mode order. Each round sums six sequential subprocesses per mode; no competing builds. Monotonic wall and child CPU times recorded. OS caches and unrelated host activity uncontrolled.

| Six-command aggregate | Median wall | Median CPU |
| --- | ---: | ---: |
| Startup | 37.765ms | 31.798ms |
| Loader | 146.463ms | 139.678ms |
| Full | 174.557ms | 166.938ms |
| Uninstrumented control | 172.879ms | 166.225ms |

Paired-round wall differences: loader minus startup median 108.342ms (101.559–118.480ms); full minus loader median 27.303ms (16.357–48.926ms). Instrumented full minus control median 1.100ms, range −14.715 to 17.984ms: no stable instrumentation penalty is bounded by this noisy sample. The larger loading difference is consistent across sampled rounds, supporting loader-pipeline work as a candidate to study in this sample, but not an exact causal allocation, full-corpus extrapolation or authorization to implement caching/reuse. Checking differences are less stable. Per-command startup still includes process creation, bytecode reading/verification and VM initialization.

The phase-comparison prerequisite has evidence now. Proposed next GI#106 action for the validation maintainer is to select a bounded loader/core reuse feasibility assessment with immutable-source identity, diagnostic and failure isolation, before implementing any reuse. Required public failing-command statuses, diagnostics, artifact absence and cleanup contracts remain unchanged. This does not establish compliance with 120s full/15s focused targets or close GI#106.

Provenance: base seed SHA-256 `385edbaa8c5c537ddb128cfeb61d51ee0d16ca46d9dfc2e4242acc2e04266491`; instrumented SHA-256 `c8b28c3e695008b188815ec120c1b6a966312eff49a3a5a30d2146ea26c4b3d6`; VM SHA-256 `d0b2bd45d05e89391e64bdfa586fb1ca58bcca186fdb2254e5c9e5a2df722934`.

## Namespace aggregates, patterns and inference — 2026-10-05

This P2 slice extends internal identity checking without enabling namespace
execution. Focused tests pass 465 assertions covering constructor and function
inference, aliases and same-spelled nominal origins, contextual empty collections,
field/payload types and match exhaustiveness. Adversarial cases retain constraints
across separate uses of a shared match payload, reject recursive evidence and
prevent unresolved inferred locals borrowing later evidence despite unrelated
proof deferrals. Discarded incomplete evidence stays explicitly deferred.
The complete `aggregate_inference` program preserves constructor/array/match and
generic behavior through public source and saved-bytecode execution.

Fresh compiler stages 2/3/4 agree at
`223d479b7d81348f086ccae9a4a6b2d0740c49d3c4a772ec4948645ff7a5b31d`.
The seed grows from 430,101 to 459,830 bytes (+29,729; about 6.91%). The
standard-library artifact remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
with identical output. Fixed points establish reproducibility, not performance.

The GI#106 phase comparison above satisfies the preceding delivery's measurement
prerequisite. Targets and unresolved full/focused budget concerns remain. Proposed
disposition: accept this bounded internal compiler slice with seed growth and the
open budget concern disclosed. The validation maintainer owns a bounded loader/core
reuse feasibility assessment as the next candidate for explicit selection; review
that selection before the next affected compiler delivery. No cache or optimization
is started here; preserve all failing-command and artifact-cleanup assertions.

Final clean host `make check` passed after all source, test and seed changes in
152s: unit 105s, functional 4s, bootstrap 17s, release smoke 1s and quick start
0s. The 465 namespace and 145 public CLI assertions passed, along with the
complete source/bytecode functional corpus and fresh fixed-point checks. The
120s full-check and 15s unit targets remain missed; neither target nor coverage
is relaxed. Only allowlisted evidence documentation changed afterwards and
passed `make docs`. Paired candidate/baseline results follow.

Paired compilation uses macOS 26.5 arm64, candidate source and the same native
VM. Baseline is `1ffd023e000ce6968a5098c9b1fa82404750f7e6`, seed
`385edbaa8c5c537ddb128cfeb61d51ee0d16ca46d9dfc2e4242acc2e04266491`;
candidate seed is the final fixed point above. VM SHA-256 is
`d0b2bd45d05e89391e64bdfa586fb1ca58bcca186fdb2254e5c9e5a2df722934`;
the sorted source-path/digest manifest SHA-256 is
`003627a9bd7230cc9abafee4683ff25c615e9a54bc697907921683af3c877cc5`.
Commands compile `src/compiler/main.panack` and a tiny input consisting of exactly
`main(): Void { print(42) }` followed by a newline:

```sh
PANACKELTY_STDLIB_PATH=src/stdlib build/vm/panack-vm run "$seed" compile "$source" -o "$output"
```

One predeclared warm-up pair per workload was excluded, followed by five measured
pairs alternating baseline/candidate order. All outputs, including warm-ups,
match byte-for-byte: compiler output is the candidate fixed point; tiny output
SHA-256 is `c67b2c08c5482dc52179d1b0569ac595641a51f1a3dffea79070a8edeb207a1d`.
No competing builds ran. OS caches and unrelated host activity remained
uncontrolled. The external harness retained wall and child CPU times and outputs.

| Workload / measure | Baseline samples (s) | Candidate samples (s) | Median (s) |
| --- | --- | --- | --- |
| Compiler wall | 4.980584, 4.908741, 4.959563, 5.060841, 4.930427 | 5.056954, 5.344630, 5.016802, 5.155718, 5.174707 | 4.959563 → 5.155718 |
| Compiler cpu | 4.974149, 4.902349, 4.953095, 5.054527, 4.924174 | 5.051269, 5.337954, 5.010337, 5.149063, 5.168093 | 4.953095 → 5.149063 |
| Tiny wall | 0.035728, 0.037976, 0.033714, 0.038419, 0.032936 | 0.037232, 0.040073, 0.037011, 0.030710, 0.037074 | 0.035728 → 0.037074 |
| Tiny cpu | 0.034705, 0.036808, 0.032748, 0.037526, 0.031822 | 0.036143, 0.039008, 0.035961, 0.029701, 0.036169 | 0.034705 → 0.036143 |

Warm-up wall/CPU seconds, baseline then candidate: compiler 4.809995/4.803204, then 5.081735/5.075490. tiny 0.029533/0.028376, then 0.033997/0.032885.

The final compiler wall median increases 3.96% (about 196ms), and every measured
compiler pair is slower for the candidate. Tiny wall median increases 3.77%
(about 1.346ms). Ranges overlap and host/cache noise remains uncontrolled, but
that does not dismiss the consistent compiler pairs: this is a possible roughly
4% compilation regression, not evidence of cost neutrality. No runtime, memory,
full-corpus or 120s/15s validation-budget conclusion follows from these workloads.

Proposed disposition: explicitly accept the possible compilation cost and 6.91%
seed growth for the added identity/inference checking, with the existing budget
concern still open. The validation maintainer retains GI#106; the next candidate
is a bounded loader/core reuse feasibility assessment that preserves source
identity and diagnostic/failure isolation. Review that selection and recheck this final-versus-base compilation cost
before the next affected compiler delivery. The earlier loader-phase experiment
does not attribute or explain this increase. This is a disclosed trade-off for
merge approval, not a waived target or authorization to implement optimization.

## SC2 executable-source inventory, 2026-10-05

The opt-in inventory traverses original module syntax and captures exact compiler,
source and generated bytecode identity; it adds no VM counters or execution hooks.
The seed grows from 459,830 to 472,413 bytes (12,583 bytes, about 2.74%). Its final
fixed-point SHA-256 is `f4f210551ca1e6d1ed960d5e1fe668de9235e04c75e63a89de60625c4368bb2b`.
The standard-library artifact remains byte-identical at SHA-256
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.

A five-pair Linux workspace probe uses the same VM/current standard library and
`tests/fixtures/compiler_contracts/source_inventory/main.panack`, compiling with
the seed from base `15a5a75cb242e258136500bbb8ba33a315496e70`, then the candidate,
then creating an inventory. No competing validation build ran during this final
probe. No warm-up was excluded; order was baseline then candidate, so cache/order
bias and unrelated host noise remain possible. Every pair produces the same
522-byte application artifact. The single-root inventory is 502,422 bytes, mostly
the exact compiler snapshot; this is an opt-in metadata/storage cost.

| Workload | Five wall samples (seconds) | Median |
| --- | --- | ---: |
| Prior ordinary compilation | 0.1389, 0.1058, 0.1086, 0.1135, 0.1003 | 0.1086s |
| New ordinary compilation | 0.1134, 0.1199, 0.1196, 0.1244, 0.1241 | 0.1199s |
| New inventory generation | 0.1746, 0.1779, 0.1796, 0.1727, 0.2402 | 0.1779s |

The observed ordinary-compile median is 11.3ms (10.4%) higher, with four of five
candidate pairs slower. This is a possible compilation cost, not cost neutrality;
the small sample and uncontrolled cache/order effects cannot establish its size
on larger workloads. No runtime/RSS/full-compiler-workload conclusion follows.
Disposition: accept this disclosed small absolute compile cost, opt-in metadata
cost and seed growth for the source inventory. Preserve the validation/performance
concern under GI#106; no target, timeout or assertion is relaxed.

All 22 literal inventory unit checks and 24 public-command checks pass on the
final source/seed. The final unit probe build took 18s, execution 1s; CLI build
1s, execution 8s. Earlier CLI execution took 94s before removing redundant hosted
decoding of the already VM-verified running compiler. Exact compiler-byte capture
and all malformed/stale/forged inventory comparisons remain. Final review also
replaced a one-byte-short outer-size estimate with the actual marker length;
the filesystem cap already rejected over-limit writes, and compiler accounting
now matches it exactly. The established seed-refresh fixed-point and stdlib
checks pass on this revision.

An exploratory single-worker canonical check passed in 677s (unit 526s,
functional 31s, bootstrap 86s, release smoke/quick start 1s each). A subsequent
local canonical run failed in `runner_smoke` after 476s; an isolated reproduction
confirmed its existing 90-second child-process timeout. The failure is disclosed,
not reclassified as a passing canonical run. Earlier checks overlapped development;
these observations are not a controlled full-check performance comparison.
The delivery PR records final hosted Linux/macOS, sanitizer, bootstrap and package
results as the merge gate. The local timeout remains a validation limitation;
the 120s full-check, 15s focused and 60s bootstrap targets remain unchanged.

## SC3 / GI#131 single-execution source coverage — 2026-10-05

The runtime collector and compiler source probes implement SC3, retaining
bytecode v9 and the SC2 inventory envelope. Validation includes 18 literal raw
reader/source-state assertions, 39 production CLI assertions, native dispatcher contracts
(including pending print/typed read and equal-destination branches), and the
native allocation-failure sweep (1,962 injected failures including coverage).
The fresh compiler fixed point is 490,571 bytes, SHA-256
`c43f1c02341005fa8935861834ccc6b24c6a42ccd36d534a8ed9aa4e650d2cc8`;
the standard-library fixed point remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.

A controlled 500,000-iteration Nat loop compared the `761f7cf` parent native VM,
coverage-disabled candidate and coverage-enabled candidate on the same bytecode.
After two warm-up rounds, ten samples per configuration rotated execution order:
parent median 185.5 ms (167.4–231.2), disabled 188.2 ms (174.3–301.8), enabled
206.0 ms (187.5–255.5). Disabled median difference is +1.4%; enabled is +9.5%
versus disabled. Scheduling variability prevents a precise regression claim.
The fork/wait4 peak-RSS reading was 7,108 KiB for all three; the inherited harness
floor masks small differences, so it is not evidence of zero allocation cost.
The deterministic collector allocation is 32 bytes per instruction plus 8 bytes plus `sizeof(size_t)` per
function and a header; frames add 24 bytes on this 64-bit build.
Counters are capped at 262,144 cells and the entire raw record at 16 MiB.

A separate alternating-order ten-sample compiler comparison used the same native
VM and fixture source with the parent versus refreshed seed. Median compile time
was 106.5 ms versus 116.5 ms (+9.4%, +10.0 ms). Ordinary fixture bytecode was
identical. The seed grows 3.84%. This small-fixture cost is disclosed and accepted
for the source-probe contract; it is not a compiler throughput improvement or a
resolution of GI#106. The dispatcher avoids child-gap name checks when coverage
is disabled. Measurements precede that final disabled-path guard, so do not
claim a quantified benefit from the guard.

Collection remains explicitly single-execution: nested contexts mark a gap;
killed/native process-exit records lack a completed footer; the reporter refuses
them. No suite denominator, baseline, universal target or source percentage is
published. SC4 and SC5 own complete aggregation and publication respectively.

Exploratory full checks during implementation were rejected by the probe-input
change guard and an intentionally failing loop-entry fixture before its seed
refresh. Those superseded runs are not final acceptance evidence. The added
loop fixture fails against the prior reporter and is required to pass with
control-flow entry counting; missing source probes retain unavailable line state.


## SC4 / GI#131 registered coverage sessions — 2026-10-05

SC4 / RM#139 contributes 20 programme percentage points on integration (55% →
75%, unchanged SC-1 weights). It adds native execution-tree admission and strict
aggregation, not a measured suite baseline. SC5 remains responsible for baseline
scope and publication.

The collector writes fresh expected/claimed execution tickets, session-bound raw
records, parent child counts and a locked cross-process budget. Exact artifact
registries and local compiler/source/inventory replay prevent mixed identities;
missing/killed/cancelled/nonparticipating collectors block a complete report.
Registered task and server contexts own their counters; async completion remains
inside its original execution. The fixture runner refuses cached transcripts
when session collection is active. See `docs/reference/SOURCE_COVERAGE.md` for supported
native scope, ownership and bounded failure states.

Focused acceptance includes 37 raw-reader/indexed-source/aggregation checks and
39 unchanged SC3 CLI checks. The SC4 session CLI adds 40 checks for exact totals,
subprocesses, complete child deletion, stale/replayed/malformed records, traps,
killed claimed collectors and transcript reuse. Native tests cover task ancestry,
cancellation, exclusive claims and separate server handler counts under slot
reuse; the allocation corpus checks 1,987 injected failures. Final frozen-run
results and hosted acceptance are recorded in the delivery PR.

The fresh compiler stages agree at SHA-256
`253f3d9d6c956aca9729c29515b534ac89840a30e061a66859778ac459a96868`.
The seed is 504,999 bytes, +2.94% against SC3's 490,571 bytes. The standard-library
artifact remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
Bytecode v9 and the SC3 raw format are unchanged. The browser-runtime dependency
bundle includes both coverage modules and headers; native sessions are unavailable
on WASI.

A compiler-sized report exposed repeated sorting and instruction/probe scans in
the SC3 renderer. The SC4 renderer indexes function metadata, source probes and
incoming control-flow edges once, and joins output as a balanced tree. Literal
entry/completion/branch fixtures remain unchanged. An earlier large-report run
was stopped without accepting a result; small-fixture output after the first
indexing step was byte-for-byte identical. The reproducible larger acceptance
command is `make source-coverage-session-smoke`; it collects the real compiler
as a nested VM and checks one `compiler_main` / `run_compiler_command` entry and
zero hits for the unused aggregation command.

Controlled loop comparison: same 500,000-iteration Nat-loop bytecode, native C
`-O2`, 10 measured process launches after 2 warmups per mode, rotating parent,
disabled candidate and enabled session order. Parent is SC3 commit
`761347062d0ee732ec45fe7b1bd8c0f2eea98ad9`; all three produce identical stdout,
exit status and stderr.

| Mode | Median | Observed range |
|---|---:|---:|
| Parent native VM | 178.82 ms | 155.20–383.58 ms |
| Candidate, collection disabled | 187.52 ms | 166.81–291.44 ms |
| Candidate, fresh session directory and record | 206.95 ms | 195.51–267.14 ms |

The enabled median is +10.36% versus disabled; disabled is +4.87% versus parent.
The wide overlap and outliers limit causal interpretation; these are bounded
observations, not a precise performance guarantee. No collector, registry or
session-file allocation occurs on the disabled path. Enabled costs include
per-execution counters, immutable identity blobs, ticket files and record writes;
the full tree is capped at 4,096 executions / 256 MiB of record data. No RSS
reduction or zero memory overhead is claimed. GI#106 remains open and no existing
validation timeout, assertion or budget is weakened.

Final focused runs passed all **116** checks (37 + 39 + 40), native contracts and
1,987 allocation-failure cases. The real nested-compiler acceptance target passed
in **193.977s wall / 192.704s user / 1.115s system** in this workspace while other
focused validation was running. That is a larger opt-in fixture, not a new fast
unit gate or an isolated performance comparison; compiler-sized reporting still
has material cost. The earlier unindexed large-report experiment was interrupted
without an accepted result. No comparative speedup percentage is inferred.

### SC4 integration investigation

The first full local single-worker `make check` failed at the nested
`runner_smoke` oracle after 633 seconds. The oracle cleanup printed stderr but
deleted stdout, where the Panackelty test runner reports its failure reason.
That original reason cannot be recovered from the retained log. The harness now
prints execution stdout and the exit status before cleanup; an injected exit-7
runner report verifies both survive. Successful oracle output is unchanged.

With that diagnostic fix, the complete local check passed in 446 seconds; the
nested runner took 84 seconds against its unchanged 90-second deadline. A further
isolated repeat passed in 85 seconds. Deadline sensitivity is a plausible cause,
not a confirmed classification of the original failure. No timeout or assertion
was relaxed and the original run is not counted as a pass.

The initial hosted macOS compiler job also rejected the new nonparticipating
process fixture. Its combined assertion hid whether execution or aggregation
failed, and it assumed `/bin/true`. The fixture now explicitly runs `/bin/sh -c
'exit 0'` and checks successful execution separately from unavailable coverage.
This increases session CLI assertions from 40 to 41 (117 focused coverage checks
in total). Final cross-platform CI is required for the corrected fixture.

### SC4 smoke-test timing follow-up

A normal two-worker runtime run passed with the nested runner at 82s. A temporary
diagnostic runner timed 342 subprocess operations totalling 84.071s while all
343 assertions passed. The largest operation rebuilt the compiler in 19.334s;
the source/bytecode explanation fixtures used 7.008s and 6.589s. This establishes
healthy work near the 90s aggregate deadline, not a reproduced classification of
the original discarded failure. The outer suite deadline also equals the allowed
deadline of its single compiler-source fixture. Tracing through ptrace was
unavailable in the local execution environment; the diagnostic copy changed no
tracked test source or production timeout.

Runtime function lookup scanned every name even after verification proved the
function table canonically sorted. Verified programs now use binary search;
unverified objects keep linear lookup. Verification clears the flag before
checking and only enables it on success, including when a previously verified
object is checked again. The flag is in-memory metadata, not a bytecode change.
Native tests cover every position, missing keys before/between/after entries,
and failed re-verification of an unsorted table followed by linear lookup.

A controlled full compiler build took 20.507s on the preceding VM and 16.707s on
the candidate, with byte-identical generated artifacts. The unchanged complete
runner passed in 68s with the candidate, compared with 82/84/85s before it. These
are local observations rather than a platform-wide performance guarantee. Native
contracts and all 1,987 allocation-failure cases pass. The existing 90s timeout,
all 343 runner assertions, and the bytecode/compiler seed remain unchanged.
The improvement addresses observed runtime cost and narrow timeout margin;
it does not claim to recover the original lost diagnostic or close GI#106.

## P2 slice 6b ordinary-body emission — 2026-10-08

The cross-module emission fixture now gives each same-spelled imported
`indirect_value` a checked body with a mutable accumulator, array collection,
`for` loop, arithmetic, equality branch and returned tail value. Source execution
and saved bytecode continue to produce exactly `43` and `44`. Compiler unit tests
also verify identity emission rejects both deferred and invalid function bodies.
The namespace path already lowered these constructs through the checked-body
adapter; this delivery adds acceptance coverage and changes no compiler or VM
implementation. It does not enable public namespace execution or complete slice 6.

### Matched validation and performance assessment

Both clean canonical checks ran on the same macOS 26.5 arm64 workstation, after
`make clean`, with host access and no competing build. The base is merged `next`
revision `d5dd68ab3f1fcea76be9499f049eeb2a72ac0d91`; the candidate adds only
fixture, unit-test and documentation coverage.

| Revision | Command | Result | Functional phase |
| --- | --- | ---: | ---: |
| Base `d5dd68a` | `/usr/bin/time -p make check` | 202.23s real; `make check` reported 202s | 4s |
| 6b candidate | `/usr/bin/time -p make check` | 204.08s real; `make check` reported 205s | 5s |

The observed difference is +1.85s (about 0.9%) in one clean run per revision.
OS caches and unrelated machine activity were not controlled; this pair does not
establish causation or a stable regression. Both full runs pass, and both exceed
the unchanged 120s target. The candidate focused `make check-compiler` passes in
84.89s against 15s; there is no matched base focused run here, so this is not a
comparative result. The implementation change is test-only, so no compiler or VM
runtime impact is expected. No latency improvement or cost neutrality is claimed.

A sandboxed baseline attempt failed in `unit-runtime`; the same isolated target
passed with host access, and the clean base and candidate `make check` runs above
both passed with host access. The sandboxed attempt is excluded from the comparison.

Keep all coverage and the 120s/15s targets. GI#106 retains ownership of the
standing validation-budget concern; revisit it if a later gate changes compiler
implementation. This bounded evidence-only delivery selects no optimization and
makes no performance claim about compiler execution, memory or runtime behavior.
Website impact: none; executable namespace syntax remains gated, so no published
feature claim changes.

## P2 slice 6d proof and effect emission — 2026-10-08

The same-spelled imported `positive` predicates remain attached to their
originating guarded types, while local inline proofs permit checked conversion
and arithmetic. Source and saved-v9 execution assert exact results for both
modules. Existing namespace body tests cover pure/effect boundaries, invalid
and deferred emission, and mutation invalidation. The async fixture awaits
identically named imported `fetch` functions through async wrappers, asserts
their distinct values in an async entry point, and passes source and saved-v9
execution. The identity-bound emitter tests also inspect both retained async
flags and their qualified awaited targets.

This exposed a narrow checked-body gap: the internal `()` expression was not
bound as a value, which kept async `main(): Unit` incomplete for identity
emission. The body checker now recognizes that internal zero-argument call as
`Unit`; it preserves the existing fail-closed rules for all other incomplete
bodies. Bytecode v9, the bootstrap seed and the public namespace execution gate
are unchanged. Source loading, source-map/explain/locate migration, seed
cutover and native/browser namespace acceptance remain open.

The local focused `make -j1 check-compiler` passed all 207 tests in 85s against
the unchanged 15s budget. The full host-access `make -j1 check` completed in
128s against its unchanged 120s budget. An earlier focused run on this working
slice before the Unit fix took 86s; the prior 6c full-check observation was
135s. These are separate single runs, not a controlled matched base/candidate
pair, so they do not establish causation or regression. The known validation
budget concern remains assigned to GI#106; the next action is its existing
owned compiler-delivery comparison/remediation review. No timeout, assertion or
budget was weakened, and no compiler/runtime speedup or cost-neutrality claim is
made. Website impact: none; executable namespace syntax remains gated, so no
published feature claim changes.

## P2 slice 6c aggregate and pattern emission — 2026-10-08

The cross-module fixture constructs same-spelled generic `Item` and `Envelope`
records in both imported modules, nests each inside a same-spelled
`Outcome.Finished` payload, reads the nested fields and matches each variant.
The module-emission unit test now asserts that both `Item` and `Envelope` record
symbols, both `Outcome` enum symbols, and both `Finished` variant symbols remain
distinct. `compiler_driver` asserts exact source and saved-v9 output
(`41`, `42`, `43`, `44`, `41`, `42`). This closes bounded 6c acceptance
evidence without changing compiler or VM source; proof/effect emission and later
loading gates remain open. The focused `make -j1 check-compiler` passed 207 tests
with zero failures in 87s against the 15s budget. The full host-access
`make -j1 check` passed in 135s against the 120s budget. These are single-run
observations, not a matched comparison; this delivery changes tests and progress
documentation only, so they do not attribute the overruns to 6c. The preceding
6b matched pair remains the latest comparative compiler-performance evidence.

## P2 slice 6e standalone source loading — 2026-10-08

`compiler_driver.panack` now exercises the staged compiler's command-line loading
path. The existing two-module identity fixture has distinct `main` functions in
both imported modules; its exact source output confirms only the entry module's
`main` launches. New CLI checks reject a quoted `..` import during check and
compile, reject a symlink import during run, and verify rejected compilation
does not publish bytecode. Existing loader tests continue to cover root-relative
and toolchain resolution. The loader and staged CLI integration were already
implemented, so this delivery adds end-to-end acceptance evidence without
changing compiler or VM source.

The checked-in bootstrap seed still rejects namespace syntax. The tests use the
source-built stage-2 compiler, so this gate does not publish namespace support or
remove the migration gate; seed/source cutover and full platform acceptance
remain in slice 8. Saved-bytecode loading and core/bootstrap acceptance remain
the later 6f and 6g gates.

The focused compiler suite passed all 207 tests in 86s against its unchanged
15s budget. Host-access `make -j1 check` completed with no reported test
failures in 132s against the unchanged 120s budget. The preceding 6d observations
were 85s and 128s respectively; these are separate single runs, not a controlled
matched comparison. This delivery adds a few CLI subprocess checks but changes
no compiler or VM implementation, so the timings do not establish that the tests
caused the observed difference. Retain the existing GI#106 validation-budget
follow-up and all coverage; no timeouts, assertions or budgets were changed.
Website impact: none; the checked-in seed's namespace gate and published feature
claims are unchanged.

## P2 slice 6f standalone saved-bytecode loading — 2026-10-08

`compiler_driver.panack` now builds a temporary two-module source project whose
imported modules define same-named `answer` and `main` functions. The staged
compiler compiles the selected entry to a saved artifact; the test removes the
entry and both imported source files, verifies they are absent, then asks the
compiler to validate and execute only the artifact. Validation succeeds and
execution prints exactly `11` and `22`; the imported `main` functions' sentinel
outputs (`991` and `992`) do not appear. This demonstrates that the v9 artifact
preserves the imported identities and selected entry behavior without source
files at run time, so no bytecode format change is needed for this gate.

The checked-in bootstrap seed still rejects namespace syntax. This acceptance
test runs with the staged source-built compiler; it does not enable public
namespace execution or complete the core/bootstrap staging, source-map,
explain/locate, coordinated cutover or platform acceptance gates. Slice 6g and
slices 7–8 remain open. Website impact: none; the public execution gate and
published feature claims are unchanged.

The direct namespace driver run passed all 26 assertions with zero failures.
`make -j1 check-compiler` passed all 207 tests in 86s against the unchanged 15s
budget. Host-access `make -j1 check` passed with no test failures in 133s against
the unchanged 120s budget. `make docs` and `git diff --check` passed. These are
single-run observations rather than a matched performance comparison. This is
test and progress-record work only: compiler, VM, serialized format and bytecode
version remain unchanged. Retain the GI#106 validation-budget follow-up; this
evidence makes no performance claim and does not relax any target or test.

## P2 slice 6g core loading and bootstrap staging — 2026-10-08

`compiler_driver.panack` now exercises the explicit
`PANACKELTY_BOOTSTRAP_ROOT` with a temporary root-level entry importing a
compiler submodule. Both modules use the automatically loaded core `Option`
type; source execution and saved-v9 execution print exactly `61`, while the
imported module's sentinel `main` remains uncalled. The test also rejects a
quoted import above the configured root and a symlink into an outside file,
and confirms the rejected compile leaves no artifact. Its cleanup removes the
entry, compiler module, symlink, output artifacts and temporary directories;
the test workspace's empty-directory removal is the final cleanup assertion.
This tests the existing staged loading path without changing compiler or VM
implementation.

The stage-2 compiler used here was itself produced by the repository bootstrap.
The canonical bootstrap/seed-refresh checks remain part of `make check`; they
continue to compare compiler fixed points and clean their refresh lock. The
checked-in namespace-incompatible seed, public namespace execution gate and
slice-8 fixed-point/platform obligations remain unchanged. Source-map,
explain/locate and coordinated seed migration remain later work. Website impact:
none.

The direct namespace compiler-driver run passed all 34 assertions with zero
failures. `make -j1 check-compiler` passed all 207 tests in 86s against the
unchanged 15s budget. Host-access `make -j1 check` passed with no test failures
in 132s against the unchanged 120s budget; the real seed-refresh fixed-point
checks passed and left no refresh lock. `make docs` and `git diff --check` passed.
These are single-run observations, not a matched performance comparison. GI#106
retains the validation-budget follow-up; no budget, timeout or assertion has
been relaxed.

## P2 slice 6 integrated acceptance coverage — 2026-10-08

The slice-6 audit found strong focused evidence for all seven gates, but no one
supported staged-root path exercised the full checked subset through both source
and saved-bytecode loading. `compiler_driver.panack` now assembles that path in a
temporary root: callable and ordinary-body emission, same-spelled generic
aggregates and patterns, guard proofs, async calls/await, and implicit core
`Option` identity across imported modules. It checks and runs the source, compiles
it, removes every source file, then checks and runs the saved v9 artifact. Pure
assertions verify each value; imported `main` sentinels ensure only the selected
entry runs. Existing parent-root and symlink rejection/no-artifact checks remain.

The focused compiler-driver probe passed all 37 assertions. Canonical `make
check` passed all suites, including the integrated source/bytecode path and seed
fixed points, in 198s against the unchanged 120s target (functional 5s,
bootstrap 18s). `make docs` and whitespace/local-link validation passed. The first
standalone `make functional` attempt stopped in its TCP setup at the existing
loopback bind assertion; the full canonical run subsequently passed its
functional phase. The 198s result is within the previously observed noisy
195–204s slice-6 range and is not a controlled timing comparison; this delivery
changes tests and documents only, so it establishes no causal timing effect.
Retain all coverage and budgets under GI#106. The public namespace execution
gate, checked-in seed, and slice-7/8 acceptance remain unchanged. Website impact:
none.


## Namespace-capable stage-1 seed for Slice 8 — 2026-10-08

The checked-in v9 seed from `e9bca79` rejects the namespace-emission acceptance
fixture with the existing migration-pending diagnostic. Building stage 2 from
the current compiler sources using that seed succeeds on the same program, with
exact output `41, 42, 43, 44, 41, 42, 44, 45, 51, 52`. This establishes that
the current compiler source contains the required namespace path while the
checked-in seed had not yet been refreshed to it.

`make regenerate-seed` passed. The stage-2, stage-3 and stage-4 compiler SHA-256
values were all
`028efbbb55abaf91d191e0b3b51e10354e15b34e3d8af090a0b7554b7c01e5ae`; the
standard-library conformance artifact digest was
`8b78b9722d18fb973a5d9da88d1a5df4c65f2703a7745d7160157445f9791af4`. The
refreshed checked-in seed then passed the explicit `project/left` and
`project/right` imports, source check/run, compilation, bytecode verification and
execution after every source file was removed. The new
`tests/namespace_seed.sh` makes that direct stage-1 acceptance part of
`make bootstrap-check`.

## Slice 8 text-intrinsic bootstrap prerequisite — 2026-10-08

The staged identity checker previously deferred text-core calls used by the
lexer. It now checks arity and argument types for `is_digit`, `is_letter`,
`is_whitespace`, `starts_with_at` and `slice`, with focused positive and failure
coverage in `tests/runner/compiler_module_bindings_unit.panack` (607 assertions,
0 failures). The refreshed checked-in v9 seed is
`fd542e146ef06363deb54ea0cd9a1b60886080c44f9e12cdcdb40d73b1684bde`; the
standard-library fixed-point digest remains
`8b78b9722d18fb973a5d9da88d1a5df4c65f2703a7745d7160157445f9791af4`.
`make bootstrap-check` passed with compiler stages 2/3 and standard-library
stages 1/2/3 agreeing, seed refresh idempotent, and namespace source/saved-v9
acceptance passing. The initial canonical check passed in 209s before the
checked-in seed refresh (functional 6s, bootstrap 21s). After the refresh, the
final-tree `make check` passed in 205s (functional 4s, bootstrap 20s,
release-smoke 0s, quick-start 1s), above the unchanged 120s target. These local
observations do not establish regression or cause. Keep the existing GI#106/RM#123
performance disposition and next action unchanged.

The first Linux compiler-package run for PR #357 exposed that the isolated native
tool `PATH` omitted `ls`, which `tests/unit/harness/bootstrap.sh` requires. Its
setup failed and caused timeout and follow-on failures in the incremental corpus
and direct-driver probe. `tests/without_interpreter.sh` now includes `ls` in its
allowlist. The exact local route `make check-no-interpreter CI_SUITE=compiler`
passed, including both previously failing probes. Canonical `make check` also
passed in 146s against the unchanged 120s budget; this one-off local timing does
not establish a compiler performance regression, and the change has no compiler
or runtime impact. The hosted PR rerun remains the merge gate.

This is a compiler bootstrap prerequisite only. It does not migrate compiler or
standard-library source imports, remove the legacy flat loader, or earn Slice 8
completion credit. There is no runtime/VM behavior or website impact.

## Slice 8 compiler leaf namespace migration — 2026-10-09

`src/compiler/types.panack` now explicitly exports its source-position, token,
and diagnostic API. `src/compiler/lexer.panack` selectively imports those
declarations and token variants, then publicly re-exports the types required by
its `lex` and `lex_file` signatures. `src/compiler/parser.panack` imports that
public surface, exports the AST and consumed parser contracts, and re-exports
the lexer types used by its API. `src/compiler/resolver.panack` selectively
imports and re-exports parser dependencies. `module_bindings.panack` and
`module_resolution.panack` expose the identity and graph APIs used by later
compiler stages. `expression_contracts.panack` is an independently selectable
public leaf for string/interpolation and scalar contracts. `checker.panack`
selectively imports its parser, resolver and lexer dependencies and exposes the
type shapes and cross-stage checking contracts consumed by later compiler
passes. `module_signatures.panack` selectively imports binding, parser, graph
and checker contracts, then exposes the signature API consumed by body and
emission passes. `purity.panack` selectively imports parser, checker, resolver
and lexer APIs and exports the frontend effect checks consumed by emission and
loading. `tests/namespace_seed.sh` copies the migrated leaves plus module body, effect
and emitter stages into an isolated project; the checked-in seed checks, runs
and compiles a selective module-graph caller that exercises the public leaf, checker, signature purity, body, effect and bytecode-emitter APIs, then verifies and runs the
saved-v9 artifact after removing all fourteen source modules. The fixture
compiles its parsed program through the public emitter API and asserts the
entry function emits exactly `CONST 42; RETURN`. The fixture also builds a
two-module graph in memory and checks `encode_u8` plus its imported caller
through the current source `module_signatures` and `module_bodies` APIs; both
must have `BodyIdentityChecked` status with no deferred spans. It then passes
that graph through `module_emission_program` and `compile_program`, asserting the
entry call targets the imported `encode_u8` identity (`$module1_encode_u8`) in
the exact emitted instruction sequence. The checked-in
seed executes that fixture successfully. The same fixture checks exact failures
for byte construction arity and both argument positions to byte append,
concatenation and index access, plus length access, UTF-8 conversion and
quotient types/arity. This guards
the current source checker's byte-core contract matrix while the imported-module
seed handoff remains unresolved. The same source-checker fixture verifies all ten Path core-call output contracts, including nominal `PathError` result identity, and exact wrong-type and arity diagnostics. The fixture also selectively imports all seven
documented `stdlib/bytes` wrappers; the generic `option_value_or` and
`result_value_or` helpers; `environment`; all assertion types, variants and
functions in `stdlib/testing`; and the duration helpers and error types in
`stdlib/time`. It checks byte/text round-trip, generic results, controlled host
environment reads, exact assertion reports, duration arithmetic and zero-divisor
errors through source and saved-v9 execution. It also selectively imports the
documented `testing_commands` and `testing_files` APIs, and checks public host,
filesystem, process, TCP and path data types, plus command output/result
comparisons. Fixture-workspace function signatures resolve through the seed;
calling the full filesystem lifecycle from this larger compiler harness still
defers its `main` identity check, so runtime lifecycle coverage remains in the
dedicated `testing_fixtures` acceptance. `sh tests/namespace_seed.sh` passed.

This does not establish that the older checker embedded in the seed can compile
that same byte-core function as an imported source module. A separate minimal
project loaded by the seed fails with `function is not completely checked for
identity emission: encode_u8`, although compiling the function standalone
passes. The legacy standard-library conformance entry still imports the broad
`stdlib/prelude`; the newly public `stdlib/bytes` module now collides with the
prelude's implicit module binding under the saved seed. Scratch attempts to alias
or selectively re-export that module instead defer the legacy entry's identity
checks, so migrate the prelude and its consumers together after the seed checker
handoff. The stage-2 build remains blocked on this seed-to-source-checker gap;
the fixture proves the updated body checker handles the imported graph, not
that the current seed can build the complete compiler source.
The current migration also makes `bytecode/codec` imports explicit, exports the
serializer entry points needed by the decoder and bytecode contract tests, and
gives `bytecode/decoder`
direct selected imports for emitter instructions, resolver builtin identity,
purity and checker arity contracts. Its stable validation, disassembly,
round-trip, and UTF-8 functions are now explicit public APIs; the compiler
loader, driver, and bytecode contract runner select only the operations they
use. The runner also selects its assertion APIs. This removes its former
reliance on transitive imports from the codec and testing module. A direct checked-in-v9 compile of
`src/compiler/main.panack` resolves those names but still defers codec/decoder
bodies that use byte and quotient core operations. `make check-bytecode` reaches
the compiler acceptance after its native module contracts pass when run with host
permissions; its bytecode runner resolves every selected module API, then the
seed stops source acceptance on the same codec/decoder and runner identity
deferrals. The loopback listener succeeds with host permissions.
The runner and test-fixture layer also replaces broad `stdlib/testing` imports
with selected assertion/type APIs, and the main runner, standard-library unit
probe, host-runtime unit probe, compiler-driver probe and loader-confinement
probe now resolve their selected testing, result, time, environment, command,
fixture and loader APIs. Those
probes reach only the documented seed identity-emission deferrals; the broad
`stdlib/testing` import in `tests/source_coverage/scope.panack` is retained
because that file deliberately roots whole-library coverage declarations.
The CLI, host-type and testing-library functional fixtures now also select the
public result, path, time, assertion, command and workspace APIs. Focused
compiles resolve those names; the host-type fixture reaches only its seed
identity checks. Prelude-based compatibility examples remain a separate
cutover item because the checked-in seed rejects the implicit `bytes` binding.

Final `make docs`
and `git diff --check` passed. Canonical `make check` reached the unit phase and
stopped while building stage 2 on the same deferred identity errors; unit took
34s and the check stopped at 60s. Compiler assertions and later validation
phases therefore did not run. A legacy quoted-file import of the same module
also produces the deferred-identity error, ruling out that import form as a
bootstrap workaround. A second scratch-only check marked codec encoders public;
the old seed still deferred byte-core functions, then correctly rejected public
codec signatures that exposed private `ConstantValue`, `Instruction` and
`BytecodeProgram` types. This rules out export visibility as a safe shortcut.

This is the first compiler-source API chain increment, not coordinated compiler
migration acceptance. Body/effect/emission/loader/tooling and
stdlib modules still
use the flat combined-loader assumptions; the legacy path remains. No runtime,
VM or website behavior changes.

## Slice 8 namespace project checkpoint — 2026-10-08

Core commit `7ea353f9c312c348e94190e63ba9ac958aa56cd7` provides a useful
standalone-project checkpoint: namespace source and source-free saved-v9 behavior
are exercised, the v9 seed is
`cab3c28a0d32d286f2fd62cca722073e2669103531c6f3dc5eda486c6f31737f`, and fresh
stage-2/3/4 compiler outputs and stage-1/2/3 standard-library outputs match.
`tests/namespace_seed.sh` checks source check/run/compile and saved-v9 check/run
after removing every source file.

This is not the coordinated Slice 8 cutover. Although active compiler,
bytecode-source, standard-library, runner, native-oracle, coverage and example
imports use logical `project/` or `stdlib/` paths, the compiler's own source still
passes through the legacy flat combined-loader path. A namespace-only source
compile exposed missing explicit bindings, enum-variant imports and public
re-export routes. The attempted migration was discarded; it did not change the
checkpoint commit. Do not count this as compiler/stdlib migration or flat-path
removal.

Core validation passed: `make unit-harness`, `make unit-compiler`,
loopback-enabled `make unit-runtime`, `make functional` (355 fixture assertions),
`make bootstrap-check`, `make release-smoke` (relocated installed archive), and
`make source-mapping-experiment` (121 assertions, including explicit-entry
symlink source replay). The loader-confinement unit also confirms that an
explicit entry may be a symlink within its root while imported symlinks remain
rejected.
On the final candidate, canonical `make check CHECK_BUDGET_SECONDS=240
INCREMENTAL_BUDGET_SECONDS=60` passed all phases in 137s, and `make native-check`
passed the full native source/bytecode and diagnostic conformance matrix. The
aggregate unit phase took 85s against its temporary 60s reporting budget and
emitted a timing warning; repository defaults remain 120s and 15s, and no
defaults were changed. Loopback access is required by native VM TCP contracts. The
`tests/native_oracle_contracts.sh` root setup was corrected for migrated
compiler-lexer and runner-smoke fixtures after this integrated check exposed
their stale per-fixture project roots.

Browser acceptance used WASI SDK 34.0 on macOS. `npm test` passed all 21 tests,
including byte-identical native/WASI compilation of a namespaced project and
execution of its bytecode after source removal. `npm run test:browser` passed all
24 Chromium, Firefox and WebKit tests. The browser host adapter implements only
`fs_metadata` over the WASI-preopened virtual filesystem; other host capabilities
remain unavailable. The local browser package command uses GNU tar options and
could not run with macOS BSD tar; the Browser PR's Ubuntu CI packages the tested
artifact.

Standalone project and installed compiler commands execute namespace imports in
the tested project path. The compiler's own source has not yet been proven to
compile through namespace semantics alone, and the legacy flat loader remains.
Slice 8 still requires explicit export/import migration, flat-path removal, final
fresh seed fixed points, and repeat native/browser/installed acceptance. Core and
Browser PR integration remains separate from Slice 8 completion. Website impact:
the browser runtime's support for project namespace loading is an implementation
compatibility fix; no new published language feature claim is made.

## P2 slice 8 compiler/tooling API migration — 2026-10-09

The source API boundary now extends through the bytecode codec and decoder,
project loader, source maps, explanations, source inventory, coverage/session,
and compiler driver. A seed compile of `src/compiler/main.panack` resolves the
selected APIs but stops during identity emission for function bodies across
that graph. `make check` reached the same stage-2 compiler-build gate after the
policy and routing checks; the unit and functional suites did not run. The
focused `sh tests/namespace_seed.sh` fixture passed its isolated namespace and
saved-v9 checks. That fixture is not full compiler acceptance, and no
identity-emission failure has been waived or worked around.

The standard-library prelude/consumer migration, flat-path removal, compiler
seed fixed point, and repeat native/browser/installed acceptance remain open.
No runtime or compiler performance claim is made; website impact remains none
while public namespace execution is gated.

## P3 direct local-library dependency slice — 2026-10-11

`make check` passed on the macOS arm64 development checkout in 363s. It included
all 364 functional cases, bootstrap fixed-point/seed-refresh checks and release
smoke. The functional phase took 13s against its 75s budget; bootstrap took 137s
against 60s and emitted the expected budget warning; release smoke took 3s and
quick start 1s. The full 120s check budget was exceeded. This reused existing
build outputs and is not a clean-checkout or matched base/candidate comparison;
the 297s observation recorded above is also unmatched. These timings establish
no performance change. `make docs`, `git diff --check`, the stage-two compiler
build and focused source/compile/bytecode CLI runner passed. Direct local
dependencies now exercise two apps sharing one library, export-only imports,
same-root aliases and conflicting-root rejection. Nested dependencies and the
remaining physical-root/symlink race acceptance are still open. Website impact:
none; no public package capability is being claimed before release acceptance.

## P3 physical package-root confinement — 2026-10-11

Package source reads now compare the device/inode returned by the confined host
read with the identity captured when the declaring manifest was opened. A
focused loader probe supplies a deliberately mismatched identity and verifies
that loading fails closed. The CLI fixture creates an exported source symlink to
an outside file and verifies that `check --project` rejects it. The native VM
contract suite races repeated replacement of an in-root symlink with an escaping
symlink against `fs_read_beneath`; successful reads contained only the in-root
bytes, and errors remained ordinary host results. The focused loader probe passed
8 assertions, the CLI case passed all 30 fixture assertions plus all 4 runner
assertions, native module contracts passed, and `make docs` passed.

Canonical `make check` passed all 364 functional cases. It completed in 365s
against the 120s full-check target; functional took 12s against 75s, bootstrap
took 138s against 60s, release smoke 4s, and quick start 1s. Unit suites,
bootstrap fixed points, seed refresh and release checks passed. This reused
existing build outputs and is not a clean-checkout or matched base/candidate
comparison; no timing change is attributed to the identity comparison or race
coverage. GI#106 retains the matched clean base/candidate phase profile as its
next action and validation owner. The implementation adds one root-identity
comparison per package source read; no runtime execution path changes. Website
impact: none; P3 remains unreleased and no package capability is claimed.
Nested dependency graphs, broader physical source-root overlap, and deterministic
package-loader race acceptance remain open.

## P3 package-loader root replacement acceptance — 2026-10-11

This slice adds a functional race acceptance only; compiler and VM source are
unchanged. The test atomically switches an application-root symlink between two
valid package trees while making 40 fresh stage-2 `run --project` invocations.
Every success must return the tree-specific result; every failure must be a
package-root identity or confined-read/manifest-read error, and the run must
observe at least one identity-change rejection. Ten consecutive local macOS runs
passed, each with 2–9 coherent successes and 31–38 identity-change rejections;
none returned a mixed result. This is stress evidence for one host, not a Linux
measurement or a proof of every scheduler interleaving.

The final profiled canonical `make check` passed all 364 functional cases in
312s against the 120s full-check target. Unit took 135s against 15s, functional
12s against 75s, bootstrap 135s against 60s, release smoke 4s, and quick start
1s. A recent pre-change local run also had a 12s functional phase; these
single-run observations do not isolate the race fixture's cost. No runtime
performance change is expected; keep the established budgets unchanged. This
run reused the local build tree and is not a clean-checkout comparison. Website
impact: none; the user-facing package scope remains unreleased. Nested dependency
graphs and broader physical source-root overlap remain open P3 acceptance.

## P3 physical source-root overlap rejection — 2026-10-11

The source loader now checks physical directory ancestry for the application
source root and every direct dependency, and between distinct direct dependency
roots. The check opens directory descriptors and follows parent descriptors, so
it detects nested paths and symlink aliases without relying on path-string
prefixes. Overlap inspection errors fail closed. Native contracts cover both
ancestry directions, physical aliases, disjoint siblings, missing directories,
and invalid operand types. Functional package manifests prove rejection when a
dependency source root sits below the application root and when two distinct
dependencies share a nested physical source subtree. The compiler purity unit
also asserts that this filesystem query remains impure.

On the macOS arm64 development host, `make check-vm` passed in 124s, including
the native module/oracle contracts and focused CLI cases. `make unit-compiler`
passed. The final canonical `make check` passed all 364 functional cases and the
full bootstrap, seed-refresh, release-smoke, and quick-start gates in 397s on the
reused build tree. Unit took 218s, functional 12s, bootstrap 137s, release smoke
4s, and quick start 1s. An earlier pass on the same tree took 318s, including
139s for unit; this wide variation is not a matched comparison and does not
establish a cost change. The existing 120s full-check, 15s unit, and 60s
bootstrap budgets remain unchanged and were exceeded; the functional phase
remained below its 75s budget. The refreshed seed reached compiler stage-2/3/4
identity and the seed-refresh gate reported already at the verified fixed point.
Website impact: none; package support remains unreleased. Nested dependency
graphs and full package-loader acceptance remain open P3 work.

## P3 nested graph safety tests — 2026-10-11

The test-only slice adds end-to-end package-check cases for version conflicts
and duplicate physical roots reached through nested dependencies. It also accepts
exactly 64 package manifests, 256 dependency edges and 32 package levels, while
rejecting graphs one beyond each limit. The cases run through the source-built
compiler and public VM launcher from the `cli_commands` functional program. All
364 functional cases and the exact-output CLI fixture passed.

On the macOS arm64 development host, canonical `make check` passed on
`feature/p3-nested-graph-safety-tests`, based on `next` at `21daa0c`, with the
existing build tree. The validated tree is commit `3bbc2a9` (PR #382, in review).
It took **402s**: unit 225s, functional 13s, bootstrap
135s, release smoke 4s and quick start under 1s. The full-check and bootstrap
budgets (120s and 60s) were exceeded; the functional phase remained within its
75s budget. The aggregate unit phase is not a comparable sample for the focused
15s target. Seed stage-2/3/4 fixed points and native, compiler, package and
release gates passed.

The preceding P3 physical-overlap validation took 397s (unit 218s, functional
12s, bootstrap 137s, release smoke 4s and quick start 1s). Both runs reused the
build tree and are unmatched; the 5s difference does not establish causation.
The added graph cases plausibly add functional test latency, but one 13s suite
sample versus the prior 12s sample cannot quantify that effect. No compiler or
VM implementation changed, and no application runtime benchmark was run. Keep
GI#106's 120s/15s/60s targets and existing accepted validation-time disposition;
its next action remains a matched clean base/candidate profile before P3 package
acceptance. Website impact: none; the package feature remains unreleased.

## P3 package source-closure limits (PR #383) — 2026-10-11

The loader unit now exercises each source-closure boundary at the exact limit
and one beyond: 256 loaded files, 1 MiB per source, and 8 MiB total. A public
CLI functional case separately confirms that a 1 MiB + 1 source is rejected
before parsing. The loaded-file and byte totals include the automatically loaded
toolchain core. The focused loader probe passed all seven assertions, and the
focused `cli_commands` runner passed all four checks. After correcting the
Makefile registration, `make unit-compiler` also exited 0 with the new loader
unit included.

The first end-to-end approach sent exact 8 MiB fixtures through the CLI. Its
source and bytecode probes exceeded their 20-second functional timeout because
the compiler had to parse those files. The test was split so the loader checks
the large exact boundaries directly, while the CLI retains the public rejection
check for a minimally oversized source. The resulting full functional suite
passed all 364 cases in 14s, within its 75s budget.

Canonical `bash scripts/validate_change.sh --run origin/next` completed on the
macOS arm64 development checkout with existing build outputs. The retained
phase timings were unit 226s, bootstrap 134s, functional 13s, release smoke 4s,
quick start 1s and total 403s. The command exited 0. That full run preceded the
Makefile correction that registered the new loader unit in `unit-compiler`; the
corrected compiler-unit target was run separately afterward and passed. The
120s full-check, 15s unit and 60s bootstrap budgets were exceeded; the 75s
functional and 15s release/quick-start budgets were met. This is not a clean
checkout or matched base/candidate sample. The prior nested-graph run took 402s,
but the unmatched observations cannot establish that this slice changed total
validation time. No compiler runtime behavior or website content changed. Keep
GI#106's existing budgets and matched-profile follow-up; full P3 acceptance
remains open.

## P3 package-root race acceptance reliability — 2026-10-11

The package-root replacement race assertion missed an identity change on the
first Linux runtime-package attempt for both PR #382 and PR #383; each
failed-jobs-only retry passed. The old fixture loaded only the entry and one
value module per candidate tree, leaving a narrow interval in which a root
replacement could be missed.

The fixture now gives each candidate root 64 sibling source modules and imports
them from `value.panack`. Each of its 40 CLI runs therefore loads a wider source
closure while the app-root symlink is repeatedly replaced. It still requires a
tree-specific successful result or a fail-closed root/read error; unexpected
errors and mixed-tree output fail. The added modules keep the fixture well below
the package's 256-file and 8 MiB limits and use small sources rather than large
parse-boundary inputs.

On the macOS arm64 development host, the direct race script passed 10 consecutive
trials. Each observed 39–40 root-identity changes; one trial also had one
fail-closed source-read error. No trial returned mixed-tree output. A direct run
took 2.32s. The focused `cli_commands` runner passed all four checks in 14s.
This is local macOS evidence only; the first exact-head Linux CI result for the
new fixture is required before treating the change as validated across hosts.
No compiler/runtime implementation or website content changed. Full P3 package
acceptance remains open.

The first exact-head Linux run passed the runtime package and source-conformance
jobs, but bytecode conformance reported only that `cli_commands` exited with
status 1; the outer runner omitted the nested race process's output. The race
probe's process budget is now 120 seconds, matching the adjacent package graph
and source-limit probes, and failures report the subprocess exit, signal,
stdout, and stderr. This does not establish the cause of the first failure; a
passing exact-head Linux bytecode result is still required.

The follow-up run passed Linux bytecode conformance, then Linux source
conformance reported that the race had completed with 40 identity changes but
cleanup failed while the background replacer was still finishing an atomic
rename (`rm: ... Directory not empty`). Cleanup now clears the run marker and
waits for the replacer to finish before deleting its temporary tree. Ten
consecutive local macOS arm64 trials passed after this change; the next exact
Linux run must verify cleanup and the acceptance assertion together.

The final exact-head run for PR #384 (GitHub Actions run `38178717680`, head
`70647bf`) passed the required Linux and macOS source/bytecode conformance,
package, full-validation and sanitizer jobs. The failed-job-only source and
bytecode results are no longer pending. This validates the race fixture and its
cleanup on both CI platforms; full P3 acceptance remains open until the integrated
relocated-workspace case below is accepted.

## P3 relocated shared-package acceptance — 2026-10-12

PR #386 adds a functional fixture with two applications that consume one multi-file
library. It checks, runs and compiles both applications from a directory outside
the package workspace, moves the entire sibling tree, then repeats checks and
source runs and executes bytecode compiled before relocation. Both applications
still use the one shared library after the move. This exercises relative manifest
paths, package identity and saved-bytecode execution independently of the current
working directory.

The direct fixture passed all 12 check/run/compile/bytecode operations on the
macOS arm64 development host in 0.6s. The focused `cli_commands` functional
runner passed all four checks. The canonical `make check` passed on macOS arm64
in 424s: unit 238s, bootstrap 142s, functional 13s, release smoke 4s and quick
start under 1s. The 120s full, 15s focused-unit and 60s bootstrap budgets remain
exceeded; the 75s functional and 15s release/quick-start budgets were met. This
reused-build observation is 21s slower than the preceding 403s P3 run, but the
single unmatched samples cannot attribute that difference. No compiler/runtime
implementation changed; the direct fixture itself took 0.6s. Exact-head
Linux/macOS CI for this final acceptance delivery is pending. Website impact:
none; this is an internal acceptance test and makes no shipped behavior or
website claim.

## Local full-check phase-overlap pilot — 2026-10-13

The local `check-phases` recipe now prepares native prerequisites, overlaps the
unit suite with the bootstrap proof, then runs functional validation and
quick-start/package checks. At `VALIDATION_JOBS=4`, the pilot assigns three
workers to unit and one to bootstrap. A helper regression checks concurrency,
worker allocation, isolated bootstrap artifacts and runner reports, serial
one-worker behavior, and failure propagation from either phase. No test phase
or assertion is removed.

One clean paired run on the macOS arm64 development host compared the original
serial recipe at tracked base `6f8c67c` with the pilot. Each run started with
fresh project build outputs; both commands passed:

| Run | Unit | Bootstrap | Functional | Release smoke | Quick start | Total wall time | Process CPU time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Serial baseline | 239s | 138s | 13s | 5s | 1s | 422.80s | 672.65s user + 37.89s system |
| Pilot, unit 3 + bootstrap 1 in parallel | 291s | 209s | 13s | 4s | 1s | 335.77s | 718.61s user + 38.19s system |

The pilot reduced this pair's wall time by 87.03s (20.6%). The overlapping
phases used about 6.8% more user CPU time, so this trades higher concurrent
resource use for shorter elapsed time. This is one pair, with uncontrolled OS
cache state and no repeat set; treat it as evidence that the scheduling change
can help on this host, not a stable speed guarantee across machines. The
historical 120s/15s/75s/60s figures remain non-gating under the owner's GI#106
direction. This pilot does not complete GI#106, which remains open until the
user says they are happy. Website impact: none.

## Cold compiler integration probe overlap — 2026-10-13

The compiler integration probe compiled two expensive fixtures serially inside
one runner: the driver probe and the loader snapshot probe. The runner now
supports four independent groups (frontend, namespaces, driver and snapshot).
`make unit-compiler` and `make check-compiler` prepare the integration runner
once, then execute all four groups with the existing bounded probe worker pool.
Every group uses an isolated temporary workspace. No assertions were removed;
all-mode still runs the whole probe in one process.

On the macOS 26.5 arm64 development host, with native and stage-2 compiler
prerequisites already built, `VALIDATION_JOBS=4`, and a fresh isolated
probe cache for each observation, the cold integration results were:

| Layout | Three elapsed samples | Median | Assertions |
| --- | --- | ---: | ---: |
| Original serial runner | 52s, 55s, 53s | 53s | 133 passed each run |
| Four grouped probes | 31s, 32s, 31s | 31s | 27 + 72 + 33 + 1 passed each run |

The median fell by 22s (about 42%). Profiling shows the driver and snapshot
fixture compilations overlap after the change; previously their approximately
25–30s compile costs were sequential. This is a repeatable improvement to the
cold compiler integration slice, not a clean `make check` result. The original
samples used the ungrouped source from base `ab95e38`; two repetitions ran that
same source content under a temporary filename so the candidate working tree
could remain intact. Each observation used a fresh probe cache, so this comparison
does not depend on bytecode-cache hits.

Three warm `make unit-compiler` samples were 16s before and 14s after, measured
at one-second granularity. That small difference is not strong evidence of a
whole-unit-suite speedup. The experiment is from one host, and CPU use under
overlap was not measured. With an entirely empty probe cache, three additional
end-to-end invocations took 57.89s, 58.01s and 57.39s; all 133 assertions
passed. Their profiles show about 27s rebuilding `src/compiler/main.panack` as the
stage-2 seed before the integration checks. This seed build is a prerequisite
of both layouts. Those totals are not compared with the original 52–55s samples,
which began with stage 2 already built. The required canonical `make check` and
exact-head hosted checks determine correctness of the delivery; GI#106 remains open until
the user says they are happy. Website impact: none; this changes local test
scheduling only.

The canonical `make check` on this branch then passed in 244s on the reused
build tree: unit 161s, bootstrap 200s overlapped with unit, functional 14s,
release smoke 4s and quick start under 1s. All 370 functional cases passed.
This validates the local tree, but it is not a clean or matched timing
comparison and does not establish a whole-check speedup.

### Focused profile fixture repairs — 2026-10-13

The first hosted Validation profile for PR #411 failed in two compiler probes
on both Linux and macOS. Replaying those probes against the unchanged `next`
base reproduced the failures sequentially, so they were fixture defects already
present in the base rather than a race introduced by grouping. The loader
confinement fixture imported `project/src/compiler/path_support` and
`filesystem_support` without creating those files under its temporary project
root; it now copies the checked-in helper sources there and removes them during
cleanup. The coverage-session process fixture called `std_process.run` without
importing `stdlib/process`; adding that import makes setup succeed and allows
the subprocess, external-process and timeout assertions to run.

Both repaired probes pass locally. `VALIDATION_JOBS=2 make check-compiler`
passed in 118s, including all four integration groups and the focused compiler
probes. The historical 15s focused-check budget still emits a warning; it is
not a failure gate. Hosted validation for the updated PR head is pending. No
compiler/runtime implementation changed. Website impact: none.
## GI#134 explain query turnaround baseline — 2026-10-13

Five fresh-process `panack-vm run <stage-2 compiler> explain <entry> --function
inspect` queries loaded and checked a two-module project with an imported
generic function and a guarded conversion. On macOS 26.5 arm64, end-to-end
`real` times were 0.05s, 0.04s, 0.04s, 0.05s and 0.04s (median 0.04s; range
0.04–0.05s). Each measurement includes VM startup, source loading, checking and
rendering; the filesystem cache was warm after the first sample. Set an initial
useful target of at most 0.25s per query for this fixture and host, five times
the observed maximum. This is a local comparison target, not a CI timing gate.

The required full `make check` passed on the same host in 315s: unit 270s,
bootstrap 211s, and functional 12s. Its output printed warnings against the
historical 15s, 60s and 120s figures; ROADMAP.md records those values as
non-gating under the owner's 2026-10-12 direction. This validation result is
reported for context only and does not reopen or extend GI#106.

## GI#134 expression type query turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe --type-at 3 23`
on macOS 26.5 arm64 used a five-line source with a generic identity function and
an inferred local initialized from `identity("typed")`. Each sample included
VM startup, project loading, checking, full explanation rendering and selecting
the expression type; the filesystem cache was warm. `real` times had a median of
0.0485s and a range of 0.0409–0.0539s. This small fixture and sample establish a
local reference, not a general latency guarantee or a paired before/after
comparison. Expression selection traverses retained bodies only for the
explicit explanation query; ordinary checking, runtime and bytecode are
unchanged.

The final `make check` passed on the same host in 250s: unit 165s, bootstrap
207s, and functional 12s; unit and bootstrap ran concurrently. Release-smoke and
quick-start passed. Warnings against historical timing figures remain
non-gating under the owner's 2026-10-12 direction; this result does not reopen
or extend GI#106.

## GI#134 assignment-value explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used one mutable `Nat` local assigned a compatible literal. Each
sample included VM startup, project loading, checking and explanation rendering;
the filesystem cache was warm. `real` times had a median of 0.0491s and a range
of 0.0429–0.0571s. This is a local reference, not a paired before/after
comparison or general latency guarantee. Assignment evidence is retained only
for explanation checks; ordinary checking retains none, and runtime and
bytecode are unchanged.

The final `make check` passed on the same host in 333s: unit 286s, bootstrap
221s, and functional 15s; unit and bootstrap ran concurrently. Release-smoke
and quick-start passed. Warnings against historical timing figures remain
non-gating under the owner's 2026-10-12 direction; this result does not reopen
or extend GI#106.

## GI#134 annotated local initializer explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used one explicitly annotated `Nat` local initialized from a
literal. Each sample included VM startup, project loading, checking and
explanation rendering; the filesystem cache was warm. `real` times had a
median of 0.0492s and a range of 0.0416–0.0520s. This is a local reference, not
a paired before/after comparison or general latency guarantee. Annotation
evidence is retained only for explanation checks; ordinary checking retains
none, and runtime and bytecode are unchanged.

The final `make check` passed on the same host in 324s: unit 278s, bootstrap
217s, and functional 14s; unit and bootstrap ran concurrently. Release-smoke
and quick-start passed. Warnings against historical timing figures remain
non-gating under the owner's 2026-10-12 direction; this result does not reopen
or extend GI#106.

## GI#134 direct function-call argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function caller` on macOS
26.5 arm64 used a generic identity function called with a string literal. Each
sample included VM startup, project loading, checking and explanation rendering;
the filesystem cache was warm. `real` times had a median of 0.0506s and a range
of 0.0456–0.0555s. This is a local reference, not a paired before/after
comparison or a general latency guarantee. Argument evidence is retained only
for explanation checks; ordinary checking retains none, and runtime and
bytecode are unchanged.

The final `make check` passed on the same host in 347s: unit 304s, bootstrap
218s, and functional 13s; unit and bootstrap ran concurrently. Release-smoke
and quick-start passed. Warnings against historical timing figures remain
non-gating under the owner's 2026-10-12 direction; this result does not reopen
or extend GI#106.

## GI#134 function return explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function returns` on macOS
26.5 arm64 used a two-function source with a valid `Nat` return. Each sample
included VM startup, project loading, checking and explanation rendering; the
filesystem cache was warm. `real` times had a median of 0.0465s and a range of
0.0393–0.0485s. This small fixture establishes a local reference, not a paired
before/after comparison or a general latency guarantee. Return evidence is
retained only for the explicit explanation query; ordinary checking keeps it
empty, and runtime and bytecode are unchanged.

The final `make check` passed on the same host in 303s: unit 256s, bootstrap
212s, and functional 14s; unit and bootstrap ran concurrently. Release-smoke
and quick-start passed. Warnings against historical timing figures remain
non-gating under the owner's 2026-10-12 direction; this result does not reopen
or extend GI#106.

## GI#134 text and byte builtin argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `byte_append(bytes(), 65)` and reported both checked arguments.
Each sample included VM startup, project loading, checking and explanation
rendering; the filesystem cache was warm. `real` times had a median of 0.0543s
and a range of 0.0462–0.0575s. This is a local reference, not a paired
before/after comparison or general latency guarantee. Builtin argument evidence
is retained only for explanation checks; ordinary checking retains none, and
runtime and bytecode are unchanged.

The final `make check` passed on the same host in 258s: unit 172s, bootstrap
215s, and functional 13s; unit and bootstrap ran concurrently. The module-body
unit probe passed 670 assertions, the functional suite passed 370 cases, and
the CLI explanation case passed source, compile and bytecode execution with 88
inner assertions. Release-smoke and quick-start passed. Warnings against
historical timing figures remain non-gating under the owner's 2026-10-12
direction; this result does not reopen or extend GI#106.

## GI#134 numeric builtin argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `quotient(7, 2)` and reported both checked arguments. Each
sample included VM startup, project loading, checking and explanation rendering;
the filesystem cache was warm. `real` times had a median of 0.0520s and a range
of 0.0425–0.0562s. This is a local reference, not a paired before/after
comparison or general latency guarantee. Numeric builtin argument evidence is
retained only for explanation checks; ordinary checking retains none, and
runtime and bytecode are unchanged.

The final `make check` passed on the same host in 325s: unit 283s, bootstrap
220s, and functional 13s; unit and bootstrap ran concurrently. The module-body
unit probe passed 677 assertions, the functional suite passed 370 cases, and
the CLI explanation case passed source, compile and bytecode execution with 93
inner assertions. Release-smoke and quick-start passed. Warnings against
historical timing figures remain non-gating under the owner's 2026-10-12
direction; this result does not reopen or extend GI#106.

## GI#134 collection argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `append([1], 2)` and reported its checked item argument. Each
sample included VM startup, project loading, checking and explanation rendering;
the filesystem cache was warm. `real` times had a median of 0.0511s and a range
of 0.0438–0.0536s. This is a local reference, not a paired before/after
comparison or general latency guarantee. Collection argument evidence is
retained only for explanation checks; ordinary checking retains none, and
runtime and bytecode are unchanged.

The final `make check` passed on the same host in 331s. The module-body unit
probe passed 683 assertions, the functional suite passed 370 cases, and the
CLI explanation case passed source, compile and bytecode execution with 102
inner assertions. Release-smoke and quick-start passed. Warnings against
historical timing figures remain non-gating under the owner's 2026-10-12
direction; this result does not reopen or extend GI#106.

## GI#134 path builtin argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `path_append(path_current(), path_current())` and reported both
checked `Path` arguments. Each sample launched the stage-2 compiler VM and
included project loading, checking and rendering; the filesystem cache was
warm. `real` times had a median of 0.0524s and a range of 0.0448–0.0570s. This
is a local reference, not a paired before/after comparison or a general latency
guarantee. Argument records are retained only for explanation queries; ordinary
checking retains none, and runtime and bytecode are unchanged.

The final `make check` passed in 259s: unit 177s, bootstrap 215s, and functional
13s; unit and bootstrap ran concurrently. The module-binding unit suite passed
689 assertions, the functional suite passed 370 cases, and the explanation CLI
fixture passed 108 assertions, including imported generic attribution and
diagnostic parity. Release smoke and quick start passed. The command still prints
timing warnings against the historical validation budgets; under the owner's
2026-10-12 direction these are not active acceptance gates and this result does
not reopen or extend GI#106.

## GI#134 environment builtin argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `environment_has("ONE")` and `environment_get("TWO")` and
reported both checked `Str` arguments. Each sample launched the stage-2
compiler VM and included project loading, checking and rendering; the filesystem
cache was warm. `real` times had a median of 0.04s and a range of 0.04–0.05s.
This is a local reference, not a paired before/after comparison or a general
latency guarantee. Argument records are retained only for explanation queries;
ordinary checking retains none, and runtime and bytecode are unchanged.

The final `make check` passed in 259s: unit 176s, bootstrap 215s, and functional
15s; unit and bootstrap ran concurrently. The module-binding unit suite passed
695 assertions, the functional suite passed 370 cases, and the explanation CLI
fixture passed 111 assertions, including accepted, rejected and unavailable
environment arguments plus diagnostic parity. Release smoke and quick start
passed. The command prints timing warnings against the historical validation
budgets; under the owner's 2026-10-12 direction these are not active acceptance
gates and this result does not reopen or extend GI#106.

## GI#134 filesystem I/O argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `fs_read(path, limit)` and `fs_write(path, content)` and
reported their checked `Path`, `Nat` and `Bytes` arguments. Each sample launched
the stage-2 compiler VM and included project loading, checking and rendering;
the filesystem cache was warm. `real` times had a median of 0.05s and a range of
0.04–0.05s. This is a local reference, not a paired before/after comparison or
a general latency guarantee. Argument evidence is retained only for explanation
queries; ordinary checking retains none, and runtime and bytecode are unchanged.

The final `make check` passed in 260s: unit 179s, bootstrap 216s, and functional
14s; unit and bootstrap ran concurrently. The module-binding unit suite passed
707 assertions, the functional suite passed 370 cases, and the explanation CLI
fixture passed 117 assertions, covering accepted, rejected and unavailable
filesystem arguments, independent sibling outcomes, and diagnostic parity.
Release smoke and quick start passed. The command prints timing warnings
against historical validation budgets; under the owner's 2026-10-12 direction
they are not active acceptance gates and this result does not reopen or extend
GI#106.

## GI#134 time builtin argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `duration_nanoseconds`, `duration_ticks`,
`duration_from_seconds`, `instant_add`, `instant_difference` and
`instant_before`, with `Int`, `Duration`, `Rat` and `Instant` arguments. Each
sample launched the stage-2 compiler VM and included project loading, checking
and rendering; the filesystem cache was warm. `real` times had a median of
0.05s and a range of 0.04–0.05s. This is a local reference, not a paired
before/after comparison or a general latency guarantee. Argument evidence is
retained only for explanation queries; ordinary checking retains none, and
runtime and bytecode are unchanged.

The final `make check` passed in 260s: unit 179s, bootstrap 216s, and functional
13s; unit and bootstrap ran concurrently. The module-binding unit suite passed
701 assertions, the functional suite passed 370 cases, and the explanation CLI
fixture passed 114 assertions, covering all six argument-bearing time builtins
plus rejected, unavailable and diagnostic-parity cases. Release smoke and quick
start passed. The command prints timing warnings against historical validation
budgets; under the owner's 2026-10-12 direction they are not active acceptance
gates and this result does not reopen or extend GI#106.

## GI#134 filesystem metadata and listing argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `fs_metadata(path)` and `fs_list(path)` and reported their
checked `Path` arguments. Each sample launched the stage-2 compiler VM and
included project loading, checking and rendering; the filesystem cache was
warm. `real` times had a median of 0.05s and a range of 0.04–0.05s. This is a
local reference, not a paired before/after comparison or a general latency
guarantee. Argument evidence is retained only for explanation queries; ordinary
checking retains none, and runtime and bytecode are unchanged.

The final `make check` passed in 264s: unit 181s, bootstrap 219s, and functional
13s; unit and bootstrap ran concurrently. The module-binding unit suite passed
713 assertions, the functional suite passed 370 cases, and the explanation CLI
fixture passed 120 assertions, covering accepted, rejected and unavailable
Path arguments plus diagnostic parity. Release smoke and quick start passed.
The command prints timing warnings against historical validation budgets; under
the owner's 2026-10-12 direction they are not active acceptance gates and this
result does not reopen or extend GI#106.

## GI#134 filesystem path-operation argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `fs_directories_overlap`, `fs_create_directory`,
`fs_remove_file`, `fs_remove_directory`, `fs_temp_file` and
`fs_temp_directory`, reporting checked `Path` arguments. Each sample launched
the stage-2 compiler VM and included project loading, checking and rendering;
the filesystem cache was warm. `real` times had a median of 0.05s and a range
of 0.05–0.06s. This is a local reference, not a paired before/after comparison
or a general latency guarantee. Argument evidence is retained only for
explanation queries; ordinary checking retains none, and runtime and bytecode
are unchanged.

## SP1 clean-installed local-package release-gate preparation — 2026-10-13

On the macOS arm64 development host, `make release-smoke` passed in 4s using a
locally built archive. The smoke relocated the toolchain, then checked, ran and
compiled two independent apps consuming one shared local library; after moving
the entire sibling app/library tree, both apps passed checks and source runs and
their pre-move bytecode ran from an unrelated working directory. `make check`
also completed with no failing phase in 340s on a reused build tree; release
smoke took 4s and quick start 1s. `make docs` and shell syntax checks passed.

This validates the new artifact-level regression on `next`; it is not a public
release-candidate verification. The local archive used the existing `VERSION`
value, and Linux/macOS release artifacts, browser validation and release
promotion remain separate acceptance work. The full-check timing is recorded
for context and does not reopen GI#106.

The final `make check` passed in 262s: unit 180s, bootstrap 216s, and
functional 14s; unit and bootstrap ran concurrently. The module-binding unit
suite passed 725 assertions, the functional suite passed 370 cases, and the
focused explanation CLI suite passed 126 assertions, including the accepted,
rejected and unavailable `fs_read_beneath` argument cases and diagnostic
parity. Release smoke and quick start passed. The command prints timing
warnings against historical budgets; these do not change this result.

The final `make check` passed in 260s: unit 180s, bootstrap 215s, and
functional 14s; unit and bootstrap ran concurrently. The module-binding unit
suite passed 719 assertions, the functional suite passed 370 cases, and the
focused explanation CLI suite passed 123 assertions, covering accepted,
rejected and unavailable filesystem path arguments, sibling outcomes and
diagnostic parity. Release smoke and quick start passed. The command prints
timing warnings against historical budgets; these do not change this result.

## GI#134 rooted filesystem read argument explanation turnaround — 2026-10-13

Ten fresh-process queries of `panack explain ... --function probe` on macOS
26.5 arm64 used `fs_read_beneath(root, relative, limit)` and reported its two
checked `Path` arguments and `Nat` limit. Each sample launched the stage-2
compiler VM and included project loading, checking and rendering; the
filesystem cache was warm. `real` times had a median of 0.05s and a range of
0.04–0.06s. This is a local reference, not a paired before/after comparison or
a general latency guarantee. Argument evidence is retained only for
explanation queries; ordinary checking retains none, and runtime and bytecode
are unchanged.

## GI#134 checked type-join explanation turnaround — 2026-10-14

Five fresh-process queries of the stage-2 compiler VM on macOS 26.5 arm64 used
a valid one-file source with an `if` result nested in a match arm. Each query
included source loading, checking and explanation rendering with a warm
filesystem cache. `real` times were 0.05s, 0.04s, 0.05s, 0.04s and 0.05s
(median 0.05s, range 0.04–0.05s). This is not a paired before/after comparison
or a general latency guarantee. The new join evidence is retained only by
explanation-mode body checking; ordinary checking keeps the collection empty.
The compiler data layout changes, but emitted bytecode and runtime behavior do
not.

## GI#134 array callback contract explanation turnaround — 2026-10-14

Five fresh-process queries of the stage-2 compiler VM on macOS 26.5 arm64 used
`[1].map(@format)` and selected `probe`. Each included source loading, checking
and explanation rendering with a warm filesystem cache. `real` times were
0.04s, 0.04s, 0.05s, 0.05s and 0.05s (median 0.05s, range 0.04–0.05s).
This is a local reference, not a paired before/after comparison or a general
latency guarantee. Callback evidence is retained only for explanation queries;
ordinary checking retains none, and runtime and bytecode behavior are unchanged.

`make check` completed successfully in 340s on the reused local build tree. The
full unit, bootstrap, functional, release-smoke and quick-start checks reported
no failures. The bootstrap phase took 227s against its emitted 60s warning
budget; the overall check took 340s against the emitted 120s warning budget.
The focused module-binding suite passed 733 assertions, the explanation unit
suite passed 266 assertions, and the focused callback CLI fixture passed all
four source, compile and bytecode checks. This is validation evidence for the
slice, not a performance investigation or a change to GI#106 scope.

## GI#134 array concatenation type-join explanation turnaround — 2026-10-14

Five fresh-process queries of the stage-2 compiler VM on macOS 26.5 arm64 used
`concat([1], [2])` and selected `probe`. Each included source loading, checking
and explanation rendering with a warm filesystem cache. `real` times were
0.04s, 0.04s, 0.05s, 0.04s and 0.04s (median 0.04s, range 0.04–0.05s).
This is a local reference, not a paired before/after comparison or a general
latency guarantee. Join evidence is retained only for explanation queries;
ordinary checking retains none, and runtime and bytecode behavior are unchanged.

`make build/bootstrap/stage2/compiler.bc`, the 737-assertion module-binding
suite, the four-check explanation CLI fixture, `make docs` and `git diff
--check` passed. `make check` completed with no test failures in 395s on the
reused local build tree, including release smoke and quick start. Bootstrap took
230s against its emitted 60s warning budget; the full check took 395s against
its emitted 120s warning budget. These local timings are recorded as validation
evidence without a paired performance comparison; they do not start GI#106
work.

## GI#134 generic type-parameter join explanation turnaround — 2026-10-14

Five fresh-process queries of the stage-2 compiler VM on macOS 26.5 arm64 used
`combine(1, -2)` to constrain one generic function type parameter from two
arguments. Each query included source loading, checking and explanation rendering
with a warm filesystem cache. `real` times were 0.05s, 0.04s, 0.05s, 0.05s and
0.05s (median 0.05s, range 0.04–0.05s). This is a local reference, not a paired
before/after comparison or a general latency guarantee. Generic join evidence is
retained only for explanation queries; ordinary checking retains none, and
inference results, diagnostics, runtime and bytecode behavior are unchanged.

The module-binding suite passed 740 assertions and the explanation CLI fixture
passed 141 cases. The final `make check` completed with no failures in 338s on
the reused local build tree: unit took 196s, bootstrap 229s, functional 73s,
release smoke 9s, and quick start under 1s. The command emitted historical
budget warnings for unit, bootstrap and overall check; they do not affect its
successful exit and do not change GI#106 scope.

## GI#134 unary and binary operator explanation turnaround — 2026-10-14

Five fresh-process queries of the stage-2 compiler VM on macOS arm64 used
`1 + -2` and selected `probe`. Each query included source loading, checking and
explanation rendering with a warm filesystem cache. `real` times were 0.05s,
0.04s, 0.04s, 0.05s and 0.04s (median 0.04s, range 0.04–0.05s). This is a local
reference, not a paired before/after comparison or a general latency guarantee.
Operator evidence is retained only for explanation queries; ordinary checking,
diagnostics, acceptance and runtime behavior are unchanged. Operator type
acceptance is reported separately from obligations such as Nat subtraction
underflow.

The module-binding suite passed 747 assertions and the explanation CLI fixture
passed 145 cases. `make docs` and `git diff --check` passed. Full `make check`
passed on the reused local build tree in 424s, including HTTP client/server
fixtures, release smoke (8s) and quick start (1s). Unit took 315s and bootstrap
235s; the command emitted historical budget warnings for those phases and the
overall check. There were no test failures. These local timings are validation
evidence, not a paired performance comparison, and do not expand GI#106 scope.

## GI#134 indexing and iteration explanation turnaround — 2026-10-14

Five fresh-process stage-2 compiler VM queries on macOS arm64 used a function
with both an array `for` loop and an indexed read. Each included source loading,
checking and explanation rendering with a warm filesystem cache. `real` times
were 0.05s, 0.04s, 0.05s, 0.04s and 0.04s (median 0.04s, range 0.04–0.05s).
This is a local reference, not a paired before/after comparison or general
latency guarantee. Index/iteration evidence is retained only for explanation
queries; ordinary checking, diagnostics, and runtime behavior are unchanged.

The module-binding suite passed 754 assertions and the explanation CLI fixture
passed 151 cases. `make docs` and `git diff --check` passed. Full `make check`
passed on the reused local build tree in 425s, including HTTP/TCP fixtures,
release smoke (8s) and quick start (1s). Unit took 315s and bootstrap 236s; the
command emitted historical budget warnings for these phases and overall check.
There were no test failures. These local timings are validation evidence, not a
paired performance comparison, and do not expand GI#106 scope.

After the full run, an explicit rejected-index-receiver regression was added;
the focused module-binding suite and CLI fixture then passed at 755 assertions
and 152 cases. No implementation code changed after the full run.

## GI#134 conditional and loop condition type explanations — 2026-10-14

Five warm stage-2 compiler VM queries for an `if` condition with explanation
rendering took 0.05s, 0.04s, 0.05s, 0.05s and 0.05s (median 0.05s, range
0.04–0.05s). This is a local reference, not a paired before/after benchmark or
general latency guarantee. The explanation-only checker retained explicit type
requirements only when explanation mode was enabled; ordinary diagnostics and
runtime behavior remain unchanged.

The compiler module-binding suite passed 760 assertions, and the explanation
CLI fixture passed 156 cases. Documentation/link and whitespace checks passed.
The full canonical validation route passed in 342s, including HTTP/TCP fixtures,
bootstrap fixed points, release smoke (8s) and quick start (0s). Bootstrap took
231s and emitted its existing 60s budget warning; the overall check emitted its
existing 120s budget warning. No tests failed. These measurements are validation
evidence, not a paired performance comparison.

## GI#134 matched-enum variant explanations — 2026-10-14

Five warm stage-2 compiler VM queries for an exhaustive two-variant match with
explanation rendering took 0.05s, 0.04s, 0.05s, 0.04s and 0.05s (median 0.05s,
range 0.04–0.05s). This is a local reference, not a paired before/after
benchmark or general latency guarantee. The query reports only whether each
resolved pattern variant belongs to the subject enum; exhaustiveness, duplicate
arms and binding counts remain separate checker decisions.

The compiler module-binding suite passed 764 assertions, and the explanation
CLI fixture passed 159 cases, including source and saved-bytecode execution.
Documentation/link and whitespace checks passed. The full canonical validation
route passed in 341s, including HTTP/TCP fixtures, compiler bootstrap fixed
points, release smoke (8s) and quick start (1s). Bootstrap took 232s and the
overall check took 341s, so both emitted their existing timing-budget warnings.
No tests failed. These measurements are validation evidence, not a paired
performance comparison.

## GI#134 record field access explanations — 2026-10-14

Five warm stage-2 compiler VM queries for a generic record field access with
explanation rendering took 0.05s, 0.04s, 0.05s, 0.05s and 0.04s (median 0.05s,
range 0.04–0.05s). This is a local reference, not a paired before/after
benchmark or general latency guarantee. The query reports record/field
compatibility and the substituted field type; evidence remains explanation-only.

The compiler module-binding suite passed 769 assertions, and the explanation
CLI fixture passed 162 cases, including source and saved-bytecode execution.
Documentation/link and whitespace checks passed. The full canonical validation
route passed in 341s, including HTTP/TCP fixtures, compiler bootstrap fixed
points, release smoke (8s) and quick start (1s). Bootstrap took 232s and the
overall check took 341s, so both emitted their existing timing-budget warnings.
No tests failed. These measurements are validation evidence, not a paired
performance comparison.


## Nightly nested-corpus isolation — 2026-10-19

Nightly run `39226029349` failed only macOS ARM64 bytecode conformance:
`case/compiler_skeleton/source` exceeded its existing 90-second bound inside
`runner_smoke`. Its compile and saved-bytecode observations passed. The archived
macOS profiles show the standalone compiler source path at 67 seconds in the
source lane and compilation at 84 seconds in the bytecode lane. The nested
runner took 263 seconds before reporting the failure. These profiles do not
measure the timed-out child's CPU usage, so contention is a supported scheduling
risk rather than a proven explanation of every elapsed second.

`runner_smoke` executes the entire fixture corpus, including another full
compiler build. It previously shared the ordinary conformance worker pool.
It now runs after that pool drains, preserving every observation, fresh execution,
negative check and deadline. Ordinary fixtures remain parallel. This trades some
whole-lane parallelism for predictable resources during bounded nested tests;
it does not hide slow compilation or claim a compiler speedup.

The scheduling regression rejects the original implementation and checks
partition equivalence at one/two workers plus nested source/compile/bytecode
failure propagation. An isolated local source run took 37.69 seconds. The first
ad-hoc conformance invocation omitted the canonical target's compiler environment
and failed unrelated CLI assertions; it is not an acceptance or performance
baseline. The corrected canonical two-worker `make ci-conformance-bytecode-check` passed
in 204.89 seconds, with the nested corpus passing in 143 seconds. Full
`make check` passed in 630 seconds, including 1,199 binding assertions, 517
functional assertions, bootstrap/namespace acceptance, release smoke and quick
start. These local observations are not a controlled before/after speed comparison.
The failed hosted macOS lane remains the post-merge acceptance check. No source, VM or seed change is involved.

## Nightly artifact upload recovery and DNS evidence — 2026-10-26

The scheduled upload failure remains unexplained. Transient DNS failure is a
hypothesis; successful later probes do not establish the original cause.
Nightly package, coverage and validation-report uploads now use the same bounded
wrapper: at most three attempts, with 10 and 30 seconds between attempts and a
10-minute ceiling for the complete upload operation. Ordinary successful uploads incur no
probe or backoff cost. Retention and missing-file policies remain unchanged.
Retry artifacts have `-retry-2` or `-retry-3` appended to the original name, so a
partially successful earlier upload cannot cause a duplicate-name conflict.
The job summary records recovery or exhaustion. An external timeout or job cancellation can interrupt diagnostic collection. Exhaustion fails the upload;
recovery does not turn an earlier validation failure into a successful job.

After every failed attempt, a JavaScript action reads the runner-provided
`ACTIONS_RESULTS_URL` and records its hostname. It performs three rounds of
system DNS lookup, A/AAAA records with TTLs and CNAME lookup, with `api.github.com`
as a control. Records include UTC time, probe duration and error codes, configured
resolvers, platform resolver/routing configuration, runner image/version, Node
version and proxy hostnames. An unauthenticated HTTPS HEAD request checks DNS,
TCP/TLS and HTTP reachability of the results service directly, without using proxy environment variables. An HTTP error response can
still demonstrate connectivity. This probe does not reproduce an authenticated
CreateArtifact request or test a later blob-storage endpoint.

Each probe is bounded, command output is capped and the complete diagnostic
process has a 30-second deadline. Missing tools and missing runtime URLs are
reported rather than guessed. Credentials, URL paths/query strings, proxy
passwords and arbitrary environment values are not dumped. The original upload
error remains in the action log; correlate its hostname and stage with these
later observations rather than assuming the results service caused every error.

JSON records go immediately to the job log and to
`artifact-upload-diagnostics/*.jsonl`. Validation-report retries include those
files when available. Job logs and summaries remain the evidence source when
artifact uploads all fail. Tooling is checked out from the workflow revision
after validation, independently of the `next`/`main` source being tested.

The small Artifact upload recovery contracts workflow exercises first-attempt
success, second-attempt recovery and exhausted retries on Linux and macOS. Its
missing-file fault is deterministic and does not simulate or prove a DNS outage.
Unit contracts cover credential omission, missing service URLs and probe limits.
The next real failure should be investigated from the original error and this
contemporaneous evidence before changing retry counts or declaring a root cause.
