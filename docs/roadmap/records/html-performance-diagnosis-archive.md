# HTML diagnosis reproduction archive

Diagnostic sources and raw observations for the [cost report](html-performance-diagnosis.md). These are archived experimental inputs, not a supported profiler or production changes.

## Reproduction procedure

Use the product baseline `247bd77aea2e45dcefb66b2db2d2d017c5c75378` on arm64
macOS with the ordinary repository native dependencies. The actual checkout was
`255d4fae36b6affcdcfd3df1aeda874f3ab92dbb`; the intervening changes were records
only. Production parser, VM and compiler sources were verified identical.

Restore each source block below to `build/html-diagnosis/`, removing its `.txt`
suffix. Copy `src/vm/value.c` to `build/html-diagnosis/count_value.c`, then apply
the archived two-path counting patch explicitly to that copy with
`patch build/html-diagnosis/count_value.c < build/html-diagnosis/count_value.patch`
(after restoring that patch block without its `.txt` suffix). Build the three explicit
targets with `make -f build/html-diagnosis/diagnostic.mk`: `ordinary-vm`,
`observer-vm` and `count-vm`, each prefixed with `build/html-diagnosis/`.
They use the same native objects and ordinary Makefile flags (`-O2`), apart from
the archived observer/count objects. Do not install these diagnostic VMs.

Native compiler: Apple clang 21.0.0 (`clang-2100.1.1.101`), target
`arm64-apple-darwin25.5.0`. Effective compile flags:
`-I/opt/homebrew/opt/openssl@3/include -pthread -O2 -std=c11 -Wall -Wextra -Werror -pedantic`.
Link flags: `-O2 -lcurl -pthread -lz /opt/homebrew/opt/openssl@3/lib/libcrypto.a`.
Observer objects add the macro shown in `diagnostic.mk`; the counting copy adds
`-Isrc/vm`. No LTO, PGO or alternative allocator was enabled.

After restoring the archived files, these are the compile/run forms (not a request
to rerun an already completed diagnosis):

```sh
make -f build/html-diagnosis/diagnostic.mk panack-vm build/html-diagnosis/ordinary-vm build/html-diagnosis/observer-vm build/html-diagnosis/count-vm
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
export PANACKELTY_COMPILE_CACHE_DIR="$PWD/build/html-diagnosis/cache"
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 180 ./bin/panack compile tests/html_extraction_profile.panack -o build/html-diagnosis/extract.bc
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 180 ./bin/panack compile build/html-diagnosis/long_text.panack -o build/html-diagnosis/long_text.bc
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 180 ./bin/panack compile build/html-diagnosis/real_page.panack -o build/html-diagnosis/real_page.bc
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 60 build/html-diagnosis/ordinary-vm run build/html-diagnosis/extract.bc check 1024
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 60 build/html-diagnosis/count-vm run build/html-diagnosis/long_text.bc check 128
/usr/bin/perl -e 'alarm shift; exec @ARGV or die $!;' 60 build/html-diagnosis/ordinary-vm run build/html-diagnosis/real_page.bc
```

Substitute the VM and arguments according to the finite run schedule below;
redirect stdout and stderr to the named result files. External invocation form:
`build/html-diagnosis/comparison-env/bin/python build/html-diagnosis/real_page_comparison.py html.parser`.

Compile `tests/html_extraction_profile.panack` to `extract.bc`, and the two
archived Panackelty programs to `long_text.bc` and `real_page.bc`, all inside
`build/html-diagnosis/`. Use `./bin/panack compile SOURCE -o OUTPUT` with
`PANACKELTY_BOOTSTRAP_ROOT` set to the repository root and a disposable
`PANACKELTY_COMPILE_CACHE_DIR`. The compiler seed is bytecode v10; hashes below
identify the actual seed, outputs and diagnostic executables.

Run saved bytecode directly with the selected VM. E1 uses `extract.bc check 1024`
in ordinary/observer/observer/ordinary order, after one observer `check 128`
smoke run. E2 uses ordinary VMs in original/long/long/original order; original
arguments are `extract.bc check 1024`, long arguments `long_text.bc check 128`.
Run one count VM process for each E2 variant. E3 uses `real_page.bc` without
arguments in ordinary/count/count/ordinary order and one ordinary `--wrong`
negative control. All invocations run serially from the repository root, with
stdout and stderr captured separately. Apply a 60-second process deadline and
180-second compilation deadline; the local runs used a thin Perl alarm/exec
wrapper because GNU timeout was unavailable. No confirmation runs were needed.

For E3 external context, create an isolated environment from
`tests/comparisons/crawl-requirements.txt`, then run the archived comparison once
for each `html.parser`, `lxml`, `html5lib`, `parsel/lxml` argument. Python is used
only to measure those external libraries. The recorded environment is below.

Observer totals include four calls, including warm-up. Ordinary medians exclude
sample zero. The timer starts after initial frame registration, includes
local-slot and argument setup, and ends before the function's own frame release;
child release can appear in its parent's time.
The fixed pointer cache assumes one serial Program and is not a general profiler.

Three-second native samples during the E2 counted processes showed VM dispatch,
free, malloc and release among the leading frames. Full stack dumps are omitted
because they contain machine-local paths and addresses; they were corroboration
only and support no quantitative raw-parser CPU claim. Leading sample counts:

| Frame | Original | Long text |
| --- | ---: | ---: |
| vm_execution_advance | 321 | 328 |
| free | 268 | 290 |
| malloc_tiny | 203 | 251 |
| release | 123 | 138 |

These whole-process sample counts are not a complete partition or percentages.

## count_observer.h.txt

````text
/* Disposable diagnostic observer using the existing test-only frame hooks. */
#include <stdio.h>
#include <stdint.h>
#include <time.h>
typedef struct { Function *fn; char name[160]; int selected; unsigned long calls; double elapsed; } HtmlProbe;
unsigned html_raw_depth;
unsigned long long html_value_counts[29];
static HtmlProbe html_probes[4096];
static bool html_probe_ready;
static double html_probe_now(void) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now)) abort();
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}
static void html_probe_dump(void) { if(html_raw_depth) abort();
    for (size_t k=0;k<29;k++) if(html_value_counts[k]) fprintf(stderr,"value_kind_%zu,%llu,allocations\n", k, html_value_counts[k]);
    fputs("function,calls,inclusive_seconds\n", stderr);
    for (size_t i=0;i<4096;i++) if (html_probes[i].calls)
        fprintf(stderr,"%s,%lu,%.9f\n",html_probes[i].name,html_probes[i].calls,html_probes[i].elapsed);
}
static HtmlProbe *html_probe_select(Function *fn) {
    if (!html_probe_ready) { if (atexit(html_probe_dump)) abort(); html_probe_ready=true; }
    size_t i=((uintptr_t)fn >> 4) % 4096;
    size_t probes=0; while (html_probes[i].fn && html_probes[i].fn != fn) { if (++probes==4096) abort(); i=(i+1)%4096; }
    HtmlProbe *p=&html_probes[i];
    if (p->fn) return p->selected ? p : NULL;
    p->fn=fn; if (strlen(fn->name)>=sizeof(p->name)) abort(); strcpy(p->name,fn->name);
    const char *name=fn->name;
    if (!strncmp(name,"$module",7)) { const char *s=strchr(name,'_'); if(s) name=s+1; }
    const char *selected[]={"parse_input","scan_token","read_token","input_until","tag","text_part","name_part","scan","allocate","store_node","prepare","order_tree","link_tree","materialise","entries"};
    for(size_t k=0;k<sizeof(selected)/sizeof(selected[0]);k++)
        if(!strcmp(name,selected[k])) { p->selected=1; break; }
    return p->selected ? p : NULL;
}
#define VM_TEST_FRAME_FIELDS HtmlProbe *html_probe; double html_probe_start;
#define VM_TEST_FRAME_ENTER(frame,function,arguments) do { \
    (frame)->html_probe=html_probe_select(function); \
    if((frame)->html_probe) (frame)->html_probe_start=html_probe_now(); if ((frame)->html_probe && strstr((function)->name,"_parse_input")) html_raw_depth++; \
} while(0)
#define VM_TEST_FRAME_RETURN(frame,function) do { \
    if((frame)->html_probe) { (frame)->html_probe->elapsed+=html_probe_now()-(frame)->html_probe_start; (frame)->html_probe->calls++; if(strstr((function)->name,"_parse_input")) html_raw_depth--; } \
} while(0)
#define VM_TEST_FRAME_FREE(frame) ((void)(frame))

````

## count_value.patch.txt

````text
--- src/vm/value.c
+++ build/html-diagnosis/count_value.c
@@ -26,0 +27,2 @@
+extern unsigned html_raw_depth;
+extern unsigned long long html_value_counts[29];
@@ -30 +32 @@
-    if (v) {
+    if (v) { if (html_raw_depth) { if ((unsigned)kind >= 29) abort(); html_value_counts[kind]++; }
@@ -705,0 +708 @@
+    if (html_raw_depth) { if ((unsigned)kind >= 29) abort(); html_value_counts[kind]++; }

````

## diagnostic.mk.txt

````text
include Makefile
build/html-diagnosis/observer.o: src/vm/execute.c build/html-diagnosis/observer.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -DPANACK_VM_TEST_OBSERVER='"../../build/html-diagnosis/observer.h"' -c $< -o $@
build/html-diagnosis/observer-vm: build/html-diagnosis/observer.o $(filter-out build/vm/execute.o,$(VM_LINK_OBJECTS))
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)
build/html-diagnosis/ordinary-vm: $(VM_LINK_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)
build/html-diagnosis/count-observer.o: src/vm/execute.c build/html-diagnosis/count_observer.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -DPANACK_VM_TEST_OBSERVER='"../../build/html-diagnosis/count_observer.h"' -c $< -o $@
build/html-diagnosis/count-value.o: build/html-diagnosis/count_value.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(VM_WARNINGS) -Isrc/vm -c $< -o $@
build/html-diagnosis/count-vm: build/html-diagnosis/count-observer.o build/html-diagnosis/count-value.o $(filter-out build/vm/execute.o build/vm/value.o,$(VM_LINK_OBJECTS))
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

````

## identity.txt

````text
aa6eba6b2504efdf8ed587f7fd8f797d7c8539d25dddf2dccab183195a34ed84  build/html-diagnosis/count-vm
7efb03c66cf153a5292ddb2da472652c903ef0b52c07ac2bab8b129c7744950c  build/html-diagnosis/observer-vm
266f747c4f5f3ceb25e3664aedc9dcc9e4369bec880b129fee596ec67baad9ac  build/html-diagnosis/ordinary-vm
9488ef6db3299f18fd315779ddda64f242d6863787cb228bb555ae516c3f1328  build/html-diagnosis/extract.bc
40ffb788c9e8e6078cd0f605fb6f50786360f8d641dad237394c35f22d900169  build/html-diagnosis/long_text.bc
64f1b611c4d36fc38967975ed00c0da25f51735d2157e6896ec01470d8f25fbe  build/html-diagnosis/real_page.bc
64984ac640052ef9565838f692254fd71f70c5bdf23fe376b88d14b4625bdb88  tests/fixtures/html_real_sites/pages/w3c-uri.html
87b63aed98023a5513fbdd8a871835757e3700be53596a45afab3cc67b460765  src/vm/value.c
Python 3.15.2
aiodns==4.0.4
aioftp==0.28.3
aiohappyeyeballs==2.7.1
aiohttp==3.14.5
aiosignal==1.4.0
attrs==26.1.0
Automat==25.4.16
beautifulsoup4==4.15.0
brotli==1.2.1
certifi==2026.11.20
cffi==2.1.1
charset-normalizer==3.5.3
constantly==23.10.4
cryptography==51.0.1
cssselect==1.6.0
defusedxml==0.7.1
filelock==4.6.2
formerly==0.1.0
frostwork==0.2.2
frozenlist==1.8.0
html5lib==1.1
hyperlink==21.0.0
idna==3.22
Incremental==24.11.0
itemadapter==0.14.0
itemloaders==1.5.0
jmespath==1.1.0
lxml==6.2.1
multidict==7.3.0
packaging==26.4
parsel==1.12.1
platformdirs==4.16.0
propcache==0.5.4
Protego==0.7.0
pycares==5.2.1
pycparser==3.12
PyDispatcher==2.0.7
pyOpenSSL==26.5.1
queuelib==1.10.0
requests==2.34.2
requests-file==3.0.1
Scrapy==2.20.0
service-identity==26.1.0
six==1.17.0
soupsieve==4.1.5
tldextract==5.4.0
Twisted==26.10.0
typing_extensions==4.16.0
urllib3==2.8.1
w3lib==2.6.0
webencodings==0.6.1
yarl==1.25.1
zope.interface==8.7
arm64
ProductName:		macOS
ProductVersion:		26.5
BuildVersion:		25F71
1ec999d2f885f24cd7287c006b9c470290335bab9ed8cafd87f2f336fe78301e  bootstrap/compiler-v10.bc
2f30c9e439c61b21f93f94ebd4a22e0e951873ea2140d56e8cd2be057b23a615  src/compiler/main.panack

````

## long_text.panack.txt

````text
// Bounded public-API extraction profile. Generation is outside the timed region.
import project/packages/html/src/html as html
import stdlib/time as time
import stdlib/host as host

pure padding(index: Nat): Str {
  mut value = ""
  for slot in 0..861 { value += "x" }
  if index < 72 { value += "x" }
  value
}
pure fixture(count: Nat): Str {
  mut source = "<!doctype html><html><head><title>Catalogue</title></head><body><main>"
  for index in 0..count {
    source += "<article data-id=\"${index}\"><h2>Café &amp; tea ${index}${padding(index)}</h2><a href=\"/product/${index}\">Details</a><p class=\"price\">£12.50</p></article>"
  }
  source + "</main></body></html>"
}
pure extract(document: html.Document): Result[[[Str]],Str] {
  cards <- document.select("article") or problem { return Error(problem.render()) }
  mut rows: [[Str]] = []
  for card in cards {
    title <- card.select_first("h2") or problem { return Error(problem.render()) }
    link <- card.select_first("a[href]") or problem { return Error(problem.render()) }
    price <- card.select_first(".price") or problem { return Error(problem.render()) }
    heading = match title { Some(element) => element, None() => { return Error("missing title") } }
    anchor = match link { Some(element) => element, None() => { return Error("missing link") } }
    amount = match price { Some(element) => element, None() => { return Error("missing price") } }
    name <- heading.text() or problem { return Error(problem.render()) }
    value <- amount.text() or problem { return Error(problem.render()) }
    rows = rows.append([card.attribute("data-id") ?? "", name, anchor.attribute("href") ?? "", value])
  }
  Ok(rows)
}
run(): Result[Unit,Str] {
  args = host.arguments()
  if args.len() < 2 || args.len() > 3 { return Error("Usage: html_extraction_profile check|html 128|512|1024 [--wrong]") }
  mut count = 0
  for candidate in [128,512,1024] { if args[1] == "${candidate}" { count = candidate } }
  if count == 0 || (args[0] != "check" && args[0] != "html") || (args.len() == 3 && args[2] != "--wrong") { return Error("invalid profile arguments") }
  if count != 128 { return Error("long-text diagnostic requires128 cards") }
  source = fixture(count)
  if source.encode_utf8().length() != 125785 { return Error("fixed-byte oracle mismatch") }
  if args[0] == "html" { print(source); return Ok(()) }
  mut expected: [[Str]] = []
  for index in 0..count { expected = expected.append(["${index}","Café & tea ${index}${padding(index)}","/product/${index}","£12.50"]) }
  if args.len() == 3 { expected = expected.append(["wrong"]) }
  print("cards,sample,parse_ns,query_extract_ns,total_ns")
  // Sample zero is a checked warm-up, retained in raw evidence but excluded from medians.
  for sample in 0..4 {
    start <- time.now() or problem { return Error("clock unavailable") }
    document <- html.parse(source) or problem { return Error("parse: ${problem.detail}") }
    parsed <- time.now() or problem { return Error("clock unavailable") }
    rows <- extract(document)
    end <- time.now() or problem { return Error("clock unavailable") }
    if rows != expected { return Error("extraction oracle mismatch") }
    elapsed = end.difference(start).as_nanoseconds()
    parse_ns = parsed.difference(start).as_nanoseconds()
    query_ns = end.difference(parsed).as_nanoseconds()
    print("${count},${sample},${parse_ns},${query_ns},${elapsed}")
  }
  Ok(())
}
main(): Unit { run() or problem { host.stderr(problem); host.exit(1) }; () }

````

## observer.h.txt

````text
/* Disposable diagnostic observer using the existing test-only frame hooks. */
#include <stdio.h>
#include <stdint.h>
#include <time.h>
typedef struct { Function *fn; char name[160]; int selected; unsigned long calls; double elapsed; } HtmlProbe;
static HtmlProbe html_probes[4096];
static bool html_probe_ready;
static double html_probe_now(void) {
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now)) abort();
    return (double)now.tv_sec + (double)now.tv_nsec / 1e9;
}
static void html_probe_dump(void) {
    fputs("function,calls,inclusive_seconds\n", stderr);
    for (size_t i=0;i<4096;i++) if (html_probes[i].calls)
        fprintf(stderr,"%s,%lu,%.9f\n",html_probes[i].name,html_probes[i].calls,html_probes[i].elapsed);
}
static HtmlProbe *html_probe_select(Function *fn) {
    if (!html_probe_ready) { if (atexit(html_probe_dump)) abort(); html_probe_ready=true; }
    size_t i=((uintptr_t)fn >> 4) % 4096;
    size_t probes=0; while (html_probes[i].fn && html_probes[i].fn != fn) { if (++probes==4096) abort(); i=(i+1)%4096; }
    HtmlProbe *p=&html_probes[i];
    if (p->fn) return p->selected ? p : NULL;
    p->fn=fn; if (strlen(fn->name)>=sizeof(p->name)) abort(); strcpy(p->name,fn->name);
    const char *name=fn->name;
    if (!strncmp(name,"$module",7)) { const char *s=strchr(name,'_'); if(s) name=s+1; }
    const char *selected[]={"parse_input","scan_token","read_token","input_until","tag","text_part","name_part","scan","allocate","store_node","prepare","order_tree","link_tree","materialise","entries"};
    for(size_t k=0;k<sizeof(selected)/sizeof(selected[0]);k++)
        if(!strcmp(name,selected[k])) { p->selected=1; break; }
    return p->selected ? p : NULL;
}
#define VM_TEST_FRAME_FIELDS HtmlProbe *html_probe; double html_probe_start;
#define VM_TEST_FRAME_ENTER(frame,function,arguments) do { \
    (frame)->html_probe=html_probe_select(function); \
    if((frame)->html_probe) (frame)->html_probe_start=html_probe_now(); \
} while(0)
#define VM_TEST_FRAME_RETURN(frame,function) do { \
    if((frame)->html_probe) { (frame)->html_probe->elapsed+=html_probe_now()-(frame)->html_probe_start; (frame)->html_probe->calls++; } \
} while(0)
#define VM_TEST_FRAME_FREE(frame) ((void)(frame))

````

## real_page.panack.txt

````text
import project/packages/html/src/html as html
import stdlib/time as time
import stdlib/host as host
import stdlib/filesystem as files
import stdlib/path as paths
import stdlib/encoding/utf8 as utf8
pure text(document: html.Document, selector: Str): Result[Str,Str] {
  found <- document.select_first(selector) or problem { return Error(problem.render()) }
  Some(element) <- found {
    value <- element.text() or problem { return Error(problem.render()) }
    return Ok(value)
  }
  Error("missing selected element")
}
pure extract(document: html.Document): Result[[Str],Str] {
  title <- text(document,"title")
  heading <- text(document,"h1")
  found <- document.select_first("a[href=\"Structure.html\"]") or problem { return Error(problem.render()) }
  Some(link) <- found { return Ok([title,heading,link.attribute("href") ?? ""]) }
  Error("missing link")
}
run(): Result[Unit,Str] {
  args = host.arguments()
  if args != [] && args != ["--wrong"] { return Error("unexpected arguments") }
  path <- paths.from_text("tests/fixtures/html_real_sites/pages/w3c-uri.html") or problem { return Error("invalid fixed path") }
  data <- files.read(path,262144) or problem { return Error(problem.render()) }
  if data.length() != 18910 { return Error("wrong fixture size") }
  source <- utf8.decode(data) or problem { return Error("invalid fixture encoding") }
  expected = ["Hypertext Style: Cool URIs don't change.","Cool URIs don't change",if args == ["--wrong"] { "wrong" } else { "Structure.html" }]
  print("sample,parse_ns,query_ns,total_ns")
  for sample in 0..4 {
    start <- time.now() or problem { return Error("clock") }
    document <- html.parse(source) or problem { return Error(problem.detail) }
    parsed <- time.now() or problem { return Error("clock") }
    row <- extract(document)
    end <- time.now() or problem { return Error("clock") }
    if row != expected { return Error("real-page oracle mismatch") }
    parse_ns = parsed.difference(start).as_nanoseconds()
    query_ns = end.difference(parsed).as_nanoseconds()
    total_ns = end.difference(start).as_nanoseconds()
    print("${sample},${parse_ns},${query_ns},${total_ns}")
  }
  Ok(())
}
main(): Unit { run() or problem { host.stderr(problem); host.exit(1) }; () }

````

## real_page_comparison.py.txt

````text
"""Isolated external comparison of one pinned page; no network requests."""
import gc
import sys
import time
from pathlib import Path
backend = sys.argv[1]
assert backend in ('html.parser','lxml','html5lib','parsel/lxml')
source = Path('tests/fixtures/html_real_sites/pages/w3c-uri.html').read_text(encoding='utf-8')
expected = ["Hypertext Style: Cool URIs don't change.","Cool URIs don't change","Structure.html"]
if backend == 'parsel/lxml':
    from parsel import Selector
    def extract():
        doc = Selector(source)
        return [doc.css('title')[0].xpath('string(.)').get(), doc.css('h1')[0].xpath('string(.)').get(), doc.css('a[href="Structure.html"]')[0].attrib['href']]
else:
    from bs4 import BeautifulSoup
    def extract():
        doc = BeautifulSoup(source,backend)
        return [doc.select_one('title').get_text(),doc.select_one('h1').get_text(),doc.select_one('a[href="Structure.html"]')['href']]
print('backend,sample,total_ns')
for sample in range(7):
    gc.collect()  # Deliberate, disclosed exclusion of between-sample cyclic reclamation.
    start = time.perf_counter_ns()
    row = extract()
    elapsed = time.perf_counter_ns()-start
    assert row == expected, (backend,row)
    print(f'{backend},{sample},{elapsed}')
    del row

````

## results.txt

````text

FILE e1-0-ordinary.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,1891057000,227953000,2119010000
1024,1,1926453000,248072000,2174525000
1024,2,1974885000,257904000,2232789000
1024,3,2038610000,230375000,2268985000

FILE e1-1-observer.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,1880396000,224995000,2105391000
1024,1,1874245000,225996000,2100241000
1024,2,1881984000,251441000,2133425000
1024,3,1921845000,225039000,2146884000

FILE e1-1-observer.phases
function,calls,inclusive_seconds
$module10_link_tree,4,1.318262000
$module10_order_tree,4,0.067873000
$module10_prepare,4,1.386162000
$module11_prepare,4,1.386192000
$module3_entries,4,0.000784000
$module4_scan,4096,0.579846974
$module8_allocate,28700,0.116456991
$module8_input_until,45108,0.482780952
$module8_name_part,45096,0.355551969
$module8_parse_input,4,6.163712000
$module8_read_token,45108,3.768952028
$module8_scan_token,45108,4.438467988
$module8_store_node,28700,0.055519035
$module8_tag,32808,1.734917991
$module8_text_part,24580,2.356286972

FILE e1-2-observer.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,1953140000,231652000,2184792000
1024,1,1866000000,226766000,2092766000
1024,2,1886053000,239766000,2125819000
1024,3,1855940000,232199000,2088139000

FILE e1-2-observer.phases
function,calls,inclusive_seconds
$module10_link_tree,4,1.367616000
$module10_order_tree,4,0.070693001
$module10_prepare,4,1.438338000
$module11_prepare,4,1.438368000
$module3_entries,4,0.000834000
$module4_scan,4096,0.571866991
$module8_allocate,28700,0.118016969
$module8_input_until,45108,0.482329096
$module8_name_part,45096,0.350709948
$module8_parse_input,4,6.113692999
$module8_read_token,45108,3.727853974
$module8_scan_token,45108,4.397110020
$module8_store_node,28700,0.057135074
$module8_tag,32808,1.715822016
$module8_text_part,24580,2.327773973

FILE e1-3-ordinary.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,1973889000,249134000,2223023000
1024,1,1943784000,229171000,2172955000
1024,2,1864154000,236129000,2100283000
1024,3,1894011000,243828000,2137839000

FILE e1-smoke.out
cards,sample,parse_ns,query_extract_ns,total_ns
128,0,241338000,30486000,271824000
128,1,227201000,28580000,255781000
128,2,213148000,28121000,241269000
128,3,263339000,27994000,291333000

FILE e1-smoke.phases
function,calls,inclusive_seconds
$module10_link_tree,4,0.108043001
$module10_order_tree,4,0.009358999
$module10_prepare,4,0.117430000
$module11_prepare,4,0.117464000
$module3_entries,4,0.000835000
$module4_scan,512,0.077643996
$module8_allocate,3612,0.014048013
$module8_input_until,5684,0.064710953
$module8_name_part,5672,0.048510020
$module8_parse_input,4,0.826210999
$module8_read_token,5684,0.501123029
$module8_scan_token,5684,0.592268006
$module8_store_node,3612,0.005432986
$module8_tag,4136,0.228673030
$module8_text_part,3076,0.306628005

FILE e2-0-original.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,1933936000,222623000,2156559000
1024,1,1863681000,222780000,2086461000
1024,2,1854444000,229817000,2084261000
1024,3,1951098000,264480000,2215578000

FILE e2-1-long_text.out
cards,sample,parse_ns,query_extract_ns,total_ns
128,0,1607430000,27921000,1635351000
128,1,1645356000,28855000,1674211000
128,2,1634992000,29484000,1664476000
128,3,1709218000,27490000,1736708000

FILE e2-2-long_text.out
cards,sample,parse_ns,query_extract_ns,total_ns
128,0,1673187000,27979000,1701166000
128,1,1748606000,28659000,1777265000
128,2,1674579000,28445000,1703024000
128,3,1642957000,28559000,1671516000

FILE e2-3-original.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,1925254000,224132000,2149386000
1024,1,1926252000,233370000,2159622000
1024,2,1942729000,260216000,2202945000
1024,3,2059247000,229987000,2289234000

FILE e2-count-long_text.out
cards,sample,parse_ns,query_extract_ns,total_ns
128,0,1843153000,30367000,1873520000
128,1,1714558000,32276000,1746834000
128,2,1656249000,28712000,1684961000
128,3,1682225000,27819000,1710044000

FILE e2-count-long_text.phases
value_kind_3,1014336,allocations
value_kind_5,20574869,allocations
value_kind_6,11264,allocations
value_kind_8,955820,allocations
value_kind_11,23188,allocations
value_kind_12,4516776,allocations
value_kind_13,2860876,allocations
value_kind_14,7320832,allocations
value_kind_15,5672,allocations
value_kind_17,1015712,allocations
value_kind_18,506164,allocations
function,calls,inclusive_seconds
$module10_link_tree,4,0.112916000
$module10_order_tree,4,0.009347000
$module10_prepare,4,0.122287000
$module11_prepare,4,0.122322000
$module3_entries,4,0.000806000
$module4_scan,512,0.079760999
$module8_allocate,3612,0.013937007
$module8_input_until,5684,0.460985006
$module8_name_part,5672,0.047916996
$module8_parse_input,4,6.772444000
$module8_read_token,5684,6.054225996
$module8_scan_token,5684,6.541425985
$module8_store_node,3612,0.005296017
$module8_tag,4136,0.225553018
$module8_text_part,3076,5.668473985

FILE e2-count-original.out
cards,sample,parse_ns,query_extract_ns,total_ns
1024,0,2108259000,251849000,2360108000
1024,1,1924749000,225553000,2150302000
1024,2,1901887000,228750000,2130637000
1024,3,2059795000,240862000,2300657000

FILE e2-count-original.phases
value_kind_3,1071680,allocations
value_kind_5,17060085,allocations
value_kind_6,90112,allocations
value_kind_8,564028,allocations
value_kind_11,184468,allocations
value_kind_12,1134808,allocations
value_kind_13,1756492,allocations
value_kind_14,5958496,allocations
value_kind_15,45096,allocations
value_kind_17,1083808,allocations
value_kind_18,527668,allocations
function,calls,inclusive_seconds
$module10_link_tree,4,1.405069000
$module10_order_tree,4,0.074204000
$module10_prepare,4,1.479304000
$module11_prepare,4,1.479337001
$module3_entries,4,0.000789000
$module4_scan,4096,0.621175996
$module8_allocate,28700,0.126558967
$module8_input_until,45108,0.516130014
$module8_name_part,45096,0.376428010
$module8_parse_input,4,6.505579000
$module8_read_token,45108,3.984008971
$module8_scan_token,45108,4.699564986
$module8_store_node,28700,0.059948015
$module8_tag,32808,1.826908953
$module8_text_part,24580,2.486925025

FILE e3-0-ordinary.out
sample,parse_ns,query_ns,total_ns
0,276805000,1150000,277955000
1,246525000,1079000,247604000
2,255016000,1040000,256056000
3,249404000,1112000,250516000

FILE e3-1-count.out
sample,parse_ns,query_ns,total_ns
0,279904000,1566000,281470000
1,307440000,1766000,309206000
2,322114000,1373000,323487000
3,287232000,1300000,288532000

FILE e3-1-count.phases
value_kind_3,166632,allocations
value_kind_5,2918886,allocations
value_kind_8,151797,allocations
value_kind_11,8700,allocations
value_kind_12,568468,allocations
value_kind_13,448652,allocations
value_kind_14,1081280,allocations
value_kind_15,1248,allocations
value_kind_17,159548,allocations
value_kind_18,84832,allocations
function,calls,inclusive_seconds
$module10_link_tree,4,0.061164001
$module10_order_tree,4,0.004506000
$module10_prepare,4,0.065694001
$module11_prepare,4,0.065727000
$module3_entries,4,0.000869000
$module8_allocate,1616,0.015048004
$module8_input_until,2180,0.077742006
$module8_name_part,1248,0.011182989
$module8_parse_input,4,1.130184000
$module8_read_token,2180,0.942293013
$module8_scan_token,2180,1.030207004
$module8_store_node,1616,0.011603999
$module8_tag,1152,0.037470988
$module8_text_part,1116,0.857234000

FILE e3-2-count.out
sample,parse_ns,query_ns,total_ns
0,283556000,1132000,284688000
1,261358000,1126000,262484000
2,263701000,1134000,264835000
3,272073000,1208000,273281000

FILE e3-2-count.phases
value_kind_3,166632,allocations
value_kind_5,2918886,allocations
value_kind_8,151797,allocations
value_kind_11,8700,allocations
value_kind_12,568468,allocations
value_kind_13,448652,allocations
value_kind_14,1081280,allocations
value_kind_15,1248,allocations
value_kind_17,159548,allocations
value_kind_18,84832,allocations
function,calls,inclusive_seconds
$module10_link_tree,4,0.050714000
$module10_order_tree,4,0.003900000
$module10_prepare,4,0.054633000
$module11_prepare,4,0.054661000
$module3_entries,4,0.000804000
$module8_allocate,1616,0.013263004
$module8_input_until,2180,0.071310010
$module8_name_part,1248,0.009826994
$module8_parse_input,4,1.025342000
$module8_read_token,2180,0.854678990
$module8_scan_token,2180,0.935448994
$module8_store_node,1616,0.010116993
$module8_tag,1152,0.032554004
$module8_text_part,1116,0.779372999

FILE e3-3-ordinary.out
sample,parse_ns,query_ns,total_ns
0,281878000,1419000,283297000
1,343486000,1063000,344549000
2,250878000,1103000,251981000
3,250377000,1132000,251509000

FILE e3-html.parser.csv
backend,sample,total_ns
html.parser,0,61860708
html.parser,1,1215875
html.parser,2,1166958
html.parser,3,1270417
html.parser,4,1162875
html.parser,5,3984833
html.parser,6,1063709

FILE e3-html5lib.csv
backend,sample,total_ns
html5lib,0,43142375
html5lib,1,2338875
html5lib,2,2261542
html5lib,3,2236583
html5lib,4,2216209
html5lib,5,2276291
html5lib,6,2231375

FILE e3-lxml.csv
backend,sample,total_ns
lxml,0,41621917
lxml,1,848959
lxml,2,784833
lxml,3,827625
lxml,4,769458
lxml,5,747584
lxml,6,743834

FILE e3-parsel-lxml.csv
backend,sample,total_ns
parsel/lxml,0,448041
parsel/lxml,1,156917
parsel/lxml,2,126625
parsel/lxml,3,123375
parsel/lxml,4,115250
parsel/lxml,5,116958
parsel/lxml,6,100042

FILE e3-wrong.err
real-page oracle mismatch

FILE e3-wrong.out
sample,parse_ns,query_ns,total_ns

````
