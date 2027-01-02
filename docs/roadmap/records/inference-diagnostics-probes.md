# Inference assessment probe record

Companion to the [assessment](inference-diagnostics-assessment.md), 2 January 2027.
These are evidence snapshots, not supported examples or automatically registered
tests. All 27 final entry sources below were compiled on the recorded next baseline.
An accepted case exited 0 and produced verified bytecode; a rejected case exited 1
and produced no artifact. Fourteen accepted cases also ran through source and saved
bytecode with matching output and successful exit status. Stderr was empty for
successful executions. No claim of cross-platform replay follows.

## Reproduction

Save each fenced source under its stated filename in one temporary directory,
including helpers.panack. From the assessed checkout, use the existing commands:

```sh
# Set work to the directory containing the extracted sources.
export PANACKELTY_BOOTSTRAP_ROOT="$work"
bin/panack compile "$work/NAME.panack" -o "$work/NAME.bc"
# Only for accepted cases:
./panack-vm check "$work/NAME.bc"
bin/panack run "$work/NAME.panack"
bin/panack run "$work/NAME.bc"
```

Use a fresh directory so a rejected compilation cannot inherit an older artifact.
The compiler, VM and source revision are identified in the assessment. The
/tmp/panack-inference-170 paths below identify the original run; relocating sources
changes those diagnostic paths. Imported cases use project/helpers and the explicit
bootstrap root. An initial import-spelling mistake was corrected before the final
imported cases were assessed; it is not classified as an inference failure.

## Imported helper

Filename: helpers.panack

```panackelty
pub pure apply[T](f:PureFn[Nat,T], value:Nat = 1):T { f(value) }
```

## callback-ambiguous

Filename: callback-ambiguous.panack. Compilation: **rejected (1)**.

```panackelty
pure keep[T,R](f:PureFn[T,R]): PureFn[T,R] { f }
main():Void { f=keep((n) => n); print(1) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/callback-ambiguous.panack:2:23: cannot determine the type of anonymous parameter n; add a type annotation
  2 | main():Void { f=keep((n) => n); print(1) }
    |                       ^
```

## callback-bound

Filename: callback-bound.panack. Compilation: **accepted (0)**.

```panackelty
pure apply[T](f:PureFn[Nat,T], value:Nat = 1): T { f(value) }
main():Void {
  f = (n:Nat):Nat => n+1
  print(apply(f))
}
```

Source and saved stdout:

```text
2
```

## callback-default-all

Filename: callback-default-all.panack. Compilation: **accepted (0)**.

```panackelty
pure apply[T](f:PureFn[Nat,T], value:Nat = 1):T {f(value)}
main():Void {print(apply((n:Nat):Nat => n+1,1))}
```

Source and saved stdout:

```text
2
```

## callback-default

Filename: callback-default.panack. Compilation: **rejected (1)**.

```panackelty
pure apply[T](f:PureFn[Nat,T], value:Nat = 1): T { f(value) }
main():Void { print(apply((n:Nat):Nat => n+1)) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/callback-default.panack:2:27: named argument is PureFn[Nat,Nat], expected PureFn[Nat,unresolved type]
  2 | main():Void { print(apply((n:Nat):Nat => n+1)) }
    |                           ^
```

## callback-effect

Filename: callback-effect.panack. Compilation: **rejected (1)**.

```panackelty
pure apply[T](f:PureFn[Nat,T]):T {f(1)}
main():Void {print(apply((n:Nat):Nat => {print(n); n}))}
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/callback-effect.panack:2:20: cannot infer type parameter T for apply; supply explicit type arguments
  2 | main():Void {print(apply((n:Nat):Nat => {print(n); n}))}
    |                    ^
/tmp/panack-inference-170/callback-effect.panack:2:26: argument 1 to apply is Fn[Nat,Nat], expected PureFn[Nat,unresolved type]
  2 | main():Void {print(apply((n:Nat):Nat => {print(n); n}))}
    |                          ^
```

## callback-labelled

Filename: callback-labelled.panack. Compilation: **rejected (1)**.

```panackelty
pure apply[T](f:PureFn[Nat,T]): T { f(1) }
main():Void { print(apply(f:(n:Nat):Nat => n+1)) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/callback-labelled.panack:2:29: named argument is PureFn[Nat,Nat], expected PureFn[Nat,unresolved type]
  2 | main():Void { print(apply(f:(n:Nat):Nat => n+1)) }
    |                             ^
```

## callback-other-evidence

Filename: callback-other-evidence.panack. Compilation: **accepted (0)**.

```panackelty
pure apply[T](f:PureFn[Nat,T], fallback:T): T { f(1) }
main():Void { print(apply(f:(n:Nat):Nat => n+1, fallback:0)) }
```

Source and saved stdout:

```text
2
```

## callback-positional

Filename: callback-positional.panack. Compilation: **accepted (0)**.

```panackelty
pure apply[T](f:PureFn[Nat,T]): T { f(1) }
main():Void { print(apply((n:Nat):Nat => n+1)) }
```

Source and saved stdout:

```text
2
```

## callback-reordered

Filename: callback-reordered.panack. Compilation: **accepted (0)**.

```panackelty
pure apply[T](f:PureFn[Nat,T], fallback:T):T {f(1)}
main():Void {print(apply(fallback:0,f:(n:Nat):Nat => n+1))}
```

Source and saved stdout:

```text
2
```

## callback-untyped-input

Filename: callback-untyped-input.panack. Compilation: **rejected (1)**.

```panackelty
pure apply[T,R](f:PureFn[T,R]): R { f(1) }
main():Void { print(apply((n) => n)) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/callback-untyped-input.panack:1:39: argument 1 to call is Nat, expected callback-untyped-input.panack:apply parameter 0
  1 | pure apply[T,R](f:PureFn[T,R]): R { f(1) }
    |                                       ^
/tmp/panack-inference-170/callback-untyped-input.panack:2:28: cannot determine the type of anonymous parameter n; add a type annotation
  2 | main():Void { print(apply((n) => n)) }
    |                            ^
```

## constructor-parameter

Filename: constructor-parameter.panack. Compilation: **accepted (0)**.

```panackelty
pure accept(value:Option[Nat]):Bool {value == None()}
main():Void { print(accept(None())) }
```

Source and saved stdout:

```text
true
```

## generic-conflict

Filename: generic-conflict.panack. Compilation: **rejected (1)**.

```panackelty
pure choose[T](a:T,b:T):T {a}
main():Void { print(choose(1,"wrong")) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/generic-conflict.panack:2:30: inference for choose: incompatible types Nat and Str
  2 | main():Void { print(choose(1,"wrong")) }
    |                              ^
/tmp/panack-inference-170/generic-conflict.panack:2:30: argument 2 to choose is Str, expected Nat
  2 | main():Void { print(choose(1,"wrong")) }
    |                              ^
```

## generic-empty-explicit

Filename: generic-empty-explicit.panack. Compilation: **accepted (0)**.

```panackelty
pure identity[T](value:T):T {value}
main():Void { value:[Nat]=identity[[Nat]]([]); print(value) }
```

Source and saved stdout:

```text
[]
```

## generic-empty

Filename: generic-empty.panack. Compilation: **rejected (1)**.

```panackelty
pure identity[T](value:T):T {value}
main():Void { value:[Nat]=identity([]); print(value) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/generic-empty.panack:2:27: cannot infer type parameter T for identity; supply explicit type arguments
  2 | main():Void { value:[Nat]=identity([]); print(value) }
    |                           ^
```

## generic-numeric

Filename: generic-numeric.panack. Compilation: **accepted (0)**.

```panackelty
pure choose[T](a:T,b:T):T {a}
main():Void { print(choose(1,-2)) }
```

Source and saved stdout:

```text
1
```

## generic-reference

Filename: generic-reference.panack. Compilation: **rejected (1)**.

```panackelty
pure identity[T](value:T):T {value}
main():Void {f:PureFn[Nat,Nat]=@identity; print(f(1))}
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/generic-reference.panack:2:32: generic function references require a non-generic wrapper
  2 | main():Void {f:PureFn[Nat,Nat]=@identity; print(f(1))}
    |                                ^
```

## imported-explicit

Filename: imported-explicit.panack. Compilation: **accepted (0)**.

```panackelty
import project/helpers as helper
main():Void { print(helper.apply[Nat]((n:Nat):Nat => n+1)) }
```

Source and saved stdout:

```text
2
```

## imported-inline

Filename: imported-inline.panack. Compilation: **rejected (1)**.

```panackelty
import project/helpers as helper
main():Void { print(helper.apply((n:Nat):Nat => n+1)) }
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/imported-inline.panack:2:34: named argument is PureFn[Nat,Nat], expected PureFn[Nat,unresolved type]
  2 | main():Void { print(helper.apply((n:Nat):Nat => n+1)) }
    |                                  ^
```

## map-bound

Filename: map-bound.panack. Compilation: **accepted (0)**.

```panackelty
main(): Void {
  optional: Map[Str,Option[Nat]] = map()
  missing: Option[Nat] = None()
  stored = optional.put("none", missing).put("some", Some(0))
  print(stored.lookup("none"))
}
```

Source and saved stdout:

```text
Some(None())
```

## map-inline

Filename: map-inline.panack. Compilation: **rejected (1)**.

```panackelty
main(): Void {
  optional: Map[Str,Option[Nat]] = map()
  stored = optional.put("none", None()).put("some", Some(0))
  print(stored.lookup("none"))
}
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/map-inline.panack:1:1: function is not completely checked for identity emission: main (1 deferred type check(s); first at /tmp/panack-inference-170/map-inline.panack:3:33)
  1 | main(): Void {
    | ^
```

## map-single

Filename: map-single.panack. Compilation: **rejected (1)**.

```panackelty
main():Void {
  optional: Map[Str,Option[Nat]] = map()
  stored = optional.put("none", None())
  print(stored.lookup("none"))
}
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/map-single.panack:1:1: function is not completely checked for identity emission: main (1 deferred type check(s); first at /tmp/panack-inference-170/map-single.panack:3:33)
  1 | main():Void {
    | ^
```

## map-some

Filename: map-some.panack. Compilation: **accepted (0)**.

```panackelty
main():Void {
  optional: Map[Str,Option[Nat]] = map()
  stored=optional.put("some",Some(0))
  print(stored.lookup("some"))
}
```

Source and saved stdout:

```text
Some(Some(0))
```

## map-wrong

Filename: map-wrong.panack. Compilation: **rejected (1)**.

```panackelty
main():Void {
  optional: Map[Str,Option[Nat]] = map()
  stored=optional.put("some",Some("wrong"))
  print(stored.lookup("some"))
}
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/map-wrong.panack:3:30: value to map_put is Option[Str], expected Option[Nat]
  3 |   stored=optional.put("some",Some("wrong"))
    |                              ^
```

## pattern-context

Filename: pattern-context.panack. Compilation: **accepted (0)**.

```panackelty
pure pick(value:Option[Nat]):Nat {
  match value {Some(n)=>n,None()=>0}
}
main():Void { print(pick(Some(42))) }
```

Source and saved stdout:

```text
42
```

## worker-explicit

Filename: worker-explicit.panack. Compilation: **accepted (0)**.

```panackelty
import stdlib/workers as w
import stdlib/console/async as console
async main(): Unit {
  result = await w.scope[Nat,Str](async (s:w.Scope):Result[Nat,Str] => {Ok(42)})
  match result {
    Ok(n) => {written=await console.write_line("${n}"); ()},
    Error(p) => {written=await console.write_error_line(p.render()); ()}
  }
}
```

Source and saved stdout:

```text
42
```

## worker-inline

Filename: worker-inline.panack. Compilation: **rejected (1)**.

```panackelty
import stdlib/workers as w
import stdlib/console/async as console
async main(): Unit {
  result = await w.scope(async (s:w.Scope):Result[Nat,Str] => {Ok(42)})
  match result {
    Ok(n) => {written=await console.write_line("${n}"); ()},
    Error(p) => {written=await console.write_error_line(p.render()); ()}
  }
}
```

Compilation diagnostic:

```text
error: /tmp/panack-inference-170/worker-inline.panack:4:26: named argument is AsyncFn[workers.panack:Scope,Result[Nat,Str]], expected AsyncFn[workers.panack:Scope,Result[unresolved type,unresolved type]]
  4 |   result = await w.scope(async (s:w.Scope):Result[Nat,Str] => {Ok(42)})
    |                          ^
```

## worker-named

Filename: worker-named.panack. Compilation: **accepted (0)**.

```panackelty
import stdlib/workers as w
import stdlib/console/async as console
async body(s:w.Scope):Result[Nat,Str] {Ok(42)}
async main(): Unit {
  result = await w.scope(@body)
  match result {
    Ok(n) => {written=await console.write_line("${n}"); ()},
    Error(p) => {written=await console.write_error_line(p.render()); ()}
  }
}
```

Source and saved stdout:

```text
42
```
