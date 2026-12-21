# Function-only maintenance operations. The stable supervisor owns both locks.
runtime_retire() {
    retire_operation=$1; retire_version=${2:-}
    retire_fail() { printf 'panack retirement: %s\n' "$*" >&2; return 1; }
    if [ "$retire_operation" = uninstall ]; then
        printf '%s\n' "$retire_version" | awk 'NR!=1 || $0!~/^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(-alpha\.(0|[1-9][0-9]*))?$/ {bad=1} END {exit (bad || NR!=1)}' || return 2
    fi
    retire_stage=$(mktemp -d "$manager_root/.retirement.XXXXXXXX") || return 1
    # Scratch plans contain no runtime-use authority. Durable records below
    # carry recovery state; the supervisor retains locks on uncertain death.
    trap 'rm -rf "$retire_stage"' 0
    trap 'exit 143' TERM
    trap 'exit 130' INT
    trap 'exit 129' HUP
    for preparation in "$manager_root"/.stage.* "$manager_root"/.toolchain.*; do
        [ ! -e "$preparation" ] || [ "$preparation" = "$retire_stage" ] || {
            rm -rf "$retire_stage"; retire_fail 'unfinished preparation prevents retirement'; return 1;
        }
    done
    printf '%s\n' "$manager_runtime" "$manager_previous" > "$retire_stage/roots"
    retire_store=$HOME/.local/share/panackelty/applications-v1
    retire_application_path() {
        retire_app=$retire_store/versions/$1
        if "$runtime_vm" run "$runtime_package_tool" app-verify "$retire_app" "$2" >/dev/null 2>&1; then return 0; fi
        manager_owned_dir "$retire_store/recovery" || return 1
        retire_app=$retire_store/recovery/$1
        manager_owned_dir "$retire_app" || return 1
        "$runtime_vm" run "$runtime_package_tool" app-verify "$retire_app" "$2" >/dev/null
    }
    : > "$retire_stage/app-versions"
    for retire_revision in $(awk '{print $2}' "$manager_generation/registry" | sort -u); do
        retire_digest=$(awk -v r="$retire_revision" '$2==r {print $3; exit}' "$manager_generation/registry")
        retire_application_path "$retire_revision" "$retire_digest" || return 1
        sed -n '3p' "$retire_app/metadata" >> "$retire_stage/app-versions"
        if [ -e "$retire_app/previous" ] || [ -L "$retire_app/previous" ]; then
            manager_file "$retire_app/previous" || return 1
            awk 'NR!=1 || NF!=2 || $1!~/^app\.[A-Za-z0-9]+$/ || length($2)!=64 || $2~/[^0-9a-f]/ {bad=1} END {exit (bad || NR!=1)}' "$retire_app/previous" || return 1
            read -r retire_previous retire_previous_digest < "$retire_app/previous"
            retire_application_path "$retire_previous" "$retire_previous_digest" || return 1
            sed -n '3p' "$retire_app/metadata" >> "$retire_stage/app-versions"
        fi
    done
    : > "$retire_stage/candidates"
    retire_found=false
    for retire_payload in "$manager_root/releases/"*; do
        [ -e "$retire_payload" ] || [ -L "$retire_payload" ] || continue
        retire_slot=${retire_payload##*/}
        manager_slot "releases/$retire_slot" || { retire_fail 'unknown release entry prevents retirement'; return 1; }
        retire_release=${retire_slot%-*-*}; retire_release=${retire_release%-*}
        # Platform has two hyphen-separated components; strip it and the digest.
        case "$retire_slot" in
            *-macos-arm64-*) retire_release=${retire_slot%-macos-arm64-*}; retire_platform=macos-arm64 ;;
            *-linux-x86_64-*) retire_release=${retire_slot%-linux-x86_64-*}; retire_platform=linux-x86_64 ;;
        esac
        if [ "$retire_operation" = uninstall ] && [ "$retire_release" != "$retire_version" ]; then continue; fi
        retire_found=true
        retire_reason=
        if grep -Fxq "releases/$retire_slot" "$retire_stage/roots"; then retire_reason='selected or previous toolchain'; fi
        if grep -Fxq "$retire_release" "$retire_stage/app-versions"; then retire_reason='current or previous application runtime'; fi
        if [ ! -f "$retire_payload/share/panackelty/runtime-entry" ] ||
           [ "$(cat "$retire_payload/share/panackelty/runtime-entry")" != 1 ] ||
           [ ! -f "$manager_root/runtime-records/$retire_slot/entry" ] ||
           [ "$(cat "$manager_root/runtime-records/$retire_slot/entry")" != 1 ]; then retire_reason='legacy or unrecorded runtime'; fi
        if [ -n "$retire_reason" ]; then
            if [ "$retire_operation" = uninstall ]; then
                rm -rf "$retire_stage"; retire_fail "retained $retire_release: $retire_reason; explicit intent unchanged"; return 1
            fi
            continue
        fi
        runtime_official_url=https://github.com/sproates/panackelty/releases/download/v$retire_release/panackelty-$retire_release-$retire_platform.tar.gz
        runtime_receipt_verify "$retire_slot" || return 1
        if [ "$retire_operation" = cleanup ] && [ -e "$receipt/explicit" ]; then continue; fi
        printf '%s\n' "$retire_slot" >> "$retire_stage/candidates"
    done
    if [ "$retire_operation" = uninstall ] && ! "$retire_found"; then
        for retired_record in "$manager_root/retirement-records/$retire_version-"*; do
            [ -d "$retired_record" ] && [ ! -L "$retired_record" ] || continue
            retire_found=true
        done
        if ! "$retire_found"; then rm -rf "$retire_stage"; retire_fail 'toolchain is not installed'; return 1; fi
    fi
    for retire_directory in retired-runtimes retirement-records; do
        [ -e "$manager_root/$retire_directory" ] || mkdir "$manager_root/$retire_directory" || return 1
        manager_owned_dir "$manager_root/$retire_directory" || return 1
    done
    while IFS= read -r retire_slot; do
        retire_payload=$manager_root/releases/$retire_slot
        retire_record=$manager_root/retirement-records/$retire_slot
        [ ! -e "$manager_root/retired-runtimes/$retire_slot" ] && [ ! -L "$manager_root/retired-runtimes/$retire_slot" ] || return 1
        mkdir "$retire_stage/record" || return 1
        printf '%s\n' "$retire_operation" > "$retire_stage/record/intent" || return 1
        printf '%s\n' "${manager_generation##*/}" > "$retire_stage/record/generation" || return 1
        "$runtime_vm" run "$runtime_package_tool" app-entry-digests "$retire_payload" > "$retire_stage/record/inventory" || return 1
        cp "$manager_root/runtime-records/$retire_slot/tree" "$retire_stage/record/tree" || return 1
        "$runtime_vm" run "$runtime_package_tool" app-verify "$retire_payload" "$(cat "$retire_stage/record/tree")" >/dev/null || return 1
        if [ -e "$retire_record" ] || [ -L "$retire_record" ]; then
            manager_owned_dir "$retire_record" || return 1
            for field in inventory tree intent generation; do manager_file "$retire_record/$field" || return 1; done
            cmp -s "$retire_record/tree" "$retire_stage/record/tree" && cmp -s "$retire_record/inventory" "$retire_stage/record/inventory" || return 1
            [ "$(cat "$retire_record/intent")" = "$retire_operation" ] || { retire_fail 'repeat the original retirement operation'; return 1; }
            rm -rf "$retire_stage/record" || return 1
        else mv "$retire_stage/record" "$retire_record" || return 1; fi
        # Retirement itself removes explicit installation intent, only after
        # every retention root and receipt has passed the complete plan.
        mv "$retire_payload" "$manager_root/retired-runtimes/$retire_slot" || return 1
    done < "$retire_stage/candidates"
    for retire_payload in "$manager_root/retired-runtimes/"*; do
        [ -e "$retire_payload" ] || [ -L "$retire_payload" ] || continue
        retire_slot=${retire_payload##*/}
        manager_slot "releases/$retire_slot" || return 1
        manager_owned_dir "$retire_payload" || return 1
        retire_record=$manager_root/retirement-records/$retire_slot
        manager_owned_dir "$retire_record" && manager_file "$retire_record/inventory" && manager_file "$retire_record/tree" || return 1
        [ ! -e "$manager_root/releases/$retire_slot" ] && [ ! -L "$manager_root/releases/$retire_slot" ] || return 1
        [ "$(wc -c < "$retire_record/inventory")" -le 1064960 ] || return 1
        awk 'length($0)!=64 || $0~/[^0-9a-f]/ {exit 1}' "$retire_record/inventory" || return 1
        "$runtime_vm" run "$runtime_package_tool" app-entry-digests "$retire_payload" > "$retire_stage/survivors" || return 1
        sort "$retire_record/inventory" > "$retire_stage/original" || return 1
        sort -o "$retire_stage/survivors" "$retire_stage/survivors" || return 1
        comm -23 "$retire_stage/survivors" "$retire_stage/original" > "$retire_stage/changes" || return 1
        [ ! -s "$retire_stage/changes" ] || { retire_fail 'retired runtime changed; nothing removed from it'; return 1; }
        if [ -e "$manager_root/runtime-records/$retire_slot" ]; then
            manager_owned_dir "$manager_root/runtime-records/$retire_slot" || return 1
            [ ! -e "$retire_record/receipt" ] && [ ! -L "$retire_record/receipt" ] || return 1
            mv "$manager_root/runtime-records/$retire_slot" "$retire_record/receipt" || return 1
        fi
        manager_owned_dir "$retire_record/receipt" || return 1
        rm -rf "$retire_payload" || return 1
        # Keep the retirement record as a tombstone. Reinstallation must use a
        # new verified acquisition and explicitly reconcile this identity.
        printf 'Removed inactive toolchain: %s\n' "$retire_slot"
    done
    rm -rf "$retire_stage"
}
