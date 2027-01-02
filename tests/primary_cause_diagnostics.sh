#!/bin/sh
# Preserve rejection while reporting the cause rather than dependent symptoms.
set -eu
compiler=${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}
case "$compiler" in /*) ;; *) compiler="$PWD/$compiler" ;; esac
work=$(mktemp -d "$PWD/build/primary-causes.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
export PANACKELTY_VM_PATH="$PWD/panack-vm" PANACKELTY_COMPILER_PATH="$compiler"
compile() { ./panack-vm run "$compiler" compile "$work/$1.panack" -o "$work/$1.bc"; }
cat > "$work/library.panack" <<'SOURCE'
pub pure apply[T](callback:PureFn[Nat,T], unused:Nat=0):T {callback(1)}
SOURCE
cat > "$work/positive.panack" <<'SOURCE'
import "library.panack" as library
pure choose[T](a:T,b:T):T {a}
ordinary(callback:Fn[Nat,Nat]):Nat {callback(3)}
main():Void {
  print(choose(3,4))
  print(choose(1,-1))
  print(ordinary((n:Nat):Nat=>n+1))
  print(library.apply(callback:(n:Nat):Nat=>n+1))
}
SOURCE
compile positive > "$work/compile.out" 2> "$work/compile.err"
./panack-vm check "$work/positive.bc" > "$work/check.out"
./panack-vm run "$work/positive.bc" > "$work/saved.out"
./panack-vm run "$compiler" run "$work/positive.panack" > "$work/source.out"
printf '3\n1\n4\n2\n' > "$work/expected"
cmp "$work/expected" "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
reject() {
  name=$1
  cat > "$work/$name.panack"
  if compile "$name" > "$work/$name.out" 2> "$work/$name.err"; then
    echo "accepted invalid primary-cause case: $name" >&2; exit 1
  else status=$?; test "$status" -eq 1; fi
  test ! -e "$work/$name.bc"
  if grep -q 'not completely checked' "$work/$name.err"; then cat "$work/$name.err" >&2; exit 1; fi
  printf 'primary cause: %s\n' "$name"
}
count() {
  actual=$(grep -F -c "$2" "$work/$1.err" || true)
  if test "$actual" -ne "$3"; then cat "$work/$1.err" >&2; exit 1; fi
}
reject effect <<'SOURCE'
pure apply[T](f:PureFn[Nat,T]):T {f(1)}
main():Void {print(apply((n:Nat):Nat => {print(n); n}))}
SOURCE
count effect 'cannot infer type parameter' 0
count effect 'Callback effects must match' 1
count effect 'effect.panack:2:26:' 1
reject named-effect <<'SOURCE'
import "library.panack" as library
main():Void {print(library.apply(callback:(n:Nat):Nat => {print(n); n}))}
SOURCE
count named-effect 'cannot infer type parameter' 0
count named-effect 'Callback effects must match' 1
reject invalid-default <<'SOURCE'
pure apply[T](callback:PureFn[Nat,T], value:Nat="bad"):T {callback(value)}
main():Void {print(apply(callback:(n:Nat):Nat=>{print(n);n}))}
SOURCE
count invalid-default 'parameter default is Str, expected Nat' 1
reject async-effect <<'SOURCE'
async later(n:Nat):Nat {n}
pure apply[T](f:PureFn[Nat,T]):T {f(1)}
main():Void {print(apply(@later))}
SOURCE
count async-effect 'cannot infer type parameter' 0
count async-effect 'Callback effects must match' 1
reject unrelated-ambiguity <<'SOURCE'
pure apply[T,U](f:PureFn[Nat,T], absent:Option[U]):T {f(1)}
main():Void {print(apply((n:Nat):Nat=>{print(n); n},None()))}
SOURCE
count unrelated-ambiguity 'cannot infer type parameter T' 0
count unrelated-ambiguity 'cannot infer type parameter U' 1
count unrelated-ambiguity 'Callback effects must match' 1
reject independent-argument <<'SOURCE'
pure apply[T](f:PureFn[Nat,T], value:Nat):T {f(value)}
main():Void {print(apply((n:Nat):Nat=>{print(n); n},"bad"))}
SOURCE
count independent-argument 'cannot infer type parameter' 0
count independent-argument 'Callback effects must match' 1
count independent-argument 'argument 2 to apply is Str, expected Nat' 1
reject conflict <<'SOURCE'
pure choose[T](a:T,b:T):T {a}
main():Void {print(choose(1,"wrong"))}
SOURCE
count conflict 'inference for choose: incompatible types Nat and Str' 1
count conflict 'argument 2 to choose' 0
count conflict 'conflict.panack:2:29:' 1
reject default-conflict <<'SOURCE'
pure choose[T](a:T,b:T,unused:Nat=0):T {a}
main():Void {print(choose(1,"wrong"))}
SOURCE
count default-conflict 'named argument is Str, expected Nat' 1
count default-conflict 'inference for choose:' 0
count default-conflict 'parameter default' 0
count default-conflict 'argument 2 to choose' 0
reject reordered-conflict <<'SOURCE'
pure choose[T](a:T,b:T,unused:Nat=0):T {a}
main():Void {print(choose(b:"wrong",a:1))}
SOURCE
count reordered-conflict 'named argument is Str, expected Nat' 1
count reordered-conflict 'inference for choose:' 0
count reordered-conflict 'parameter default' 0
reject independent-named <<'SOURCE'
pure choose[T](a:T,b:T,count:Nat):T {a}
main():Void {print(choose(a:1,b:"wrong",count:"bad"))}
SOURCE
count independent-named 'named argument is Str, expected Nat' 2
count independent-named 'inference for choose:' 0
reject independent-effects <<'SOURCE'
pure apply[T,U](first:PureFn[Nat,T],second:PureFn[Nat,U]):T {first(1)}
main():Void {print(apply((n:Nat):Nat=>{print(n);n},(n:Nat):Nat=>{print(n);n}))}
SOURCE
count independent-effects 'Callback effects must match' 2
count independent-effects 'cannot infer type parameter' 0
reject independent-conflicts <<'SOURCE'
pure choose[T](a:T,b:T,c:T):T {a}
main():Void {print(choose(1,"wrong",true))}
SOURCE
count independent-conflicts 'inference for choose:' 2
count independent-conflicts 'argument 2 to choose' 0
count independent-conflicts 'argument 3 to choose' 0
reject conflict-and-fixed <<'SOURCE'
pure choose[T](a:T,b:T,c:Nat):T {a}
main():Void {print(choose(1,"wrong","bad"))}
SOURCE
count conflict-and-fixed 'inference for choose:' 1
count conflict-and-fixed 'argument 2 to choose' 0
count conflict-and-fixed 'argument 3 to choose is Str, expected Nat' 1
reject mixed-callback <<'SOURCE'
pure choose[T](seed:T,callback:PureFn[T,Nat]):T {seed}
main():Void {callback=(x:Str):Str=>x; print(choose(1,callback))}
SOURCE
count mixed-callback 'inference for choose:' 1
count mixed-callback 'argument 2 to choose is PureFn[Str,Str], expected PureFn[Nat,Nat]' 1
reject callback-conflict <<'SOURCE'
pure choose[T](seed:T,callback:PureFn[Nat,T]):T {seed}
main():Void {callback=(x:Nat):Str=>"wrong"; print(choose(1,callback))}
SOURCE
count callback-conflict 'inference for choose:' 1
count callback-conflict 'argument 2 to choose' 0
reject genuine-ambiguity <<'SOURCE'
pure identity[T](value:T):T {value}
main():Void {value:[Nat]=identity([]); print(value)}
SOURCE
count genuine-ambiguity 'cannot infer type parameter T' 1
count genuine-ambiguity 'Callback effects' 0
reject explicit-effect <<'SOURCE'
pure apply[T](f:PureFn[Nat,T]):T {f(1)}
main():Void {print(apply[Str]((n:Nat):Nat=>{print(n);n}))}
SOURCE
count explicit-effect 'cannot infer type parameter' 0
count explicit-effect 'expected PureFn[Nat,Str]' 1
count explicit-effect 'Callback effects must match' 1
printf '%s\n' 'Primary-cause diagnostics and independent-error controls passed.'
