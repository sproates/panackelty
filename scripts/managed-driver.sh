# Function-only runtime entry, called by the stable protected supervisor.
managed_driver() {
    set -eu
    driver_generation=$1; driver_runtime=$2; shift 2
    driver_context=ordinary
    driver_library=$driver_runtime/libexec/panackelty
    . "$driver_library/application-driver.sh"
    . "$driver_library/command-driver.sh"
    if [ "${1:-}" = --bundled-http ]; then
        shift
        command_driver "$driver_runtime/bin/panack" run "$driver_runtime/share/panackelty/http-server-v1.bc" "$@"
    else command_driver "$driver_runtime/bin/panack" "$@"; fi
}
managed_maintenance() {
    set -eu
    driver_generation=$1; driver_runtime=$2; shift 2
    driver_context=maintenance
    driver_library=$driver_runtime/libexec/panackelty
    . "$driver_library/manager.sh"
    manager_root=$HOME/.local/opt/panackelty-installer
    manager_validate_generation "$driver_generation" || return 1
    runtime_vm=$driver_library/panack-vm
    runtime_package_tool=$driver_runtime/share/panackelty/panack-packages-v1.bc
    . "$driver_library/runtime-records.sh"
    . "$driver_library/retirement.sh"
    case "${1:-}" in
        cleanup)
            [ "$#" = 1 ] || return 2
            # Run application cleanup in a child shell, keeping its local traps
            # separate from the runtime retirement transaction.
            ( . "$driver_library/application-driver.sh"
              application_main maintenance "$driver_generation" "$driver_library" "$runtime_vm" "$runtime_package_tool" "$driver_runtime/share/panackelty/compiler-v10.bc" cleanup )
            runtime_retire cleanup ;;
        toolchain)
            [ "$#" = 3 ] && [ "$2" = uninstall ] || return 2
            runtime_retire uninstall "$3" ;;
        *) return 2 ;;
    esac
}
