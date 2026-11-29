# Conservative link-only comparison. Unsupported syntax stays byte-significant.
# This is not a Markdown/C parser: only ordinary prose links and the two known
# benchmark header forms are eligible. Code, HTML and inline-code lines survive.
BEGIN { fence=0 }
kind == "comment" {
    if (NR == 1 && $0 ~ /^\/\* Opt-in (operation|map\/set lookup) benchmark; see docs\/[A-Za-z0-9_\/-]+\.md\. \*\/$/)
        sub(/docs\/[A-Za-z0-9_\/-]+\.md/, "@DOCUMENT@")
    print; next
}
/^[ \t]*(```|~~~)/ { fence=!fence; print; next }
fence || /^[ \t]/ || /[`<>"\047\\{}=]/ { print; next }
{
    text=$0; result=""
    while (match(text, /\[[^][]+\]\([A-Za-z0-9_.\/-]+\.md(#[A-Za-z0-9_-]+)?\)/)) {
        before=substr(text,1,RSTART-1); link=substr(text,RSTART,RLENGTH)
        sub(/\]\(.*/, "](@DOCUMENT@)", link)
        result=result before link; text=substr(text,RSTART+RLENGTH)
    }
    print result text
}
END { if (fence) exit 1 }
