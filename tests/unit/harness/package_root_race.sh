#!/bin/sh
# Keep the race oracle sensitive even when scheduling produces no successful read.
. tests/unit/harness/common.sh
fixture=$root/tests/functional/cases/cli_commands/package_root_race.sh
mkdir "$work/checkout"
cat > "$work/checkout/panack-vm" <<'VM'
#!/bin/sh
set -eu
if [ "$2" = build/tools/panack-packages.bc ]; then
    [ "$3" = prepare ] || exit 91
    # Preparation must finish before the root-replacement worker starts.
    [ ! -e "${5%/active/panack.json}/running" ] || exit 94
    if [ "$RACE_CONTROL" = preparation ]; then
        echo 'unexpected preparation failure' >&2
        exit 1
    fi
    echo descriptor
    exit 0
fi
[ "$2" = selected-compiler.bc ] && [ "$3" = run ] &&
    [ "$4" = --resolved-project ] || exit 92
[ "$(cat "$5")" = descriptor ] || exit 93
case "$RACE_CONTROL" in
    mixed) echo MIXED ;;
    unknown) echo 'unexpected compiler failure' >&2; exit 1 ;;
    unchanged) echo app-a ;;
    coherent)
        if [ ! -e observed ]; then touch observed; echo app-b; exit 0; fi
        echo 'error: package root identity changed while loading source' >&2
        exit 1 ;;
esac
VM
chmod +x "$work/checkout/panack-vm"
for mode in coherent mixed unknown unchanged preparation; do
    case_name=package-root-race-oracle-$mode
    status=0
    (cd "$work/checkout"; RACE_CONTROL=$mode sh "$fixture" selected-compiler.bc 1.0.0 stdlib) \
        > "$work/out" 2> "$work/error" || status=$?
    if [ "$mode" = coherent ]; then
        [ "$status" = 0 ] || fail 'coherent reads and identity rejections must pass'
        contains "$work/out" '1 consistent reads, 39 identity changes'
        test ! -s "$work/error" || fail 'unexpected diagnostic'
    else
        [ "$status" != 0 ] || fail 'invalid race result was accepted'
        case "$mode" in
            mixed) contains "$work/error" 'mixed or unexpected successful package output: MIXED' ;;
            unknown) contains "$work/error" 'unexpected package race failure: unexpected compiler failure' ;;
            unchanged) contains "$work/error" 'race did not exercise a package-root identity change' ;;
            preparation)
                contains "$work/error" 'unexpected preparation failure'
                contains "$work/error" 'package race preparation failed before source loading' ;;
        esac
    fi
    pass
done
