#!/bin/sh
# Focused source/saved and rejection coverage for named/default callback inference.
set -eu
compiler=${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}
case "$compiler" in /*) ;; *) compiler="$PWD/$compiler" ;; esac
work=$(mktemp -d "$PWD/build/named-callbacks.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
export PANACKELTY_VM_PATH="$PWD/panack-vm" PANACKELTY_COMPILER_PATH="$compiler"
mkdir "$work/cache" "$work/project"
chmod 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR="$work/cache" PANACKELTY_COMPILE_CACHE_TRACE=1
export PANACKELTY_COMPILE_CODE_CACHE=1
cp tests/fixtures/named_callback_inference/*.panack "$work/project/"
compile() {
    ./panack-vm run "$compiler" --local-compile-cache compile "$1" -o "$2"
}
accept() {
    name=$1; source=$2; expected=$3
    if ! compile "$source" "$work/$name.bc" > "$work/$name.out" 2> "$work/$name.err"; then
        cat "$work/$name.err" >&2; exit 1
    fi
    ./panack-vm check "$work/$name.bc" > "$work/verified"
    ./panack-vm run "$work/$name.bc" > "$work/saved.out" 2> "$work/saved.err"
    PANACKELTY_COMPILE_CACHE_TRACE=0 ./panack-vm run "$compiler" run "$source" > "$work/source.out" 2> "$work/source.err"
    cmp "$expected" "$work/saved.out"
    cmp "$work/saved.out" "$work/source.out"
    test ! -s "$work/saved.err"
    test ! -s "$work/source.err"
    printf 'callback acceptance: %s\n' "$name"
}
accept main "$work/project/main.panack" tests/fixtures/named_callback_inference/expected.stdout
compile "$work/project/main.panack" "$work/warm.bc" > "$work/warm.out" 2> "$work/warm.err"
cmp "$work/main.bc" "$work/warm.bc"
grep -q 'compile cache: hit' "$work/warm.err"
printf '\n// Recheck the caller against cached library signatures and bodies.\n' >> "$work/project/main.panack"
compile "$work/project/main.panack" "$work/rebound.bc" > "$work/rebound.out" 2> "$work/rebound.err"
./panack-vm run "$work/rebound.bc" > "$work/rebound.stdout"
cmp tests/fixtures/named_callback_inference/expected.stdout "$work/rebound.stdout"
grep -q 'compile cache: typed function hits ' "$work/rebound.err"
if grep -q 'compile cache: typed function hits 0' "$work/rebound.err"; then
    echo 'Callback fixture did not reuse imported typed bodies' >&2; exit 1
fi
accept worker "$work/project/worker.panack" tests/fixtures/named_callback_inference/worker.stdout
for name in named_arguments named_arguments_async; do
    accept "$name" "tests/functional/cases/$name/main.panack" "tests/functional/cases/$name/expected.stdout"
done
accept anonymous tests/fixtures/compiler_contracts/anonymous_functions/main.panack tests/fixtures/compiler_contracts/anonymous_functions/stdout.txt
accept anonymous-async tests/fixtures/compiler_contracts/anonymous_functions/async.panack tests/functional/cases/anonymous_functions_async/expected.stdout
reject() {
    name=$1; diagnostic=$2
    cat > "$work/project/$name.panack"
    if compile "$work/project/$name.panack" "$work/$name.bc" > "$work/$name.out" 2> "$work/$name.err"; then
        echo "Accepted invalid callback case: $name" >&2; exit 1
    fi
    test ! -e "$work/$name.bc"
    if ! grep -F "$diagnostic" "$work/$name.err" > /dev/null; then cat "$work/$name.err" >&2; exit 1; fi
    printf 'callback rejection: %s\n' "$name"
}
reject missing-input 'cannot determine the type of anonymous parameter' <<'SOURCE'
pure keep[T,R](callback:PureFn[T,R], unused:Nat=0):PureFn[T,R] {callback}
main():Void {f=keep(callback:(n)=>n); print(1)}
SOURCE
reject wrong-effect 'expected PureFn' <<'SOURCE'
pure apply[T](callback:PureFn[Nat,T], unused:Nat=0):T {callback(1)}
main():Void {print(apply(callback:(n:Nat):Nat => {print(n); n}))}
SOURCE
reject explicit-conflict 'named argument is PureFn[Nat,Nat], expected PureFn[Nat,Str]' <<'SOURCE'
pure apply[T](callback:PureFn[Nat,T], unused:Nat=0):T {callback(1)}
main():Void {print(apply[Str](callback:(n:Nat):Nat => n))}
SOURCE
reject conflicting-callbacks 'incompatible types' <<'SOURCE'
pure apply[T](first:PureFn[Nat,T], second:PureFn[Nat,T]):T {first(1)}
main():Void {print(apply(first:(n:Nat):Nat=>n,second:(n:Nat):Str=>"wrong"))}
SOURCE
reject receiving-type 'cannot infer type parameter' <<'SOURCE'
pure identity[T](value:T, unused:Nat=0):T {value}
main():Void {value:[Nat]=identity(value:[]); print(value)}
SOURCE
reject wrong-receiver 'Str' <<'SOURCE'
import "library.panack" as library
main():Void {box=library.Box(1); print(box.convert(callback:(n:Str):Str=>n))}
SOURCE
reject mutable-capture 'mutable' <<'SOURCE'
pure apply[T](callback:PureFn[Nat,T], unused:Nat=0):T {callback(1)}
main():Void {mut n=1; print(apply(callback:(x:Nat):Nat=>n+x))}
SOURCE
reject duplicate-label 'parameter supplied more than once' <<'SOURCE'
pure apply[T](callback:PureFn[Nat,T], unused:Nat=0):T {callback(1)}
main():Void {print(apply(callback:(n:Nat):Nat=>n,callback:(n:Nat):Nat=>n))}
SOURCE
reject unknown-label 'unknown named argument' <<'SOURCE'
pure apply[T](callback:PureFn[Nat,T], unused:Nat=0):T {callback(1)}
main():Void {print(apply(callback:(n:Nat):Nat=>n,typo:0))}
SOURCE
reject unproven-guard 'guard is not proven' <<'SOURCE'
type Positive = Nat where n => n > 0
pure apply[T](callback:PureFn[Nat,T], value:Positive):T {callback(value)}
main():Void {mut n=1; if n>0 {print(apply(callback:if true {n=0; (x:Nat):Nat=>x} else {(x:Nat):Nat=>x},value:n))}}
SOURCE
reject worker-escape 'worker results cannot contain capabilities' <<'SOURCE'
import stdlib/workers as workers
async main():Unit {
  result=await workers.scope(async (scope:workers.Scope):Result[workers.Scope,Str]=>{Ok(scope)})
  ()
}
SOURCE
printf '%s\n' 'Named/default callback inference, safety and cache checks passed.'
