# Public workers: complete usage designs

Companion to the [public worker design](public-worker-api-design.md), GI#1013.
These are complete proposed-API programs, **not runnable against a released or
current development toolchain**: `stdlib/workers` is not implemented. Every
application helper is included. Expected behaviour below is a
design contract, not a claimed execution result.

Existing syntax and console/host APIs are reused. The proposed workers API must
supply the types/functions shown, ordinary bounded `render()` methods on its
public error types, and defaults sufficient for four workers plus a coordinator.
The examples expose three refinements: join returns a single Result, channel
capacity is a direct argument, and supervision is an explicit named scope option.
The examples use no generic scheduler syntax or exception/finally construct.

The [implementation batches](public-worker-implementation.md) select example 1
unchanged as PW1's first runnable slice. Examples 2 and 3 remain acceptance
contracts for the same foundation, not optional substitutes for generality.

## 1. Start a worker and obtain its value

The worker receives one typed input. Spawning starts it; joining waits for its
value. Scope ownership ensures it cannot outlive the call, including on failure.

```panack
import stdlib/workers as workers
import stdlib/console/async as console
import stdlib/host/async as host

async double(value: Nat): Result[Nat,Str] {
  Ok(value * 2)
}

async calculate(scope: workers.Scope): Result[Nat,Str] {
  task <- workers.spawn(scope, @double, 21) or problem {
    return Error(problem.render())
  }
  answer <- await workers.join(task) or problem {
    return Error(problem.render())
  }
  Ok(answer)
}

async main(): Unit {
  match await workers.scope(@calculate) {
    Ok(answer) => {
      match await console.write_line("${answer}") {
        Ok(written) => (),
        Error(problem) => await host.exit(1)
      }
    },
    Error(problem) => {
      reported = await console.write_error_line(problem.render())
      await host.exit(1)
    }
  }
}
```

Expected stdout: `42` followed by a newline. A successful spawn only establishes
admission. Join returns the value, not a success envelope inside another success
envelope. Its errors distinguish task domain failure, cancellation and invalid
join use. Default fail-fast supervision stops the scope on a worker domain failure;
choose Isolate, as in example 3, when the caller wants to recover its typed error.

## 2. Produce work incrementally and process it through a bounded pool

This program produces six numbers one at a time, with no array of jobs, and prints
their squares as results arrive. Two transform workers share the input receiver.
Both channels hold at most two queued messages. The collector runs concurrently
so it can drain results while the producer sends more input.

```panack
import stdlib/workers as workers
import stdlib/console/async as console
import stdlib/host/async as host

record Producer {
  output: workers.Sender[Nat],
  count: Nat
}

record Transform {
  input: workers.Receiver[Nat],
  output: workers.Sender[Nat]
}

async produce(context: Producer): Result[Unit,Str] {
  for value in 1..(context.count + 1) {
    await workers.send(context.output, value) or problem {
      return Error(problem.render())
    }
  }
  Ok(())
}

async transform(context: Transform): Result[Unit,Str] {
  while true {
    next <- await workers.receive(context.input) or problem {
      return Error(problem.render())
    }
    match next {
      None() => return Ok(()),
      Some(value) => {
        await workers.send(context.output, value * value) or problem {
          return Error(problem.render())
        }
      }
    }
  }
  Ok(())
}

async collect(input: workers.Receiver[Nat]): Result[Unit,Str] {
  while true {
    next <- await workers.receive(input) or problem {
      return Error(problem.render())
    }
    match next {
      None() => return Ok(()),
      Some(value) => {
        await console.write_line("${value}") or problem {
          return Error(problem.render())
        }
      }
    }
  }
  Ok(())
}

async pipeline(scope: workers.Scope): Result[Unit,Str] {
  inputs <- workers.channel[Nat](scope, capacity: 2) or problem {
    return Error(problem.render())
  }
  results <- workers.channel[Nat](scope, capacity: 2) or problem {
    return Error(problem.render())
  }
  collector <- workers.spawn(scope, @collect, results.receiver) or problem {
    return Error(problem.render())
  }
  left <- workers.spawn(scope, @transform,
    Transform(inputs.receiver, results.sender)) or problem {
    return Error(problem.render())
  }
  right <- workers.spawn(scope, @transform,
    Transform(inputs.receiver, results.sender)) or problem {
    return Error(problem.render())
  }
  producer <- workers.spawn(scope, @produce,
    Producer(inputs.sender, 6)) or problem {
    return Error(problem.render())
  }

  await workers.join(producer) or problem { return Error(problem.render()) }
  workers.close(inputs.sender) or problem { return Error(problem.render()) }
  await workers.join(left) or problem { return Error(problem.render()) }
  await workers.join(right) or problem { return Error(problem.render()) }
  workers.close(results.sender) or problem { return Error(problem.render()) }
  await workers.join(collector) or problem { return Error(problem.render()) }
  Ok(())
}

async main(): Unit {
  match await workers.scope(@pipeline) {
    Ok(done) => (),
    Error(problem) => {
      reported = await console.write_error_line(problem.render())
      await host.exit(1)
    }
  }
}
```

Expected stdout contains `1`, `4`, `9`, `16`, `25`, `36`, each once on its own
line; their order is deliberately unspecified. This squares example demonstrates
a streaming protocol, not multicore CPU acceleration. Replacing the producer's
range with supported incremental file discovery changes where work comes from,
not the worker API.

The order of completion is deliberate: join the sole producer, close input, join
both transforms, close output, join the collector. Close affects the whole channel;
it is safe here because every sender has finished. The empty-input variant also
terminates: closure wakes receivers with None after draining.

There is no explicit release_channel call in this finite example. After all tasks
terminate, successful scope teardown disposes channel records and any remaining
unconsumed values; it never reports those discarded values as processed. Explicit
release is for reclaiming a closed, drained channel while a long-lived scope
continues, not boilerplate for every short-lived scope.

If collector output fails while queues are full, default CancelOnError reaches
the owner through reserved completion capacity, cancels blocked peers and the
coordinator, and returns ScopeError after cleanup. It does not depend on the
coordinator getting past its producer join. If the third/fourth spawn fails,
coordinator Error likewise cleans up tasks already started. Previously printed
lines are not rolled back and may be a partial result.

## 3. Recover a typed task error without cancelling its sibling

This program deliberately supplies 101 to an operation accepting at most 100.
It chooses a fallback of zero while another task produces 49. Isolate is explicit:
the caller wants the original domain error, not fail-fast scope cancellation.

```panack
import stdlib/workers as workers
import stdlib/console/async as console
import stdlib/host/async as host

enum SquareProblem { TooLarge(Nat) }

async checked_square(value: Nat): Result[Nat,SquareProblem] {
  if value > 100 { return Error(SquareProblem.TooLarge(value)) }
  Ok(value * value)
}

async calculate(scope: workers.Scope): Result[Nat,Str] {
  rejected <- workers.spawn(scope, @checked_square, 101) or problem {
    return Error(problem.render())
  }
  accepted <- workers.spawn(scope, @checked_square, 7) or problem {
    return Error(problem.render())
  }

  first = match await workers.join(rejected) {
    Ok(value) => value,
    Error(problem) => match problem {
      workers.JoinError.Failed(domain) => match domain {
        SquareProblem.TooLarge(value) => {
          await console.write_line("Rejected ${value}; using 0.") or output_problem {
            return Error(output_problem.render())
          }
          0
        }
      },
      workers.JoinError.Cancelled() => return Error("The task was cancelled."),
      workers.JoinError.InvalidHandle(fault) => return Error(problem.render())
    }
  }
  second <- await workers.join(accepted) or problem {
    return Error(problem.render())
  }
  Ok(first + second)
}

async main(): Unit {
  match await workers.scope(@calculate, failure: workers.Isolate()) {
    Ok(answer) => {
      match await console.write_line("Total: ${answer}.") {
        Ok(written) => (),
        Error(problem) => await host.exit(1)
      }
    },
    Error(problem) => {
      reported = await console.write_error_line(problem.render())
      await host.exit(1)
    }
  }
}
```

Expected stdout:

```text
Rejected 101; using 0.
Total: 49.
```

The fallback is application policy, not automatic retry or suppression of failure.
If its console write fails, the body returns Error and the scope still cancels and
joins any outstanding sibling. Omitting Isolate deliberately changes the result:
the 101 failure cancels the scope, so no fallback is promised. A VM trap/host exit
still faults the scope under Isolate; it is not a recoverable SquareProblem.

## API changes driven by the examples

- **Flatten join:** `await join(task)` returns `Result[R,JoinError[E]]`, replacing
  `Result[Outcome[R,E],JoinError]`. Success becomes directly bindable with `<-`.
  `JoinError[E]` has Failed(E), Cancelled and InvalidHandle(JoinFault). JoinFault
  distinguishes AlreadyJoined, SelfJoin, ForeignScope and ScopeClosed. The runtime
  still observes each terminal result exactly once and retains generation checks.
- **Expose capacity directly:** `channel[T](scope, capacity: Nat, options: ChannelOptions = channel_defaults())`. Capacity is required and positive;
  byte/message/depth/value budgets have documented defaults. It is removed from
  ChannelOptions rather than supplied in two places.
- **Expose supervision directly:** `scope(body, failure: FailurePolicy =
  CancelOnError(), options: ScopeOptions = scope_defaults())`. Failure policy is
  removed from ScopeOptions, leaving one source of truth. The common call is still
  just `scope(@body)`; typed recovery makes the policy visible at that boundary.
- **Normal teardown is automatic:** explicit channel retirement is necessary only
  for reuse during a live scope. This does not remove the need to close channels
  when a consumer needs an end-of-stream signal to finish.

The repeated `or problem { return Error(problem.render()) }` blocks are ordinary
conversion from library error domains to these examples' Str boundary, not worker
lifecycle boilerplate. Applications can use their own error type/conversion helper;
no implicit error conversion is added. In particular, example 3 preserves E until
its application-specific recovery decision.

## Review and validation boundary

Review these as proposed programs against current syntax and public console/host
contracts, then against the proposed worker semantics. Do not claim compilation
or execution: no compatible public worker library exists. Implementation acceptance
must compile and execute all three from source and saved bytecode, including
zero-input and full-queue failure variants, spawn-capacity rejection, typed error
recovery and scope cleanup. Focused documentation checks are sufficient for this
change; no full verification or publication is authorised.

## Independent usability review

Review found no blocking usability or correctness issues in the three complete
listings or the API refinements. Existing syntax and console/host call shapes were
checked against source; worker execution remains a proposed contract. The two
optional refinements are incorporated: concise introductory wording and a public
error-rendering limit compatible with the console's UTF-8 message bound. No
compilation or execution was claimed by this review.
