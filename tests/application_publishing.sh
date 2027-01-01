#!/bin/sh
sh tests/application_pack_lock.sh
. tests/unit/harness/common.sh
pid=
cleanup() {
    status=$?
    if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" "$work/server.log" >&2 2>/dev/null || :; fi
    if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi
    rm -rf "$work"
}
trap cleanup 0
HOME=$work/home; export HOME
mkdir -p "$HOME" "$work/author/src" "$work/author/assets" "$work/caller"
version=$(cat VERSION)
panack=$root/bin/panack
manifest() {
    cat > "$work/author/panack.json" <<JSON
{"schema":1,"package":"example.published","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"published-tool":"main.panack"},"files":["assets"]}
JSON
}
manifest
cat > "$work/author/src/main.panack" <<'PANACK'
import stdlib/environment as environment
import stdlib/host as host
import stdlib/path as path
import stdlib/filesystem as files
main(): Void {
  root = environment.get("PANACKELTY_APPLICATION_ROOT").value_or("")
  file <- path.from_text(root + "/assets/message.txt") or problem { print("bad path"); host.exit(1) }
  data <- files.read(file, 1024) or problem { print(problem.render()); host.exit(1) }
  print(data.decode_utf8())
}
PANACK
printf 'published asset' > "$work/author/assets/message.txt"
printf 'do not distribute' > "$work/author/private.txt"
mkdir -p "$work/author/src/.panack_modules" "$work/author/.git"
printf 'private cache' > "$work/author/src/.panack_modules/private"
printf 'private git config' > "$work/author/.git/config"
case_name=application-pack-inventory-and-portable-archive
(cd "$work/author"; "$panack" pack --list) > "$work/out" 2> "$work/error"
contains "$work/out" panack.json; contains "$work/out" src/main.panack; contains "$work/out" assets/message.txt
absent "$work/out" private; absent "$work/out" .git; absent "$work/out" .panack_modules
(cd "$work/author"; "$panack" pack --output "$work/published.tar.gz") > "$work/out" 2> "$work/error"
test -f "$work/published.tar.gz.sha256" || fail 'missing archive checksum'
"$panack" install "$work/published.tar.gz" --sha256 "$(awk '{print $1}' "$work/published.tar.gz.sha256")" --offline > "$work/out" 2> "$work/error"
(cd "$work/caller"; "$panack" published-tool) > "$work/out"; contains "$work/out" 'published asset'
"$panack" uninstall published-tool > "$work/out" 2> "$work/error"
pass
case_name=application-directory-snapshot-update-and-source-removal
"$panack" install --path "$work/author" --offline > "$work/out" 2> "$work/error"
printf 'changed asset' > "$work/author/assets/message.txt"
"$panack" published-tool > "$work/out"; contains "$work/out" 'published asset'
"$panack" update published-tool --offline > "$work/out" 2> "$work/error"
"$panack" published-tool > "$work/out"; contains "$work/out" 'changed asset'
"$panack" info published-tool > "$work/out"; contains "$work/out" 'Source kind: path'
mv "$work/author" "$work/author-moved"
"$panack" published-tool > "$work/out"; contains "$work/out" 'changed asset'
mv "$work/author-moved" "$work/author"
pass
case_name=application-publishing-failures-preserve-output-and-registry
registry=$HOME/.local/share/panackelty/applications-v1/registry
cp "$registry" "$work/registry-before"
cp "$work/published.tar.gz" "$work/archive-before"
if (cd "$work/author"; "$panack" pack --output "$work/published.tar.gz") > "$work/out" 2> "$work/error"; then fail 'existing output replaced'; fi
cmp "$work/published.tar.gz" "$work/archive-before" || fail 'archive changed on refusal'
ln -s "$work/author/private.txt" "$work/author/assets/link"
if "$panack" install --path "$work/author" --offline > "$work/out" 2> "$work/error"; then fail 'selected link accepted'; fi
contains "$work/error" 'symlink or special file'
rm "$work/author/assets/link"
if "$panack" install --path "$work/author" --sha256 0000000000000000000000000000000000000000000000000000000000000000 > "$work/out" 2> "$work/error"; then fail 'inappropriate directory digest accepted'; fi
cmp "$registry" "$work/registry-before" || fail 'failed input changed registry'
printf 'not valid Panackelty' > "$work/author/src/bad.panack"
sed 's/main.panack/bad.panack/' "$work/author/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/author/panack.json"
if (cd "$work/author"; "$panack" pack --output "$work/bad.tar.gz") > "$work/out" 2> "$work/error"; then fail 'invalid command packed'; fi
test ! -e "$work/bad.tar.gz" || fail 'failed packing published output'
rm "$work/author/src/bad.panack"; manifest
pass
case_name=application-pack-requires-publisher-lock-and-explicit-local-dependencies
mkdir -p "$work/author/vendor/library/src"
cat > "$work/author/vendor/library/panack.json" <<JSON
{"schema":1,"package":"example.library","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"library":"lib.panack"},"dependencies":{}}
JSON
printf 'pub pure answer(): Nat { 42 }\n' > "$work/author/vendor/library/src/lib.panack"
sed 's/"dependencies":{}/"dependencies":{"library":{"path":"vendor\/library"}}/' "$work/author/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/author/panack.json"
if (cd "$work/author"; "$panack" pack --output "$work/deps.tar.gz") > "$work/out" 2> "$work/error"; then fail 'missing publisher lock accepted'; fi
contains "$work/error" 'Publisher must create'
"$panack" deps lock --project "$work/author/panack.json" > "$work/out" 2> "$work/error"
cp "$work/author/panack.lock.json" "$work/lock-before"
if (cd "$work/author"; "$panack" pack --output "$work/deps.tar.gz") > "$work/out" 2> "$work/error"; then fail 'omitted local dependency packed'; fi
contains "$work/error" 'Include local dependency in files'
cmp "$work/author/panack.lock.json" "$work/lock-before" || fail 'pack changed lock'
sed 's/"files":\["assets"\]/"files":["assets","vendor"]/' "$work/author/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/author/panack.json"
"$panack" deps update --project "$work/author/panack.json" > "$work/out" 2> "$work/error"
(cd "$work/author"; "$panack" pack --output "$work/deps.tar.gz") > "$work/out" 2> "$work/error"
pass
# Existing isolated Git HTTPS fixture, using repository objects and real Git.
case_name=application-git-subdirectory-and-recorded-commit
"$panack" uninstall published-tool > "$work/out" 2> "$work/error"
mkdir -p "$work/repository/tool"
cp -R "$work/author/." "$work/repository/tool"
rm -rf "$work/repository/tool/.git"
/usr/bin/git -c init.defaultBranch=main init -q "$work/repository"
/usr/bin/git -C "$work/repository" add .
/usr/bin/git -C "$work/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit -qm first
first=$(/usr/bin/git -C "$work/repository" rev-parse HEAD)
/usr/bin/git clone -q --bare "$work/repository" "$work/repo.git"
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost -addext 'subjectAltName=DNS:localhost' -keyout "$work/test.key" -out "$work/test.crt" > "$work/cert.log" 2>&1
CURL_CA_BUNDLE=$work/test.crt; export CURL_CA_BUNDLE
node tests/package_git_fixture.cjs "$work" > "$work/server.log" 2>&1 &
pid=$!
attempt=0
while [ ! -s "$work/port" ] && [ "$attempt" -lt 100 ]; do
    kill -0 "$pid" 2>/dev/null || fail 'Git TLS fixture exited'
    attempt=$((attempt+1)); sleep 0.1
done
test -s "$work/port" || fail 'Git TLS readiness timeout'
url=https://localhost:$(cat "$work/port")/repo.git
"$panack" install --git "$url" --ref main --subdir tool > "$work/out" 2> "$work/error"
"$panack" info published-tool > "$work/out"; contains "$work/out" "$first"; contains "$work/out" 'Git subdirectory: tool'
"$panack" published-tool > "$work/out"; contains "$work/out" 'changed asset'
pass
case_name=application-git-online-update-and-offline-pin
printf 'git updated asset' > "$work/repository/tool/assets/message.txt"
/usr/bin/git -C "$work/repository" add .
/usr/bin/git -C "$work/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit -qm second
second=$(/usr/bin/git -C "$work/repository" rev-parse HEAD)
/usr/bin/git -C "$work/repository" push -q "$work/repo.git" HEAD:refs/heads/main
"$panack" update published-tool > "$work/out" 2> "$work/error"
"$panack" info published-tool > "$work/out"; contains "$work/out" "$second"
"$panack" published-tool > "$work/out"; contains "$work/out" 'git updated asset'
# A moved ref with a different package identity must not replace source pins.
sed 's/example.published/example.impostor/' "$work/repository/tool/panack.json" > "$work/manifest"
mv "$work/manifest" "$work/repository/tool/panack.json"
/usr/bin/git -C "$work/repository" add .
/usr/bin/git -C "$work/repository" -c user.name=Fixture -c user.email=fixture@example.invalid commit -qm wrong-package
/usr/bin/git -C "$work/repository" push -q "$work/repo.git" HEAD:refs/heads/main
if "$panack" update published-tool > "$work/out" 2> "$work/error"; then fail 'Git update changed package identity'; fi
contains "$work/error" 'retain the installed package identity'
"$panack" info published-tool > "$work/out"; contains "$work/out" "$second"
cp "$work/requests" "$work/requests-before"
"$panack" update published-tool --offline > "$work/out" 2> "$work/error"
"$panack" info published-tool > "$work/out"; contains "$work/out" "$second"
"$panack" update published-tool --ref "$first" --offline > "$work/out" 2> "$work/error"
"$panack" published-tool > "$work/out"; contains "$work/out" 'changed asset'
"$panack" uninstall published-tool > "$work/out" 2> "$work/error"
"$panack" install --git "$url" --ref "$second" --subdir tool --offline > "$work/out" 2> "$work/error"
"$panack" published-tool > "$work/out"; contains "$work/out" 'git updated asset'
if "$panack" install --git "$url" --ref main --subdir tool --offline > "$work/out" 2> "$work/error"; then fail 'offline branch resolved from stale cache'; fi
if "$panack" update published-tool --ref 1111111111111111111111111111111111111111 --offline > "$work/out" 2> "$work/error"; then fail 'offline missing commit accepted'; fi
cmp "$work/requests" "$work/requests-before" || fail 'offline Git operation contacted server'
kill "$pid"; wait "$pid" 2>/dev/null || :; pid=
"$panack" published-tool > "$work/out"; contains "$work/out" 'git updated asset'
pass

case_name=application-offline-git-reuse-after-repair-quarantine
store=$HOME/.local/share/panackelty/applications-v1
# Every retained Git source is damaged so the search must use verified copies,
# regardless of random revision-directory ordering. The publisher is stopped.
for revision in "$store/versions"/app.*; do
    [ -f "$revision/source-kind" ] && [ "$(cat "$revision/source-kind")" = git ] || continue
    printf changed > "$revision/source/src/main.panack"
done
"$panack" repair published-tool --offline > "$work/out" 2> "$work/error"
"$panack" update published-tool --ref "$first" --offline > "$work/out" 2> "$work/error"
"$panack" published-tool > "$work/out"; contains "$work/out" 'changed asset'
cmp "$work/requests" "$work/requests-before" || fail 'offline recovery contacted publisher'
pass

case_name=application-offline-git-reuse-from-recovery-only
"$panack" update published-tool --ref "$second" --offline > "$work/out" 2> "$work/error"
for revision in "$store/versions"/app.*; do
    [ -f "$revision/source-commit" ] && [ "$(cat "$revision/source-commit")" = "$first" ] || continue
    rm -rf "$revision"
done
"$panack" update published-tool --ref "$first" --offline > "$work/out" 2> "$work/error"
"$panack" published-tool > "$work/out"; contains "$work/out" 'changed asset'
cmp "$work/requests" "$work/requests-before" || fail 'recovery-only cache contacted publisher'
pass
