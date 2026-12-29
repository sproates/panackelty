#!/bin/sh
# Exercise the application adapter's own admission, without bootstrap filtering.
. tests/unit/harness/common.sh
umask 077
HOME=$work/home; export HOME
manager_root=$HOME/.local/opt/panackelty-installer
store=$HOME/.local/share/panackelty/applications-v1
library=$work/library
mkdir -p "$manager_root/generations" "$store/versions" "$library"
cp scripts/manager.sh scripts/http-ownership.sh "$library/"
sed '$d' scripts/applications.sh > "$library/application-driver.sh"
. scripts/manager.sh
slot=releases/1.0.0-linux-x86_64-$(printf '%064d' 1)
mkdir -p "$manager_root/$slot/share/panackelty"
printf '2\n' > "$manager_root/$slot/share/panackelty/management-protocol"
printf 'panackelty-installer-v2\n' > "$manager_root/.installer"
printf 'panackelty-applications-v2\n' > "$store/.owner"
printf 'gen.current\n' > "$manager_root/active"
for name in current pinned; do
    generation=$manager_root/generations/gen.$name
    mkdir "$generation"
    printf '2\n' > "$generation/protocol"
    printf '%s\n' "$slot" > "$generation/runtime"
    cp "$generation/runtime" "$generation/manager"
    printf '\n' > "$generation/previous"
    printf 'runtime\n' > "$generation/bundled"
    : > "$generation/registry"
    manager_generation_hash "$generation" > "$generation/digest"
done
admission() {
    # An unknown operation must reach dispatch only after successful admission.
    if sh -c '. "$1/application-driver.sh"; application_main ordinary "$2" "$1" /bin/false unused unused admission-probe' \
        probe "$library" "$1" > "$work/out" 2> "$work/error"; then fail 'unknown operation succeeded'; fi
    contains "$work/error" "$2"
}
case_name=application-current-and-distinct-pinned-admission
admission "$manager_root/generations/gen.current" 'unknown application operation'
admission "$manager_root/generations/gen.pinned" 'unknown application operation'
pass
for name in current pinned; do
    case_name=application-$name-registry-admission
    generation=$manager_root/generations/gen.$name
    for malformed in duplicate invalid-command invalid-revision invalid-digest oversized; do
        pin=$(printf '%064d' 2)
        case "$malformed" in
            duplicate) printf 'tool app.valid %s\ntool app.valid %s\n' "$pin" "$pin" ;;
            invalid-command) printf 'Bad app.valid %s\n' "$pin" ;;
            invalid-revision) printf 'tool ../escape %s\n' "$pin" ;;
            invalid-digest) printf 'tool app.valid broken\n' ;;
            oversized) dd if=/dev/zero bs=1048577 count=1 2>/dev/null ;;
        esac > "$generation/registry"
        # Correct digest makes registry policy, rather than hashing, reject it.
        manager_generation_hash "$generation" > "$generation/digest"
        if [ "$name" = current ]; then reason='invalid committed manager generation'
        else reason='invalid pinned generation'; fi
        admission "$generation" "$reason"
    done
    : > "$generation/registry"
    manager_generation_hash "$generation" > "$generation/digest"
    admission "$generation" 'unknown application operation'
    printf 'damaged\n' > "$generation/digest"
    admission "$generation" 'generation integrity mismatch'
    manager_generation_hash "$generation" > "$generation/digest"
    pass
done
# A registry changed after initial admission must be checked again under the
# lease/mutation gate, even when the generation identity is unchanged.
case_name=application-refreshes-registry-at-protected-gates
printf '3\n' > "$manager_root/$slot/share/panackelty/management-protocol"
for name in current pinned; do
    generation=$manager_root/generations/gen.$name
    printf '3\n' > "$generation/protocol"
    printf 'bootstrap-v3\n' > "$generation/entry"
    manager_generation_hash "$generation" > "$generation/digest"
done
admission "$manager_root/generations/gen.current" 'unknown application operation'
admission "$manager_root/generations/gen.pinned" 'unknown application operation'
mkdir "$work/fault-bin"
cat > "$work/fault-bin/mkdir" <<'SH'
#!/bin/sh
/bin/mkdir "$@" || exit $?
if [ "$#" = 1 ] && [ "$1" = "$ADMISSION_GATE" ]; then
    printf 'bad registry\n' > "$ADMISSION_GENERATION/registry"
    . "$ADMISSION_LIBRARY/manager.sh"
    manager_root=$HOME/.local/opt/panackelty-installer
    manager_generation_hash "$ADMISSION_GENERATION" > "$ADMISSION_GENERATION/digest"
fi
SH
chmod +x "$work/fault-bin/mkdir"
ADMISSION_GENERATION=$manager_root/generations/gen.current
ADMISSION_LIBRARY=$library
export ADMISSION_GENERATION ADMISSION_LIBRARY
for operation in list invoke uninstall; do
    case "$operation" in
        list|invoke) ADMISSION_GATE=$manager_root/.launch-lock-v3; reason='invalid pinned manager generation' ;;
        uninstall) ADMISSION_GATE=$manager_root/.manager-lock-v3; reason='invalid committed manager generation' ;;
    esac
    export ADMISSION_GATE
    if PATH="$work/fault-bin:$PATH" sh -c '
        library=$1; generation=$2; operation=$3
        . "$library/application-driver.sh"
        if [ "$operation" = list ]; then set -- list; else set -- "$operation" tool; fi
        application_main ordinary "$generation" "$library" /bin/false unused unused "$@"
    ' probe "$library" "$ADMISSION_GENERATION" "$operation" > "$work/out" 2> "$work/error"; then fail 'changed registry accepted at gate'; fi
    contains "$work/error" "$reason"
    : > "$ADMISSION_GENERATION/registry"
    manager_generation_hash "$ADMISSION_GENERATION" > "$ADMISSION_GENERATION/digest"
done
pass
# Legacy storage still needs its independent registry validator.
case_name=application-legacy-registry-admission
mv "$manager_root" "$work/held-manager"
printf 'panackelty-applications-v1\n' > "$store/.owner"
printf 'bad registry\n' > "$store/registry"
admission '' 'invalid application registry'
: > "$store/registry"
admission '' 'unknown application operation'
pass
