#!/bin/sh
# Prove clean development, bootstrap, conformance and packaging with only
# explicitly allowed native tools visible. Hosted machines need not be altered.
set -eu
[ "$#" -le 1 ] || { echo 'expected at most one isolated validation suite' >&2; exit 2; }
suite=${1:-all}
case "$suite" in
    all|compiler|runtime|runtime-groups|bootstrap|conformance-source|conformance-bytecode|next-smoke) ;;
    *) echo 'unknown isolated validation suite' >&2; exit 2 ;;
esac
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-native-environment.XXXXXX")
finish() {
    result=$?
    if [ "$result" != 0 ] && [ -s "$work/process-launch.log" ]; then
        echo 'Process launch failures (expected negative tests may also appear):' >&2
        cat "$work/process-launch.log" >&2 || :
    fi
    rm -rf "$work"
    exit "$result"
}
trap finish 0
trap 'exit 1' HUP INT TERM
mkdir "$work/bin"
for utility in sh bash git make cc gcc clang node as ld ar ranlib xcrun xcodebuild curl curl-config openssl security ps pgrep \
    awk basename cat chmod cmp comm cp cut date dd diff dirname env find grep gzip \
    head install ldd ln ls mkdir mkfifo mktemp mv od otool pkgutil readlink realpath rm rmdir sed sha256sum shasum \
    sleep sort stat sw_vers sysctl tail tar tee time touch tr uname wc which xargs; do
    if [ "$utility" = time ]; then
        # bash reports its keyword from command -v; the isolated PATH needs the
        # external POSIX utility used by dash and command time alike.
        path=$(
            set -f
            IFS=:
            for directory in $PATH; do
                directory=${directory:-.}
                if [ -f "$directory/time" ] && [ -x "$directory/time" ]; then
                    directory=$(CDPATH= cd "$directory" && pwd -P)
                    printf '%s/time\n' "$directory"
                    break
                fi
            done
        )
    else
        path=$(command -v "$utility" || :)
    fi
    if [ -n "$path" ]; then ln -s "$path" "$work/bin/$utility"; fi
done
PATH=$work/bin
export PATH
case "$suite" in
    all|runtime|runtime-groups)
        for utility in curl ps pgrep; do
            command -v "$utility" >/dev/null || { printf 'isolated runtime requires %s on PATH\n' "$utility" >&2; exit 1; }
        done ;;
esac
PANACK_PROCESS_LAUNCH_TRACE=$work/process-launch.log
export PANACK_PROCESS_LAUNCH_TRACE
unset PYTHONPATH PYTHONHOME VIRTUAL_ENV CONDA_PREFIX
language=py
language=${language}thon
for interpreter in "$language" "${language}2" "${language}3" "${language}3.12"; do
    if command -v "$interpreter" >/dev/null 2>&1; then
        echo 'isolated environment exposes an interpreter' >&2; exit 1
    fi
done
cd "$root"
make clean
if [ "$suite" = all ]; then
    VALIDATION_PROFILE_RUN=clean sh tests/profile_command.sh clean/check make check
    VALIDATION_PROFILE_RUN=package sh tests/profile_command.sh package make package
else
    VALIDATION_PROFILE_RUN=$suite sh tests/profile_command.sh "ci/$suite" make "ci-$suite"
fi
echo 'isolated native development and package validation: passed'
