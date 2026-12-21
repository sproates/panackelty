#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
printf hello | gzip -n > "$work/hello.gz"
printf '' | gzip -n > "$work/empty.gz"
node - "$work" <<'JS'
const fs=require('fs'),root=process.argv[2],data=fs.readFileSync(root+'/hello.gz');
fs.writeFileSync(root+'/truncated.gz',data.subarray(0,data.length-4));
const corrupt=Buffer.from(data);corrupt[corrupt.length-8]^=1;fs.writeFileSync(root+'/corrupt.gz',corrupt);
fs.writeFileSync(root+'/oversized',Buffer.alloc(65537,120));
JS
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/resource_errors/template.panack "$work"
