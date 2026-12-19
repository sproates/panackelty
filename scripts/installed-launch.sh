#!/bin/sh
# No runtime payload is opened before protected managed entry.
set -eu
invoked=$0
invoked_bin=$(CDPATH= cd -L -- "$(dirname -- "$invoked")" && pwd -L)
root=${HOME:-}/.local/opt/panackelty-installer
case "$invoked" in
    "$root/current/bin/panack") if [ -d "$root/bootstrap-v3" ]; then exec "$root/bootstrap-v3/dispatcher" "$@"; fi ;;
esac
launcher=$invoked
while [ -L "$launcher" ]; do
    launcher_dir=$(CDPATH= cd -- "$(dirname -- "$launcher")" && pwd -P)
    target=$(readlink "$launcher")
    case "$target" in /*) launcher=$target ;; *) launcher=$launcher_dir/$target ;; esac
done
bin=$(CDPATH= cd -- "$(dirname -- "$launcher")" && pwd -P)
runtime=$(CDPATH= cd -- "$bin/.." && pwd -P)
root_physical=$root
if [ -d "$root" ]; then root_physical=$(CDPATH= cd -- "$root" && pwd -P); fi
case "$runtime" in
    "$root_physical"/releases/*)
        if [ -d "$root/bootstrap-v3" ]; then
            case "$invoked_bin" in
                "$root/current/bin"|"$root_physical/current/bin") exec "$root/bootstrap-v3/dispatcher" "$@" ;;
                *) exec "$root/bootstrap-v3/dispatcher" --runtime "releases/${runtime##*/}" -- "$@" ;;
            esac
        fi
        # Protocol-2 releases remain non-reclaimable. A new entry-capable release
        # cannot fall back to an unprotected path during incomplete migration.
        if [ -e "$runtime/share/panackelty/runtime-entry" ]; then
            echo 'panack: protected entry is unavailable; finish installer migration' >&2
            exit 1
        fi ;;
esac
. "$runtime/libexec/panackelty/command-driver.sh"
driver_context=legacy; driver_generation=; driver_library=$runtime/libexec/panackelty
. "$driver_library/application-driver.sh"
if [ "${1:-}" = --bundled-http ]; then
    shift
    command_driver "$runtime/bin/panack" run "$runtime/share/panackelty/http-server-v1.bc" "$@"
else
    command_driver "$runtime/bin/panack" "$@"
fi
