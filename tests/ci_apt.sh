#!/usr/bin/env bash
# Hermetic command-level regression tests; no root or network access required.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -r "$work"' EXIT
mkdir "$work/bin" "$work/log"
printf 'test keyring\n' > "$work/keyring"
printf 'ID=ubuntu\nVERSION_CODENAME=noble\n' > "$work/os-release"
export CI_APT_OS_RELEASE="$work/os-release" CI_APT_KEYRING="$work/keyring" CI_APT_TEST_LOG="$work/log"
cat > "$work/bin/id" <<'STUB'
#!/usr/bin/env bash
printf '%s\n' "${CI_APT_TEST_UID:-0}"
STUB
cat > "$work/bin/dpkg" <<'STUB'
#!/usr/bin/env bash
[[ "$*" == --print-architecture ]]
printf '%s\n' "${CI_APT_TEST_ARCH:-amd64}"
STUB
cat > "$work/bin/apt-get" <<'STUB'
#!/usr/bin/env bash
set -euo pipefail
args=("$@")
source_file= lists= parts= retries= http= https= errors=
while [[ ${1:-} == -o ]]; do
  case "$2" in
    Dir::Etc::sourcelist=*) source_file=${2#*=} ;;
    Dir::Etc::sourceparts=*) parts=${2#*=} ;;
    Dir::State::lists=*) lists=${2#*=} ;;
    Acquire::Retries=*) retries=${2#*=} ;;
    Acquire::http::Timeout=*) http=${2#*=} ;;
    Acquire::https::Timeout=*) https=${2#*=} ;;
    APT::Update::Error-Mode=*) errors=${2#*=} ;;
    *) exit 90 ;;
  esac
  shift 2
done
[[ "$parts" == - && "$retries" == 3 && "$http" == 30 && "$https" == 30 && "$errors" == any ]]
[[ -f "$source_file" && -d "$lists" && "$lists" != /var/lib/apt/lists ]]
grep -F "[signed-by=$CI_APT_KEYRING]" "$source_file" > /dev/null
[[ $(wc -l < "$source_file") == 3 ]]
! grep -Eq 'trusted=yes|microsoft|allow-insecure|allow-unauthenticated' "$source_file"
printf '%s\n' "${args[@]}" > "$CI_APT_TEST_LOG/$1.args"
printf '%s\n' "$source_file" > "$CI_APT_TEST_LOG/source-path"
cp "$source_file" "$CI_APT_TEST_LOG/sources"
if [[ ${CI_APT_TEST_FAIL:-} == "$1" ]]; then exit 42; fi
if [[ "$1" == install ]]; then
  [[ -f "$CI_APT_TEST_LOG/update.args" ]]
  shift
  printf '%s\n' "$@" > "$CI_APT_TEST_LOG/packages"
fi
STUB
chmod +x "$work/bin/"*
export PATH="$work/bin:$PATH"
run() { bash "$root/scripts/ci_apt.sh" "$@" > "$work/out" 2> "$work/err"; }
for release in jammy noble; do
  printf 'ID=ubuntu\nVERSION_CODENAME=%s\n' "$release" > "$work/os-release"
  run libcurl4-openssl-dev clang-18
  printf '%s\n' --yes libcurl4-openssl-dev clang-18 > "$work/expected"
  cmp "$work/expected" "$work/log/packages"
  grep -Fx "deb [signed-by=$CI_APT_KEYRING] https://archive.ubuntu.com/ubuntu $release main universe" "$work/log/sources"
  grep -F " $release-updates " "$work/log/sources"
  grep -F "https://security.ubuntu.com/ubuntu $release-security " "$work/log/sources"
  # Both operations must use exactly the same isolated indexes and source options.
  head -14 "$work/log/update.args" > "$work/update-options"
  head -14 "$work/log/install.args" > "$work/install-options"
  cmp "$work/update-options" "$work/install-options"
  test ! -e "$(cat "$work/log/source-path")"
done
for operation in update install; do
  rm -f "$work/log/"*
  export CI_APT_TEST_FAIL=$operation
  status=0
  run libssl-dev || status=$?
  [[ $status == 42 ]]
  if [[ $operation == update ]]; then test ! -e "$work/log/install.args"; fi
  test ! -e "$(cat "$work/log/source-path")"
done
unset CI_APT_TEST_FAIL
reject() {
  rm -f "$work/log/"*
  status=0
  run "$@" || status=$?
  [[ $status == 2 ]]
  test ! -e "$work/log/update.args"
}
reject
reject --allow-unauthenticated
reject 'package;command'
CI_APT_TEST_UID=1000 reject libssl-dev
CI_APT_TEST_ARCH=arm64 reject libssl-dev
printf 'ID=debian\nVERSION_CODENAME=noble\n' > "$work/os-release"
reject libssl-dev
printf 'ID=ubuntu\nVERSION_CODENAME=unknown\n' > "$work/os-release"
reject libssl-dev
printf 'ID=ubuntu\nVERSION_CODENAME=noble\n' > "$work/os-release"
: > "$work/keyring"
reject libssl-dev
# No workflow may reintroduce runner-wide APT updates or bypass the shared helper.
if grep -En 'apt-get (update|install)' "$root"/.github/workflows/*.yml; then exit 1; fi
printf '%s\n' 'CI APT: isolated signed sources, bounded acquisition, failure propagation and input checks passed.'
