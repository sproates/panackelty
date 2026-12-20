#!/bin/sh
# Differential policy tests: the standalone bootstrap validator stays the oracle.
. tests/unit/harness/common.sh
. scripts/manager.sh
manager_root=$work/root
candidate=$manager_root/generations/gen.test
hash=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef
slot=releases/00.01.002-preview.003-macos-arm64-$hash
vm=$root/panack-vm
package=$root/build/tools/panack-packages.bc
reset_generation() {
    rm -rf "$manager_root"
    mkdir -p "$candidate" "$manager_root/$slot/share/panackelty"
    printf '3\n' > "$candidate/protocol"
    printf 'bootstrap-v3\n' > "$candidate/entry"
    printf '%s\n' "$slot" > "$candidate/runtime"
    cp "$candidate/runtime" "$candidate/manager"
    printf '\n' > "$candidate/previous"
    printf 'runtime\n' > "$candidate/bundled"
    printf 'probe app.A123 %s\n' "$hash" > "$candidate/registry"
    printf '3\n' > "$manager_root/$slot/share/panackelty/management-protocol"
}
seal() { manager_generation_hash "$candidate" > "$candidate/digest"; }
compare() {
    expected=$1
    old=false; new=false
    (manager_validate_generation "$candidate" && printf '%s\n' "$manager_protocol" "$manager_runtime" "$manager_previous") > "$work/old" 2> "$work/old-error" && old=true
    (manager_validate_generation_tool "$candidate" "$vm" "$package" && printf '%s\n' "$manager_protocol" "$manager_runtime" "$manager_previous") > "$work/new" 2> "$work/new-error" && new=true
    [ "$old" = "$expected" ] || fail "shell result $old, expected $expected"
    [ "$new" = "$expected" ] || { cat "$work/new-error" >&2; fail "helper result $new, expected $expected"; }
    if [ "$expected" = true ]; then equal_files "$work/old" "$work/new"; fi
    pass
}
case_name=manager-records-protocol3-leading-zero-slot
reset_generation; seal; compare true
case_name=manager-records-protocol2-ignores-entry
printf '2\n' > "$candidate/protocol"
printf '2\n' > "$manager_root/$slot/share/panackelty/management-protocol"
rm "$candidate/entry"; ln -s absent "$candidate/entry"
seal; compare true
case_name=manager-records-scalar-trailing-newlines-and-registry-no-final-newline
reset_generation
for record in protocol runtime manager previous bundled; do printf '\n\n' >> "$candidate/$record"; done
printf ' \tprobe\tapp.A123  %s\t' "$hash" > "$candidate/registry"
seal; printf '\n\n' >> "$candidate/digest"; compare true
case_name=manager-records-empty-registry-and-previous
reset_generation; : > "$candidate/registry"; : > "$candidate/previous"; seal; compare true
case_name=manager-records-previous-linux-slot
printf 'releases/1.2.3-linux-x86_64-%s\n' "$hash" > "$candidate/previous"; seal; compare true
for bad in nul non-ascii; do
    case_name=manager-records-scalar-$bad
    reset_generation
    if [ "$bad" = nul ]; then printf '\000' >> "$candidate/manager"
    else printf '\303\251' >> "$candidate/manager"; fi
    seal
    if manager_validate_generation_tool "$candidate" "$vm" "$package" > "$work/out" 2> "$work/error"; then fail 'malformed scalar accepted'; fi
    pass
done
for record in protocol runtime manager previous bundled digest; do
    case_name=manager-records-$record-exact-bound
    reset_generation; seal
    size=$(wc -c < "$candidate/$record")
    while [ "$size" -lt 256 ]; do printf '\n' >> "$candidate/$record"; size=$((size + 1)); done
    if [ "$record" != digest ]; then seal; fi
    compare true
    case_name=manager-records-$record-over-bound
    printf '\n' >> "$candidate/$record"
    if [ "$record" != digest ]; then seal; fi
    compare false
done
for bad in duplicate blank extra-field invalid-name invalid-revision invalid-hash cr nul invalid-utf8; do
    case_name=manager-records-registry-$bad
    reset_generation
    case "$bad" in
        duplicate) cat "$candidate/registry" > "$work/row"; cat "$work/row" >> "$candidate/registry" ;;
        blank) printf '\n' >> "$candidate/registry" ;;
        extra-field) printf 'probe app.A123 %s extra\n' "$hash" > "$candidate/registry" ;;
        invalid-name) printf 'Probe app.A123 %s\n' "$hash" > "$candidate/registry" ;;
        invalid-revision) printf 'probe app. %s\n' "$hash" > "$candidate/registry" ;;
        invalid-hash) printf 'probe app.A123 ABC\n' > "$candidate/registry" ;;
        cr) printf 'probe app.A123 %s\r\n' "$hash" > "$candidate/registry" ;;
        nul) printf 'probe app.A123 %s\000\n' "$hash" > "$candidate/registry" ;;
        invalid-utf8) printf 'probe app.A123 %s\377\n' "$hash" > "$candidate/registry" ;;
    esac
    seal
    if [ "$bad" = nul ]; then
        # Some awk implementations discard NUL; the helper deliberately refuses
        # it rather than depending on the platform's text-tool interpretation.
        if manager_validate_generation_tool "$candidate" "$vm" "$package" > "$work/out" 2> "$work/error"; then fail 'NUL accepted'; fi
        pass
    else compare false; fi
done
case_name=manager-records-registry-exact-megabyte
reset_generation
# Valid registry at the byte limit; padding is legal field whitespace.
awk -v hash="$hash" 'BEGIN { for(i=0;i<1000;i++) printf "command%d app.A123 %s\n", i, hash }' > "$candidate/registry"
size=$(wc -c < "$candidate/registry")
# Insert padding before the first row, not as a separate blank row.
awk -v count="$((1048576 - size))" 'BEGIN { for(i=0;i<count;i++) printf " " }' > "$work/padding"
cat "$work/padding" "$candidate/registry" > "$work/large"; cp "$work/large" "$candidate/registry"
seal; compare true
case_name=manager-records-registry-over-megabyte
printf ' ' >> "$candidate/registry"; seal; compare false
case_name=manager-records-dense-registry
reset_generation
awk -v hash="$hash" 'BEGIN { for(i=0;i<10000;i++) printf "command%d app.A123 %s\n", i, hash }' > "$candidate/registry"
seal; compare true
if [ "${PANACK_RECORD_PROFILE:-0}" = 1 ]; then
    for sample in 1 2 3 4 5; do
        printf 'DENSE shell %s\n' "$sample"
        time manager_validate_generation "$candidate"
        printf 'DENSE helper %s\n' "$sample"
        time manager_validate_generation_tool "$candidate" "$vm" "$package"
    done
fi
for bad in digest entry-size missing link mode directory-mode runtime-protocol slot; do
    case_name=manager-records-refuses-$bad
    reset_generation; seal
    case "$bad" in
        digest) printf '0000\n' > "$candidate/digest" ;;
        entry-size) printf '\n' >> "$candidate/entry"; seal ;;
        missing) rm "$candidate/manager" ;;
        link) mv "$candidate/manager" "$work/manager"; ln -s "$work/manager" "$candidate/manager" ;;
        mode) chmod g+w "$candidate/registry" ;;
        directory-mode) chmod o+w "$candidate" ;;
        runtime-protocol) printf '2\n' > "$manager_root/$slot/share/panackelty/management-protocol" ;;
        slot) printf 'releases/../bad\n' > "$candidate/runtime"; cp "$candidate/runtime" "$candidate/manager"; seal ;;
    esac
    compare false
done
case_name=manager-records-protocol-change-refused-before-entry-read
reset_generation; seal
if "$vm" run "$package" manager-records "$candidate" 2 > "$work/out" 2> "$work/error"; then fail 'protocol mismatch accepted'; fi
test ! -s "$work/out" || fail 'partial success output'; pass
# A fake trusted tool isolates the transport parser from record policy.
cat > "$work/fake-vm" <<'SH'
#!/bin/sh
cat "$FAKE_OUTPUT"
exit "${FAKE_STATUS:-0}"
SH
chmod +x "$work/fake-vm"
export FAKE_OUTPUT="$work/output"
for bad in extra missing marker failure; do
    case_name=manager-records-output-$bad
    printf 'manager-records-v1\n3\n%s\n\n' "$slot" > "$FAKE_OUTPUT"
    FAKE_STATUS=0; export FAKE_STATUS
    case "$bad" in
        extra) printf '\n' >> "$FAKE_OUTPUT" ;;
        missing) printf 'manager-records-v1\n3\n%s\n' "$slot" > "$FAKE_OUTPUT" ;;
        marker) printf 'other\n3\n%s\n\n' "$slot" > "$FAKE_OUTPUT" ;;
        failure) FAKE_STATUS=1 ;;
    esac
    if manager_validate_generation_tool "$candidate" "$work/fake-vm" "$package"; then fail 'malformed transport accepted'; fi
    pass
done
