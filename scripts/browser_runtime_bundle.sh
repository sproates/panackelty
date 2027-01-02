#!/usr/bin/env bash
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
out="$root/build/browser-runtime"
rm -rf "$out"
mkdir -p "$out/vm" "$out/stdlib"

# The browser consumer needs the portable VM implementation but supplies its own
# host-capability adapter. Transport sources retain their portable capability
# rejection branches; native networking implementations are excluded by __wasi__.
vm_files='disassemble.c disassemble.h native_registry.inc digest.c digest.h gzip_stream.c gzip_stream.h filesystem_stage.c filesystem_stage.h bigint.c bigint.h buffer.c buffer.h builtins.c builtins.h builtins_collections.c builtins_http_state.c builtins_internal.h builtins_numeric.c builtins_text.c builtins_vm.c coverage.c coverage.h coverage_session.c coverage_session.h decode.c decode.h execute.c fault.h host.c host.h host_capabilities.h host_types.c host_types.h http_runtime.c http_runtime.h http_state.c http_state.h http_transport.c http_transport.h main.c numeric.c numeric.h platform.h program.c program.h schema.c schema.h snapshot.c snapshot.h typed_native.c typed_native.h process_async.c process_async.h render.c render.h root_read.c root_read.h console_read.c console_read.h console_write.c console_write.h state.c state.h tasks.c tasks.h tcp.c tcp.h tcp_server.c tcp_server.h utf8.c utf8.h value.c value.h verify.c verify.h vm.h'
# Cooperative worker/crawl execution is part of the VM even when the consumer
# rejects native host capabilities. Keep both implementations and declarations.
vm_files="$vm_files worker_group.c worker_group.h worker_queue.c worker_queue.h worker_service.c worker_service.h worker_wait.c worker_wait.h crawl_delivery.c crawl_delivery.h crawl_emitter.c crawl_emitter.h crawl_invocation.c crawl_invocation.h crawl_registry.c crawl_registry.h crawl_run.c crawl_run.h crawl_schedule.c crawl_schedule.h"
vm_files="$vm_files failure_report.c failure_report.h"
vm_files="$vm_files worker_scope.c worker_scope.h scoped_control.c scoped_control.h scoped_preview.c scoped_preview.h scoped_run.c scoped_run.h"
vm_files="$vm_files worker_channels.c worker_channels.h io_owner.h"
for file in $vm_files; do cp "$root/src/vm/$file" "$out/vm/$file"; done
# Reject an incomplete source bundle before publishing it. Every local header
# included by a bundled source must be present, including transitive includes.
for source in "$out"/vm/*.[ch]; do
  sed -n 's/^#include "\([^"]*\)".*/\1/p' "$source" | while IFS= read -r header; do
    if [ ! -f "$out/vm/$header" ]; then
      echo "browser-runtime bundle: missing $header (included by ${source##*/})" >&2
      exit 1
    fi
  done
done
cp "$root/bootstrap/compiler-v10.bc" "$out/compiler-v10.bc"
find "$root/src/stdlib" -type f -name '*.panack' | while IFS= read -r source; do
  relative=${source#"$root/src/stdlib/"}
  mkdir -p "$out/stdlib/$(dirname "$relative")"
  cp "$source" "$out/stdlib/$relative"
done
cp "$root/src/bytecode/FORMAT.md" "$out/BYTECODE_FORMAT.md"
cp "$root/LICENSE" "$out/LICENSE"

version=$(sed -n '1p' "$root/VERSION")
seed_sha=$(awk 'NR==1 {print $1}' "$root/bootstrap/compiler-v10.bc.sha256")
actual_seed=$(sha256sum "$out/compiler-v10.bc" 2>/dev/null | awk '{print $1}' || shasum -a 256 "$out/compiler-v10.bc" | awk '{print $1}')
[ "$seed_sha" = "$actual_seed" ]

hash_file() {
  if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1" | awk '{print $1}'; else shasum -a 256 "$1" | awk '{print $1}'; fi
}
{
  printf 'format=1\n'
  printf 'panackelty_version=%s\n' "$version"
  printf 'bytecode_version=10\n'
  printf 'supported_bytecode_versions=10,11\n'
  printf 'compiler_seed_sha256=%s\n' "$seed_sha"
  find "$out/vm" "$out/stdlib" -type f | LC_ALL=C sort | while read -r file; do
    printf 'sha256 %s %s\n' "$(hash_file "$file")" "${file#"$out/"}"
  done
  printf 'sha256 %s %s\n' "$(hash_file "$out/compiler-v10.bc")" compiler-v10.bc
  printf 'sha256 %s %s\n' "$(hash_file "$out/BYTECODE_FORMAT.md")" BYTECODE_FORMAT.md
} > "$out/MANIFEST"

# Consumer contract: the browser supplies the host-capability implementation.
[ ! -e "$out/vm/host_capabilities.c" ]
[ -e "$out/vm/host_capabilities.h" ]
[ -e "$out/vm/main.c" ]
[ -e "$out/vm/http_transport.c" ]
[ -e "$out/vm/http_transport.h" ]
grep -qx 'format=1' "$out/MANIFEST"
grep -qx "panackelty_version=$version" "$out/MANIFEST"
grep -qx 'bytecode_version=10' "$out/MANIFEST"
grep -qx 'supported_bytecode_versions=10,11' "$out/MANIFEST"
grep -qx "compiler_seed_sha256=$seed_sha" "$out/MANIFEST"
echo "browser-runtime bundle: ok"
