#!/bin/sh
# Focused Map slot/argument inference and source-positioned rejection checks.
set -eu
compiler=${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}
case "$compiler" in /*) ;; *) compiler="$PWD/$compiler" ;; esac
work=$(mktemp -d "$PWD/build/map-context.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
export PANACKELTY_VM_PATH="$PWD/panack-vm" PANACKELTY_COMPILER_PATH="$compiler"
mkdir "$work/cache" "$work/project"
chmod 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR="$work/cache" PANACKELTY_COMPILE_CACHE_TRACE=1 PANACKELTY_COMPILE_CODE_CACHE=1
cp tests/fixtures/map_context/*.panack "$work/project/"
compile() { ./panack-vm run "$compiler" --local-compile-cache compile "$1" -o "$2"; }
accept() {
    name=$1; source=$2; expected=$3
    if ! compile "$source" "$work/$name.bc" > "$work/$name.out" 2> "$work/$name.err"; then cat "$work/$name.err" >&2; exit 1; fi
    ./panack-vm check "$work/$name.bc" > "$work/verified"
    ./panack-vm run "$work/$name.bc" > "$work/saved.out" 2> "$work/saved.err"
    PANACKELTY_COMPILE_CACHE_TRACE=0 ./panack-vm run "$compiler" run "$source" > "$work/source.out" 2> "$work/source.err"
    cmp "$expected" "$work/saved.out"
    cmp "$work/saved.out" "$work/source.out"
    test ! -s "$work/saved.err"; test ! -s "$work/source.err"
    printf 'map context acceptance: %s\n' "$name"
}
accept main "$work/project/main.panack" tests/fixtures/map_context/expected.stdout
compile "$work/project/main.panack" "$work/warm.bc" > "$work/warm.out" 2> "$work/warm.err"
cmp "$work/main.bc" "$work/warm.bc"
grep -q 'compile cache: hit' "$work/warm.err"
printf '\n// Rebind the caller while reusing the imported generic body.\n' >> "$work/project/main.panack"
compile "$work/project/main.panack" "$work/rebound.bc" > "$work/rebound.out" 2> "$work/rebound.err"
./panack-vm run "$work/rebound.bc" > "$work/rebound.stdout"
cmp tests/fixtures/map_context/expected.stdout "$work/rebound.stdout"
grep -q 'compile cache: typed function hits ' "$work/rebound.err"
if grep -q 'compile cache: typed function hits 0' "$work/rebound.err"; then echo 'Map fixture did not reuse imported bodies' >&2; exit 1; fi
for name in map_access collections owned_intrinsics owned_core_methods; do
    accept "$name" "tests/functional/cases/$name/main.panack" "tests/functional/cases/$name/expected.stdout"
done
accept group-orders examples/group_orders.panack tests/functional/expected/examples/group_orders.stdout
reject() {
    name=$1; diagnostic=$2
    cat > "$work/project/$name.panack"
    if compile "$work/project/$name.panack" "$work/$name.bc" > "$work/$name.out" 2> "$work/$name.err"; then
        echo "Accepted invalid Map case: $name" >&2; exit 1
    else result=$?; test "$result" -eq 1; fi
    test ! -e "$work/$name.bc"
    if ! grep -F "$diagnostic" "$work/$name.err" > /dev/null; then cat "$work/$name.err" >&2; exit 1; fi
    if grep -q 'not completely checked' "$work/$name.err"; then cat "$work/$name.err" >&2; exit 1; fi
    printf 'map context rejection: %s\n' "$name"
}
reject wrong-value 'value to map_put is Option[Str], expected Option[Nat]' <<'SOURCE'
main():Void {values:Map[Str,Option[Nat]]=map(); print(values.put("bad",Some("bad")))}
SOURCE
reject wrong-key 'key to map_put is Nat, expected Str' <<'SOURCE'
main():Void {values:Map[Str,Option[Nat]]=map(); print(values.put(1,None()))}
SOURCE
reject numeric-conflict 'value to map_put is Int, expected Nat' <<'SOURCE'
main():Void {values:Map[Str,Nat]=map(); print(values.put("bad",-1))}
SOURCE
reject guarded-value 'value to map_put is Nat, expected guarded-value.panack:Positive' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {values:Map[Str,Positive]=map(); print(values.put("bad",0))}
SOURCE
reject nested-guarded-value 'Map.put value is Option[Nat], expected Option[nested-guarded-value.panack:Positive]' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {
  values:Map[Str,Option[Positive]]=map()
  print(values.put("bad",Some(0)))
}
SOURCE
grep -F 'nested-guarded-value.panack:4:26:' "$work/nested-guarded-value.err" > /dev/null
reject unproven-nested-value 'Cannot establish the required nested type' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {values:Map[Str,Option[Positive]]=map(); print(values.put("bad",Some(1)))}
SOURCE
reject nested-guarded-array 'Map.put value is Option[Array[Nat]], expected Option[Array[nested-guarded-array.panack:Positive]]' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {values:Map[Str,Option[[Positive]]]=map(); print(values.put("bad",Some([0])))}
SOURCE
reject nested-guarded-key 'Map.put key is Option[Nat], expected Option[nested-guarded-key.panack:Positive]' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {values:Map[Option[Positive],Str]=map(); print(values.put(Some(0),"bad"))}
SOURCE
reject nested-guard-unwrapping 'Map.put value is Option[nested-guard-unwrapping.panack:Positive], expected Option[Nat]' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {positive:Positive=1; values:Map[Str,Option[Nat]]=map(); print(values.put("guarded",Some(positive)))}
SOURCE
reject nested-guard-callback 'Map.put value is Option[Nat], expected Option[nested-guard-callback.panack:Positive]' <<'SOURCE'
type Positive=Nat where n=>n>0
main():Void {
  values:Map[Str,Option[Positive]]=map()
  callback=(n:Nat):Map[Str,Option[Positive]]=>values.put("bad",Some(n))
  print(callback(0))
}
SOURCE
test "$(grep -c 'Map.put value is' "$work/nested-guard-callback.err")" -eq 1
reject callback-key 'Map keys and Set elements cannot contain State cells or callbacks' <<'SOURCE'
main():Void {values=map().put((n:Nat):Nat=>n,1); print(values)}
SOURCE
reject empty-callback-key 'Map keys and Set elements cannot contain State cells or callbacks' <<'SOURCE'
main():Void {values:Map[Option[PureFn[Nat,Nat]],Nat]=map(); print(values.put(None(),1))}
SOURCE
reject late-callback-key 'Map keys and Set elements cannot contain State cells or callbacks' <<'SOURCE'
main():Void {values:Map[Option[PureFn[Nat,Nat]],Nat]=map().put(None(),1); print(values)}
SOURCE
reject empty-state-key 'Map keys and Set elements cannot contain State cells or callbacks' <<'SOURCE'
main():Void {values:Map[Option[State[Nat]],Nat]=map(); print(values.put(None(),1))}
SOURCE
reject void-value 'Void is not a value' <<'SOURCE'
main():Void {values:Map[Str,Nat]=map(); print(values.put("bad",print(1)))}
SOURCE
reject ambiguous-value 'cannot infer complete type for Map.put value; annotate the Map receiver or the supplied value' <<'SOURCE'
main():Void {
  print(map().put("none",None()))
}
SOURCE
grep -F 'ambiguous-value.panack:2:26:' "$work/ambiguous-value.err" > /dev/null
reject ambiguous-key 'cannot infer complete type for Map.put key; annotate the Map receiver or the supplied key' <<'SOURCE'
main():Void {print(map().put(None(),1))}
SOURCE
reject ambiguous-local 'cannot infer complete type for local values; add a type annotation' <<'SOURCE'
main():Void {values=map().put("none",None()); print(values)}
SOURCE
reject late-conflict 'incompatible inference constraints' <<'SOURCE'
main():Void {values=map().put("first",Some(1)).put("second",Some("wrong")); print(values)}
SOURCE
reject rigid-generic 'value to map_put is Option[Nat]' <<'SOURCE'
pure invalid[T](values:Map[Str,Option[T]]):Map[Str,Option[T]] {values.put("bad",Some(1))}
main():Void {print(1)}
SOURCE
printf '%s\n' 'Map context, safety, diagnostic positions and cache checks passed.'
