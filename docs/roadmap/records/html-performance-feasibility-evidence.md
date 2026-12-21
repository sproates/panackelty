# HTML feasibility reproduction and raw evidence

Companion evidence for the [findings](html-performance-feasibility.md).

Baseline: `f491389a3b65d4a24a0ef78b1c64494cc552b32d`.

Apple arm64, Apple clang 21.0.0 (`clang-2100.1.1.101`), target
`arm64-apple-darwin25.5.0`, repository `-O2` flags. The source launcher uses
`bootstrap/compiler-v10.bc` (SHA-256
`1ec999d2f885f24cd7287c006b9c470290335bab9ed8cafd87f2f336fe78301e`).
The unchanged launcher SHA-256 is
`d393396dd0d90aca0ff474478be5fce8cb0b68579a9aae7a5b2fb8cc5595c2d3`.

## Build and execution

Use the exact `observer.h.txt` block in the [diagnosis archive](html-performance-diagnosis-archive.md), written to `build/html-feasibility/observer.h`. The header is unchanged. The diagnostic makefile is:

```make
include Makefile
build/html-feasibility/observer.o: src/vm/execute.c build/html-feasibility/observer.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -DPANACK_VM_TEST_OBSERVER='"../../build/html-feasibility/observer.h"' -c $< -o $@
build/html-feasibility/observer-vm: build/html-feasibility/observer.o $(filter-out build/vm/execute.o,$(VM_LINK_OBJECTS))
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)
build/html-feasibility/ordinary-vm: $(VM_LINK_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

```

Compile and execute from the repository root:

```sh
make -f build/html-feasibility/diagnostic.mk build/html-feasibility/ordinary-vm build/html-feasibility/observer-vm
PANACKELTY_BOOTSTRAP_ROOT="$PWD" PANACKELTY_COMPILE_CACHE_DIR="$PWD/build/html-feasibility/cache" \
  /usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 180 \
  ./bin/panack compile tests/html_pipeline_profile.panack -o build/html-feasibility/pipeline.bc
# In this order; save stdout/stderr separately for each invocation:
# ordinary-1, observer-1, observer-2, ordinary-2
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 60 \
  build/html-feasibility/ordinary-vm run build/html-feasibility/pipeline.bc 1024
# Substitute observer-vm for the two observer invocations.
# After all four succeed, ordinary-vm with `1024 --wrong` must exit 1
# and stderr must contain exactly `extraction oracle mismatch`.

```

## SHA-256 identities

```text
769a62631745e34e74aabd576696cc4efed7fb60afe6af68e2124a395bbc7da3  build/html-feasibility/observer.h
266f747c4f5f3ceb25e3664aedc9dcc9e4369bec880b129fee596ec67baad9ac  build/html-feasibility/ordinary-vm
7efb03c66cf153a5292ddb2da472652c903ef0b52c07ac2bab8b129c7744950c  build/html-feasibility/observer-vm
a244669a432f95424ce96ccb67b02bf7b2963a8b79631fca0d4cf192b880c768  build/html-feasibility/pipeline.bc
4b76972ac294edbc6b5c23f488ab5e5fb68fa1bd3f7072b7f45c3da073588a68  tests/html_pipeline_profile.panack
```

## ordinary-1

Standard output:

```text
case,sample,parse_ns,query_ns,total_ns
1024,0,1312657000,199686000,1512343000
1024,1,1350031000,208934000,1558965000
1024,2,1307578000,202306000,1509884000
1024,3,1414199000,205624000,1619823000
```

Standard error (empty for successful ordinary runs):

```text
```

## observer-1

Standard output:

```text
case,sample,parse_ns,query_ns,total_ns
1024,0,1364873000,201235000,1566108000
1024,1,1308102000,205525000,1513627000
1024,2,1285210000,204422000,1489632000
1024,3,1332276000,208591000,1540867000
```

Standard error (empty for successful ordinary runs):

```text
function,calls,inclusive_seconds
$module10_link_tree,4,0.458633999
$module10_order_tree,4,0.070338000
$module10_prepare,4,0.528992000
$module11_prepare,4,0.529025001
$module3_entries,4,0.001010000
$module4_scan,4096,0.580585013
$module8_allocate,28700,0.116680006
$module8_input_until,45108,0.485124957
$module8_name_part,45096,0.354408940
$module8_parse_input,4,4.761126999
$module8_read_token,45108,2.372911028
$module8_scan_token,45108,3.046032988
$module8_store_node,28700,0.055943023
$module8_tag,32808,1.125483071
$module8_text_part,24580,0.971208010
```

## observer-2

Standard output:

```text
case,sample,parse_ns,query_ns,total_ns
1024,0,1350621000,215469000,1566090000
1024,1,1421285000,210498000,1631783000
1024,2,1287137000,203977000,1491114000
1024,3,1306145000,199451000,1505596000
```

Standard error (empty for successful ordinary runs):

```text
function,calls,inclusive_seconds
$module10_link_tree,4,0.445367000
$module10_order_tree,4,0.071376000
$module10_prepare,4,0.516773000
$module11_prepare,4,0.516806000
$module3_entries,4,0.000803000
$module4_scan,4096,0.590980015
$module8_allocate,28700,0.118664937
$module8_input_until,45108,0.487927082
$module8_name_part,45096,0.362919952
$module8_parse_input,4,4.848032000
$module8_read_token,45108,2.416486073
$module8_scan_token,45108,3.093903997
$module8_store_node,28700,0.057008998
$module8_tag,32808,1.150633997
$module8_text_part,24580,0.982428958
```

## ordinary-2

Standard output:

```text
case,sample,parse_ns,query_ns,total_ns
1024,0,1288268000,228901000,1517169000
1024,1,1297513000,203837000,1501350000
1024,2,1347887000,209218000,1557105000
1024,3,1318741000,222839000,1541580000
```

Standard error (empty for successful ordinary runs):

```text
```

## wrong

Standard output:

```text
case,sample,parse_ns,query_ns,total_ns
```

Standard error (empty for successful ordinary runs):

```text
extraction oracle mismatch
```

Wrong-oracle exit code: 1
