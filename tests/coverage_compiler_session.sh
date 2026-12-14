#!/bin/sh
# Reproduce SC4's real nested compiler acceptance fixture without transcript reuse.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-compiler-coverage.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
# Inventory coordinates use the entry directory as the project root.
# Put the compiler entry beside its project imports in a private copy.
unset PANACKELTY_BOOTSTRAP_ROOT
cp -R src "$work/src"
cp src/compiler/main.panack "$work/main.panack"
compiler="$work/main.panack"
source=tests/fixtures/compiler_contracts/coverage_session/main.panack
PANACKELTY_EXPERIMENTAL_TYPED=0 ./bin/panack compile "$source" -o "$work/main.bc"
./bin/panack inventory "$source" -o "$work/main.inv"
# The inventory still addresses v9 instructions. Produce that artifact locally.
PANACKELTY_EXPERIMENTAL_TYPED=0 ./bin/panack compile "$compiler" -o "$work/compiler.bc"
./bin/panack inventory "$compiler" -o "$work/compiler.inv"
./bin/panack coverage-session "$work/session" "$work/main.bc" "$work/main.inv" \
  "$work/compiler.bc" "$work/compiler.inv" -- "$work/compiler.bc" \
  tests/functional/cases/hello_world/main.panack > "$work/stdout"
printf 'ok\n' > "$work/expected"
cmp "$work/stdout" "$work/expected"
./bin/panack coverage-aggregate --source "$source" "$work/main.inv" \
  --source "$compiler" "$work/compiler.inv" \
  --session "$work/session" > "$work/report"
head -1 "$work/report" > "$work/header"
printf 'coverage: aggregate sessions=1 executions=2\n' > "$work/expected"
cmp "$work/header" "$work/expected"
awk -F '\t' '
  $3 == "function" && $4 == "compiler_main" && $5 == "observed" && $6 == 1 && $7 == 1 { main++ }
  $3 == "function" && $4 == "run_compiler_command" && $5 == "observed" && $6 == 1 && $7 == 1 { driver++ }
  $3 == "function" && $4 == "run_coverage_aggregate" && $5 == "observed" && $6 == 0 && $7 == 0 { unused++ }
  END { if (main != 1 || driver != 1 || unused != 1) exit 1 }
' "$work/report"
echo 'coverage compiler session: exact nested entries and unused command passed'
