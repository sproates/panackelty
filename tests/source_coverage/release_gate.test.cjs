'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
test('release has no network dependency on coverage reports',()=>{
  const workflow=fs.readFileSync('.github/workflows/release.yml','utf8');
  assert.doesNotMatch(workflow,/source_coverage|panackelty-coverage|source-provenance|source-summary/);
  assert.equal(fs.existsSync('scripts/release_source_coverage.cjs'),false);
});
test('release requires exact identity, fresh or verified reused validation and native packages',()=>{
  const workflow=fs.readFileSync('.github/workflows/release.yml','utf8');
  assert.match(workflow,/sh scripts\/release_request.sh/);
  assert.match(workflow,/sh scripts\/release_validation_select.sh/);
  assert.match(workflow,/if: steps.validation.outputs.mode == 'fresh' && !inputs.rehearsal/);
  assert.match(workflow,/sh scripts\/release_evidence_capture.sh/);
  assert.match(fs.readFileSync('scripts/release_evidence_capture.sh','utf8'),/env -i .* VALIDATION_JOBS=2 make check/);
  assert.match(workflow,/case "\$VALIDATION_MODE" in fresh\|reused\) ;; \*\) exit 1 ;; esac/);
  assert.match(workflow,/sh scripts\/release_package_acquire.sh/);
  assert.match(workflow,/package:\n    needs: validate/);
  assert.match(workflow,/macos_installer:\n    name: Sign and notarise macOS installer\n    needs: package/);
  assert.match(workflow,/publish:\n    if: github.event_name != 'workflow_dispatch' \|\| !inputs.rehearsal\n    needs: \[validate, package, macos_installer\]/);
  assert.match(workflow,/target: linux-x86_64/);
  assert.match(workflow,/target: macos-arm64/);
  assert.match(workflow,/run: make package/);
});
