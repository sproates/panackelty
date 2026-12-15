// Build an independent expected-value corpus from the retained WHATWG snapshot.
const fs = require('node:fs');
const data = JSON.parse(fs.readFileSync(process.argv[2], 'utf8'));
function literal(text) {
  return 'bytes()' + [...Buffer.from(text)].map(value => `.push(${value})`).join('') + '.decode_utf8()';
}
const cases = Object.entries(data).map(([name, value]) =>
  `    Case(${JSON.stringify(name)}, ${literal(String.fromCodePoint(...value.codepoints))}, ${name.endsWith(';') ? 0 : 1})`);
console.log(`import "references.panack" as references
import stdlib/host as host
record Case { input: Str, text: Str, issues: Nat }
pure cases(): [Case] { [
${cases.join(',\n')}
] }
main(): Unit {
  table = references.entities.entries()
  mut failures: Nat = 0
  mut count: Nat = 0
  for item in cases() {
    for attribute in [false, true] {
      count += 1
      match references.scan(item.input.encode_utf8(), 0, attribute, table, 0, 100000) {
        Error(problem) => { failures += 1 },
        Ok(value) => {
          if value.text != item.text || value.end != item.input.encode_utf8().length() || value.issues.len() != item.issues {
            failures += 1
            print("FAIL "+item.input)
          }
        }
      }
    }
  }
  print("HTML reference corpus: \${count}, failures: \${failures}")
  if failures > 0 { host.exit(1) }
  ()
}`);
