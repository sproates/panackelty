#!/bin/sh
# Diagnostic only: measure managed launch phases and count selected utilities.
. tests/unit/harness/common.sh
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
measure() {
    label=$1; shift
    /usr/bin/time -p "$@" > "$work/out" 2> "$work/error"
    elapsed=$(awk '$1=="real" {value=$2} END {print value}' "$work/error")
    printf 'MEASURE\t%s\t%s\n' "$label" "$elapsed"
}
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
# Compare the adapters in disposable packaged bytes, retaining identical current
# package bytecode on both sides (the baseline does not call the new helper). The caller
# must name a reviewed local revision; no installation outside this test is edited.
if [ -n "${PANACK_PROFILE_BASELINE:-}" ]; then
    for adapter in manager.sh entry-library.sh applications.sh; do
        git show "$PANACK_PROFILE_BASELINE:scripts/$adapter" > "$work/stage/panackelty/libexec/panackelty/$adapter"
    done
    sed '$d' "$work/stage/panackelty/libexec/panackelty/applications.sh" > "$work/stage/panackelty/libexec/panackelty/application-driver.sh"
fi
version=$(cat VERSION)
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/runtime.tar.gz" -C "$work/stage" panackelty
if command -v sha256sum >/dev/null; then digest=$(sha256sum < "$work/runtime.tar.gz"); else digest=$(shasum -a 256 < "$work/runtime.tar.gz"); fi
digest=${digest%% *}
# Start shell discovery with system tools only; no inherited user PATH or rc files.
if [ -x /bin/zsh ]; then shell=/bin/zsh; else shell=/bin/bash; fi
install_home() {
    HOME=$work/$1; export HOME
    mkdir "$HOME"
    unset ZDOTDIR SUDO_USER
    SHELL=$shell; export SHELL
    measure "$1-runtime-install" sh scripts/install.sh --version "$version" --archive "$work/runtime.tar.gz" --sha256 "$digest" --configure-path
    env -i HOME="$HOME" SHELL="$shell" PATH=/usr/bin:/bin:/usr/sbin:/sbin "$shell" -lic 'command -v panack' > "$work/discovery" 2> "$work/shell-error"
    test "$(cat "$work/discovery")" = "$HOME/.local/bin/panack" || fail 'fresh shell did not discover installed panack'
    panack=$HOME/.local/bin/panack
    "$panack" --version > "$work/out"; contains "$work/out" "$version"
}
case_name=managed-launch-diagnosis
install_home diagnostic
"$panack" init "$work/probe-tool" > "$work/out"
case "${PANACK_PROFILE_ASSETS:-0}" in
    0) ;;
    1) mkdir "$work/probe-tool/src/assets"
       dd if=/dev/zero of="$work/probe-tool/src/assets/blob" bs=1048576 count=8 2> "$work/dd.log"
       i=1; while [ "$i" -le 256 ]; do printf 'asset %s\n' "$i" > "$work/probe-tool/src/assets/file-$i"; i=$((i+1)); done ;;
    *) fail 'PANACK_PROFILE_ASSETS must be 0 or 1' ;;
esac
"$panack" install --path "$work/probe-tool" --offline > "$work/out" 2> "$work/error"
manager=$HOME/.local/opt/panackelty-installer
generation=$(cat "$manager/active")
runtime=$manager/$(cat "$manager/generations/$generation/runtime")
revision=$(awk '$1=="probe-tool" {print $2}' "$manager/generations/$generation/registry")
expected=$(awk '$1=="probe-tool" {print $3}' "$manager/generations/$generation/registry")
app=$HOME/.local/share/panackelty/applications-v1/versions/$revision
for i in 1 2 3 4 5; do
    measure "managed-version-$i" "$panack" --version
    measure "revision-verify-$i" "$runtime/libexec/panackelty/panack-vm" run "$runtime/share/panackelty/panack-packages-v1.bc" app-verify "$app" "$expected"
    measure "application-$i" "$panack" probe-tool
    contains "$work/out" 'Hello from Panackelty!'
    measure "generation-verify-$i" /bin/sh -c '. "$1/libexec/panackelty/manager.sh"; manager_root=$2; manager_validate_generation "$3"' probe "$runtime" "$manager" "$manager/generations/$generation"
done
mkdir "$work/trace-bin"
TRACE_FILE=$work/processes; export TRACE_FILE
for command in find cat wc awk grep sed dirname readlink mktemp rm mkdir rmdir sha256sum shasum; do
    executable=$(command -v "$command") || continue
    printf '#!/bin/sh\nprintf "%%s\\n" "%s" >> "$TRACE_FILE"\nexec "%s" "$@"\n' "$command" "$executable" > "$work/trace-bin/$command"
    chmod +x "$work/trace-bin/$command"
done
PATH="$work/trace-bin:$PATH" "$panack" probe-tool > "$work/out" 2> "$work/error"
contains "$work/out" 'Hello from Panackelty!'
printf 'PROCESS_COUNTS\n'; sort "$TRACE_FILE" | uniq -c
