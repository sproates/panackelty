#!/bin/sh
# Process/permission adapter. Manifest, archive, graph and digest policy are
# implemented by the self-hosted package tool; no JSON is parsed in shell.
set -eu
caller_umask=$(umask)
umask 077
vm=$1
package_tool=$2
compiler=$3
shift 3
fail() { printf 'panack: %s\n' "$*" >&2; exit 1; }
tool() { "$vm" run "$package_tool" "$@"; }
operation=${1:-}
[ "$#" -eq 0 ] || shift
if [ "$#" -eq 1 ] && [ "$1" = --help ]; then
    printf '%s\n' 'Usage: panack install ARCHIVE [--sha256 DIGEST] [--offline]' '       panack list | info NAME | uninstall NAME' '       panack NAME [ARGUMENTS...]'
    exit 0
fi
case "${HOME:-}" in /*) ;; *) fail 'HOME must be absolute for application commands' ;; esac
case "$HOME" in *'
'*|*"$(printf '\t')"*) fail 'HOME must not contain line separators' ;; esac
store=$HOME/.local/share/panackelty/applications-v1
registry=$store/registry
exists() { [ -e "$1" ] || [ -L "$1" ]; }
safe_parents() {
    checked=$1
    while [ "$checked" != / ]; do
        if [ -L "$checked" ]; then
            case "$checked:$(readlink "$checked")" in /var:private/var|/var:/private/var|/tmp:private/tmp|/tmp:/private/tmp) ;; *) fail "symlinked application storage ancestor: $checked" ;; esac
        fi
        if [ -e "$checked" ] && [ ! -d "$checked" ]; then fail "application storage ancestor is not a directory: $checked"; fi
        checked=${checked%/*}; [ -n "$checked" ] || checked=/
    done
}
secure_directory() {
    [ -d "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] || fail 'application storage is not an owned directory'
    [ -z "$(find "$1" -prune \( -perm -002 -o -perm -020 \) -print)" ] || fail 'application storage is writable by another user'
}
regular_owned() { [ -f "$1" ] && [ ! -L "$1" ] && [ -O "$1" ] || fail 'invalid application record'; }
safe_parents "$store"
if exists "$store"; then
    for directory in "$HOME" "$HOME/.local" "$HOME/.local/share" "$HOME/.local/share/panackelty"; do secure_directory "$directory"; done
    secure_directory "$store"
    regular_owned "$store/.owner"
    [ "$(cat "$store/.owner")" = panackelty-applications-v1 ] || fail 'unrecognised application storage'
    secure_directory "$store/versions"
else
    case "$operation" in
        install)
            for directory in "$HOME" "$HOME/.local" "$HOME/.local/share" "$HOME/.local/share/panackelty"; do
                if ! exists "$directory"; then mkdir "$directory"; fi
                secure_directory "$directory"
            done
            mkdir "$store"
            printf '%s\n' panackelty-applications-v1 > "$store/.owner"
            mkdir "$store/versions"
            : > "$registry" ;;
        list|help) exit 0 ;;
        *) fail 'no installed applications; use panack install ARCHIVE' ;;
    esac
fi
validate_registry() {
    regular_owned "$1"
    [ "$(wc -c < "$1")" -le 1048576 ] || fail 'application registry exceeds its size limit'
    # The line protocol contains only bounded ASCII names and opaque revision ids.
    awk 'NF != 3 || $1 !~ /^[a-z][a-z0-9-]*$/ || length($1)>64 || $2 !~ /^app\.[A-Za-z0-9]+$/ || length($2)>80 || length($3)!=64 || $3 ~ /[^0-9a-f]/ || seen[$1]++ {bad=1} END {exit bad}' "$1" || fail 'invalid application registry; nothing executed'
}
validate_registry "$registry"
lock=false
stage=
registry_stage=
committed=false
cleanup() {
    if [ -n "$stage" ] && ! "$committed"; then rm -rf "$stage"; fi
    [ -z "$registry_stage" ] || rm -f "$registry_stage"
    if "$lock"; then rmdir "$store/.lock" 2>/dev/null || :; fi
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mutate() {
    mkdir "$store/.lock" 2>/dev/null || fail 'application installation is locked; check for an interrupted operation'
    lock=true
}
verify_revision() {
    revision_path=$store/versions/$revision
    secure_directory "$revision_path"
    tool app-verify "$revision_path" "$digest" >/dev/null || fail 'installed application changed; reinstall from its publisher before running it'
    [ -x "$revision_path/runtime/panack-vm" ] || fail 'installed runtime is not executable'
}
lookup() {
    record=$(awk -v name="$1" '$1==name {print $2 " " $3}' "$registry")
    [ -n "$record" ] || fail 'unknown installed command; use panack list or panack install ARCHIVE'
    revision=${record%% *}
    digest=${record#* }
    if [ "${2:-verify}" = verify ]; then verify_revision; fi
}
case "$operation" in
    install)
        source= expected= offline=online
        while [ "$#" -gt 0 ]; do
            case "$1" in
                --offline) offline=offline ;;
                --sha256) [ "$#" -ge 2 ] || fail '--sha256 requires a digest'; expected=$2; shift
                    printf '%s\n' "$expected" | grep -Eq '^[0-9a-fA-F]{64}$' || fail 'invalid SHA-256 digest'
                    expected=$(printf '%s' "$expected" | tr A-F a-f) ;;
                --*) fail 'supported install form: panack install ARCHIVE [--sha256 DIGEST] [--offline]' ;;
                *) [ -z "$source" ] || fail 'install accepts one archive'; source=$1 ;;
            esac
            shift
        done
        [ -n "$source" ] || fail 'usage: panack install ARCHIVE [--sha256 DIGEST] [--offline]'
        mutate
        stage=$(mktemp -d "$store/versions/app.XXXXXXXX")
        printf '%s\n' 'Preparing application...' >&2
        tool app-extract "$source" "$stage" "$expected" "$offline" > "$stage/archive-digest"
        tool app-metadata "$stage/source" > "$stage/metadata"
        package=$(sed -n '1p' "$stage/metadata")
        # Same publisher bytes are idempotent. Different versions require the
        # explicit lifecycle command, not an implicit replacement through install.
        for previous in $(awk '{print $2}' "$registry" | sort -u); do
            revision=$previous
            digest=$(awk -v rev="$revision" '$2==rev {print $3; exit}' "$registry")
            verify_revision
            if [ "$(sed -n '1p' "$revision_path/metadata")" = "$package" ]; then
                if cmp -s "$stage/archive-digest" "$revision_path/archive-digest"; then
                    printf 'Already installed: %s\n' "$package" >&2
                    exit 0
                fi
                fail 'this application is already installed with different bytes; explicit updates are not available in this slice'
            fi
        done
        sed '1,4d' "$stage/metadata" > "$stage/commands"
        while IFS= read -r name; do
            if awk -v name="$name" '$1==name {found=1} END {exit !found}' "$registry"; then fail "command already installed: $name"; fi
        done < "$stage/commands"
        tool app-restore "$stage/source" "$offline" >&2
        mkdir "$stage/commands-bytecode" "$stage/runtime"
        cp "$vm" "$stage/runtime/panack-vm"
        chmod 700 "$stage/runtime/panack-vm"
        while IFS= read -r name; do
            tool app-prepare "$stage/source" "$name" > "$stage/resolved.json"
            "$vm" run "$compiler" compile --resolved-project "$stage/resolved.json" -o "$stage/commands-bytecode/$name.bc" >&2
            "$stage/runtime/panack-vm" check "$stage/commands-bytecode/$name.bc" >&2
        done < "$stage/commands"
        rm "$stage/resolved.json"
        printf '%s\n' "$source" > "$stage/source-location"
        digest=$(tool app-hash "$stage")
        revision=${stage##*/}
        registry_stage=$(mktemp "$store/.registry.XXXXXX")
        awk '{print}' "$registry" > "$registry_stage"
        while IFS= read -r name; do printf '%s %s %s\n' "$name" "$revision" "$digest" >> "$registry_stage"; done < "$stage/commands"
        validate_registry "$registry_stage"
        # From this point retain the immutable revision even if interrupted:
        # deleting it after an uncertain registry rename could break readers.
        committed=true
        mv "$registry_stage" "$registry"
        registry_stage=
        while IFS= read -r name; do printf 'Installed: panack %s\n' "$name" >&2; done < "$stage/commands"
        ;;
    invoke)
        [ "$#" -ge 1 ] || fail 'missing command name'
        name=$1; shift
        lookup "$name"
        PANACKELTY_APPLICATION_ROOT=$revision_path/source
        PANACKELTY_VM_PATH=$revision_path/runtime/panack-vm
        PANACKELTY_VERSION=$(sed -n '3p' "$revision_path/metadata")
        unset PANACKELTY_COMPILER_PATH PANACKELTY_STDLIB_PATH
        export PANACKELTY_APPLICATION_ROOT PANACKELTY_VM_PATH PANACKELTY_VERSION
        # Registry revisions are retained, so uninstall cannot remove files from
        # an executing tool. No compilation, network or dependency setup here.
        umask "$caller_umask"
        exec "$revision_path/runtime/panack-vm" run "$revision_path/commands-bytecode/$name.bc" "$@"
        ;;
    list|help)
        [ "$#" -eq 0 ] || fail 'list takes no arguments'
        while read -r name revision digest || [ -n "$name" ]; do
            verify_revision
            description=$(sed -n '4p' "$revision_path/metadata")
            printf '%s  %s\n' "$name" "$description"
        done < "$registry"
        ;;
    info)
        [ "$#" -eq 1 ] || fail 'usage: panack info NAME'
        lookup "$1"
        sed -n '1,4p' "$revision_path/metadata"
        printf 'Commands:\n'
        cat "$revision_path/commands"
        ;;
    uninstall)
        [ "$#" -eq 1 ] || fail 'usage: panack uninstall NAME'
        mutate
        lookup "$1" remove
        registry_stage=$(mktemp "$store/.registry.XXXXXX")
        awk -v rev="$revision" '$2!=rev' "$registry" > "$registry_stage"
        mv "$registry_stage" "$registry"
        registry_stage=
        printf '%s\n' 'Application commands removed. Immutable files are retained; cleanup is not yet implemented.' >&2
        ;;
    *) fail 'unknown application operation' ;;
esac
