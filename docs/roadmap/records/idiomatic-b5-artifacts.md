# B5 replay artifacts

Evidence snapshots for the [independent replay](idiomatic-b5-replay.md),
1 January 2027. These are participant adaptations, not new supported examples.
Use native alpha.20. Commands assume `panack` is on PATH and a scratch directory.
Only the explicitly recorded cases were executed; source presence is not coverage.

## Stock report: minibar.panack

```panack
import stdlib/json as json
import stdlib/console/async as console
import stdlib/encoding/utf8 as utf8
import stdlib/host/async as host

pure object(value: json.Value, allowed: [Str]): Result[[json.Member], Str] {
  json.Value.Object(members) <- value {
    for member in members {
      mut known = false
      for name in allowed { if member.name == name { known = true } }
      if !known { return Error("Unknown field: ${member.name}") }
    }
    return Ok(members)
  } or { return Error("Expected an object") }
}
pure required(members: [json.Member], name: Str): Result[json.Value, Str] {
  for item in members { if item.name == name { return Ok(item.value) } }
  Error("Missing field: ${name}")
}
pure label(value: json.Value): Result[Str, Str] {
  json.Value.String(text) <- value {
    data = text.encode_utf8()
    if data.len() == 0 || data.len() > 64 { return Error("Labels require 1–64 ASCII characters") }
    for index in 0..data.len() {
      byte = data.at(index)
      if !((byte >= 65 && byte <= 90) || (byte >= 97 && byte <= 122) || (byte >= 48 && byte <= 57) || byte == 45 || byte == 95) {
        return Error("Labels use ASCII letters, digits, hyphen or underscore")
      }
    }
    return Ok(text)
  } or { return Error("Expected text label") }
}
pure quantity(value: json.Value): Result[Nat, Str] {
  json.Value.String(text) <- value {
    if text.len() == 0 || text.len() > 4 { return Error("Quantity requires 1–4 decimal digits as text") }
    data = text.encode_utf8()
    for index in 0..data.len() {
      if data.at(index) < 48 || data.at(index) > 57 { return Error("Quantity requires decimal digits") }
    }
    return Ok(text.parse_nat())
  } or { return Error("Quantity must be decimal-digit text, e.g. \"3\"") }
}
pure price(value: json.Value): Result[Rat, Str] {
  json.Value.Number(number) <- value {
    if number < 0 || number > 10000 { return Error("Unit price must be between 0 and 10000") }
    return Ok(number)
  } or { return Error("Unit price must be a JSON number") }
}
pure decimal(number: Rat): Result[Str, Str] {
  text <- json.encode(json.Value.Number(number), json.EncodeOptions(256, 1, 1, 128)) or problem {
    return Error(problem.render())
  }
  Ok(text)
}
pure report(source: Str): Result[Str, Str] {
  value <- json.parse(source, { ..json.defaults(), input_bytes: 16384, depth: 4, values: 1024, string_bytes: 64, number_digits: 24, exponent: 12 }) or problem { return Error(problem.render()) }
  fields <- object(value, ["hotel", "currency", "items"])
  raw_hotel <- required(fields, "hotel")
  hotel <- label(raw_hotel)
  raw_currency <- required(fields, "currency")
  currency <- label(raw_currency)
  raw_items <- required(fields, "items")
  json.Value.Array(items) <- raw_items {
    if items.len() > 100 { return Error("At most 100 minibar items") }
    mut seen: Set[Str] = set()
    mut total = 0 / 1
    mut output = "Minibar stock: ${hotel} (${currency})\n"
    for index in 0..items.len() {
      entry <- object(items[index], ["name", "quantity", "unit_price"])
      raw_name <- required(entry, "name")
      name <- label(raw_name)
      if seen.has(name) { return Error("Duplicate item: ${name}") }
      seen = seen.add(name)
      raw_quantity <- required(entry, "quantity")
      count <- quantity(raw_quantity)
      raw_price <- required(entry, "unit_price")
      unit_price <- price(raw_price)
      line_value = unit_price * count
      shown_price <- decimal(unit_price)
      shown_value <- decimal(line_value)
      output += "${name}: ${count} x ${shown_price} = ${shown_value}\n"
      total += line_value
    }
    shown_total <- decimal(total)
    return Ok(output + "Total value: ${shown_total} ${currency}")
  } or { return Error("Items must be an array") }
}
async read_input(): Result[Bytes, Str] {
  mut data = bytes()
  mut finished = false
  while !finished {
    chunk <- await console.read(512) or problem { return Error(problem.render()) }
    match chunk {
      None() => { finished = true },
      Some(part) => {
        if data.len() + part.len() > 16384 { return Error("Input exceeds 16384 bytes") }
        data = data.join(part)
      }
    }
  }
  Ok(data)
}
async main(): Unit {
  data <- await read_input() or problem {
    reported = await console.write_error_line(problem)
    return await host.exit(2)
  }
  source <- utf8.decode(data) or problem {
    reported = await console.write_error_line("Input must be UTF-8")
    return await host.exit(2)
  }
  text <- report(source) or problem {
    reported = await console.write_error_line(problem)
    return await host.exit(2)
  }
  match await console.write_line(text) {
    Error(problem) => await host.exit(3), Ok(written) => ()
  }
}
```

## Stock valid.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[{"name":"Water","quantity":"3","unit_price":0.1},{"name":"Juice","quantity":"2","unit_price":0.2},{"name":"Nuts","quantity":"3","unit_price":1.25e-2}]}
```

Run `panack run minibar.panack < valid.json`; compile with
`panack compile minibar.panack -o minibar.bc`, then run the bytecode with the
same redirected input. Expected total: `0.7375 GBP`, exit 0.

| Input case | Exit in both modes | Expected diagnostic |
| --- | --- | --- |
| malformed | 2, empty stdout | trailing comma in object |
| fractional-quantity | 2, empty stdout | Quantity requires decimal digits |
| numeric-quantity | 2, empty stdout | Quantity must be decimal-digit text |
| negative-price | 2, empty stdout | Unit price must be between 0 and 10000 |
| null-price | 2, empty stdout | Unit price must be a JSON number |
| missing-price | 2, empty stdout | Missing field: unit_price |
| duplicate-key | 2, empty stdout | duplicate object key |
| unknown-field | 2, empty stdout | Unknown field: tax |

## Stock malformed.json

```json
{"hotel":"Harbour_House",}
```

## Stock fractional-quantity.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[{"name":"Water","quantity":"1.5","unit_price":2.5}]}
```

## Stock numeric-quantity.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[{"name":"Water","quantity":3,"unit_price":2.5}]}
```

## Stock negative-price.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[{"name":"Water","quantity":"3","unit_price":-2.5}]}
```

## Stock null-price.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[{"name":"Water","quantity":"3","unit_price":null}]}
```

## Stock missing-price.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[{"name":"Water","quantity":"3"}]}
```

## Stock duplicate-key.json

```json
{"hotel":"Harbour_House","hotel":"Other","currency":"GBP","items":[]}
```

## Stock unknown-field.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[],"tax":0.2}
```

## Stock empty-stock.json

```json
{"hotel":"Harbour_House","currency":"GBP","items":[]}
```

Empty stock exits 0 with total 0. Each case is supplied as stdin to source
and saved bytecode; failure diagnostics go to stderr.

## Hotel project: src/main.panack

```panack
import html/document as html
import stdlib/host as host
import stdlib/path as paths
import stdlib/filesystem as files
import stdlib/encoding/utf8 as utf8

record Room { name: Str, price: Option[Str], address: Str }

pure required(room: html.Element, selector: Str): Result[html.Element, Str] {
  selected <- room.select_first(selector) or problem { return Error(problem.render()) }
  match selected {
    Some(element) => Ok(element),
    None() => Error("Room is missing field: " + selector)
  }
}

pure rooms(source: Str): Result[[Room], Str] {
  document <- html.parse(source, { ..html.options(), input_bytes: 65536, nodes: 4096, depth: 64 }) or problem { return Error(problem.detail) }
  containers <- document.select("main#rooms") or problem { return Error(problem.render()) }
  if containers.len() != 1 { return Error("Expected one rooms container") }
  sections <- containers[0].element_children() or problem { return Error(problem.render()) }
  mut result: [Room] = []
  for section in sections {
    if section.name() != "section" { return Error("Expected a room section") }
    nested <- section.select("section") or problem { return Error(problem.render()) }
    if nested.len() != 0 { return Error("Room sections must not be nested") }
    title <- required(section, "h2")
    link <- required(section, "a[href]")
    name <- title.text() or problem { return Error(problem.render()) }
    price_element <- section.select_first(".price") or problem { return Error(problem.render()) }
    mut price: Option[Str] = None()
    Some(element) <- price_element {
      amount <- element.text() or problem { return Error(problem.render()) }
      price = Some(amount)
    }
    Some(address) <- link.attribute("href") {
      result = result.append({ name, price, address })
    } or { return Error("Room link is missing its address") }
  }
  Ok(result)
}

main(): Unit {
  arguments = host.arguments()
  if arguments.len() != 1 { host.stderr("Usage: hotel-rooms FILE"); host.exit(2) }
  path <- paths.from_text(arguments[0]) or problem { host.stderr("Invalid input path"); host.exit(2) }
  data <- files.read(path, 65536) or problem { host.stderr(problem.render()); host.exit(1) }
  source <- utf8.decode(data) or problem { host.stderr("Input must be UTF-8"); host.exit(1) }
  records <- rooms(source) or problem { host.stderr(problem); host.exit(1) }
  for room in records {
    amount = match room.price { Some(value) => value, None() => "[not listed]" }
    print("${room.name}|${room.address}|${amount}")
  }
  ()
}
```

Create with `panack init hotel-rooms`, enter it and use
`panack deps add html --path /path/to/checkout/packages/html --offline`.
Replace `src/main.panack` with the source above.

## Hotel rooms.html

```html
<!doctype html>
<html><head><title>Harbour Hotel</title></head><body>
<a href="/general">General booking</a><span class="price">£999 outside</span>
<main id="rooms">
  <!-- Cards are siblings. The missing middle price must not use the next one. -->
  <section><h2>Garden &amp; courtyard</h2><a href="/rooms/garden">Book</a><span class="price">£120</span></section>
  <section><header><h2>Quiet single</h2></header><a href="/rooms/single">Book</a></section>
  <section><h2>Harbour suite</h2><a href="/rooms/suite">Book</a><span class="price">£240</span></section>
</main></body></html>
```

## Hotel missing-link.html

```html
<!doctype html>
<html><head><title>Harbour Hotel</title></head><body>
<main id="rooms">
  <section><h2>Garden</h2><a href="/rooms/garden">Book</a><span class="price">£120</span></section>
  <section><h2>Quiet single</h2><span class="price">£90</span></section>
  <section><h2>Harbour suite</h2><a href="/rooms/suite">Book</a><span class="price">£240</span></section>
</main></body></html>
```

```sh
panack run --offline -- rooms.html
panack run --offline -- missing-link.html
panack compile --project panack.json -o hotel-rooms.bc
panack run hotel-rooms.bc rooms.html
panack run hotel-rooms.bc missing-link.html
```

Valid output, exit 0 in both modes:

```text
Garden & courtyard|/rooms/garden|£120
Quiet single|/rooms/single|[not listed]
Harbour suite|/rooms/suite|£240
```

Missing link: exit 1, empty stdout, stderr `Room is missing field: a[href]`.

## Developer tasks

Copy the public `examples/tools/developer_tools` application to a scratch
`application` directory. The replay copied its `src`, manifest, README and
example task configuration, letting project run prepare its lock. Create a sibling
`project` directory with the configuration and scripts below. Scripts are test
children for the subprocess example; the application itself is Panackelty.

## Project tasks-failure.json

```json
{
  "schema": 1,
  "tasks": [
    {
      "name": "check-and-package",
      "steps": [
        {"name":"prepare","executable":"/bin/sh","arguments":["scripts/prepare.sh"]},
        {"name":"check","executable":"/bin/sh","arguments":["scripts/check.sh","fail"]},
        {"name":"package","executable":"/bin/sh","arguments":["scripts/package.sh"]}
      ]
    }
  ]
}
```

## Project scripts/prepare.sh

```sh
#!/bin/sh
printf 'prepared\n' > prepared.txt
printf 'prepare: wrote prepared.txt\n'
```

## Project scripts/check.sh

```sh
#!/bin/sh
printf 'check: mode=%s\n' "$1"
if [ "$1" = fail ]; then
  printf 'deliberate check failure' >&2
  exit 7
fi
printf 'check: passed\n'
```

## Project scripts/package.sh

```sh
#!/bin/sh
printf 'packaged\n' > packaged.txt
printf 'package: wrote packaged.txt\n'
```

From outside the project, run:

```sh
panack run --project /path/to/application/panack.json task /path/to/project/tasks-failure.json check-and-package
panack compile --project /path/to/application/panack.json -o /tmp/dev-tools.bc
panack run /tmp/dev-tools.bc task /path/to/project/tasks-failure.json check-and-package
```

Each failure exits 1 and reports child exit 7. `prepared.txt` exists in the project;
`packaged.txt` does not. Delete only these generated marker files between cases.
Copy the configuration to `tasks.json`, change the check argument from `fail` to
`pass`, and repeat both invocations with that file. Both exit 0 and create both
markers. Source/saved stdout and stderr were identical for each outcome.

From the copied application directory, `panack pack --list` and
`panack pack --output /path/to/scratch/dev-tools.tar.gz` both succeeded. Named
installation was not attempted in this independent replay.
