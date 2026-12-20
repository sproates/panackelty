#!/bin/sh
. tests/unit/harness/common.sh
. scripts/manager.sh
case_name=manager-batched-permissions
mkdir "$work/first directory" "$work/second directory"
printf first > "$work/first record"; printf second > "$work/second record"
chmod 700 "$work/first directory" "$work/second directory"
chmod 600 "$work/first record" "$work/second record"
manager_owned_dir "$work/first directory" "$work/second directory"
manager_file "$work/first record" "$work/second record"
for position in first second; do
    for mode in 620 602; do
        chmod "$mode" "$work/$position record"
        if manager_file "$work/first record" "$work/second record" 2> "$work/error"; then fail 'writable record accepted'; fi
        chmod 600 "$work/$position record"
    done
    for mode in 720 702; do
        chmod "$mode" "$work/$position directory"
        if manager_owned_dir "$work/first directory" "$work/second directory" 2> "$work/error"; then fail 'writable directory accepted'; fi
        chmod 700 "$work/$position directory"
    done
    mv "$work/$position record" "$work/held"
    if manager_file "$work/first record" "$work/second record" 2> "$work/error"; then fail 'missing record accepted'; fi
    ln -s "$work/held" "$work/$position record"
    if manager_file "$work/first record" "$work/second record" 2> "$work/error"; then fail 'symlinked record accepted'; fi
    rm "$work/$position record"; mv "$work/held" "$work/$position record"
    mv "$work/$position directory" "$work/held-directory"
    ln -s "$work/held-directory" "$work/$position directory"
    if manager_owned_dir "$work/first directory" "$work/second directory" 2> "$work/error"; then fail 'symlinked directory accepted'; fi
    rm "$work/$position directory"; mv "$work/held-directory" "$work/$position directory"
done
if manager_file "$work/first record" "$work/first directory" 2> "$work/error"; then fail 'directory accepted as file'; fi
if manager_owned_dir "$work/first directory" "$work/first record" 2> "$work/error"; then fail 'file accepted as directory'; fi
if manager_file || manager_owned_dir; then fail 'empty batch accepted'; fi
# A failed external permission probe is a refusal, even when it prints nothing.
mkdir "$work/bin"
printf '#!/bin/sh\nexit 9\n' > "$work/bin/find"; chmod +x "$work/bin/find"
if PATH="$work/bin:$PATH" manager_file "$work/first record" "$work/second record"; then fail 'failed permission probe accepted'; fi
if PATH="$work/bin:$PATH" manager_owned_dir "$work/first directory" "$work/second directory"; then fail 'failed directory probe accepted'; fi
pass
