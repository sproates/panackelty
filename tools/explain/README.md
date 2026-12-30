# Explore a compiler decision

Two tickets cost 50 credits. The booking function checks both the available
seats and the credit balance. Which check would you change, and why?

From the checkout root, open the function in a terminal.

```sh
./bin/panack explain tools/explain/samples/booking.panack --function book_pair
```

Statements appear in source order. Use Up and Down to choose a statement.
Enter shows the decisions the compiler made there. Select a decision and press
Enter for its explanation. When a supporting source is available, Enter again
opens it. Left returns to the same selection. Press q to quit.

For the booking example, press **n** to jump directly to the unproved
subtraction. Compare the minimum credit established by the condition with the
cost of the booking. Edit the condition in your copy and repeat the command to
compare the result. A successful compilation also lets you inspect the
instructions generated for a statement. The explorer checks your code without
running it.

Use `--text` for a non-interactive report. Piping the output also selects text mode
and is plain by default. `panack explain --color=never --text SOURCE --function NAME`
forces plain text; the [colour controls](../../docs/guides/TOOLCHAIN.md#diagnostic-colours)
apply to text reports, not the interactive explorer.

To inspect a captured value, open `tools/explain/samples/capture.panack` with
`--function greeting`. Select `() => message`, then `capture message`. The
explanation describes when the value is retained; Enter follows its declaration.
Rejected mutable/resource captures explain the restriction and a possible repair.

## Reopening an unchanged function

Interactive explain automatically keeps the most recent successful review in
`$XDG_CACHE_HOME/panackelty/explain` (or `$HOME/.cache/panackelty/explain`). Reopening
the same function rereads every source dependency and checks the exact explorer,
compiler and VM contents before reusing the review. It does not rely on timestamps.
The statement list, decisions, instructions and source links remain the same.

A first visit, changed source, different function or changed toolchain prepares a
fresh review. Failed and partial reviews are never cached. Missing, malformed or
inaccessible cache data falls back to ordinary preparation. The cache is one
bounded, disposable entry; deleting it only makes the next open prepare again.
Text explain is unchanged.

Set `PANACKELTY_EXPLAIN_CACHE=0` to disable reuse for diagnosis. An absolute
`PANACKELTY_EXPLAIN_CACHE_DIR` overrides the location. The launcher accepts only a
directory owned by the current user with mode 0700, outside source/library roots;
it does not relax existing permissions. Linked cache or source paths cannot be
reused. `PANACKELTY_EXPLAIN_CACHE_TRACE=1` reports hits, misses and writes on stderr.

The format is private to the explorer. It stores presentation data, not executable
code. Source text is reread from the validated dependency list. The standalone
loader resolves imports to exact paths; package manifests, lock files and directory
search are not inputs to this command. A future project-aware explain mode must
extend validation before sharing this cache. Publication and replay both recheck
inputs; this detects changes between those observations, not an atomic snapshot
of a filesystem being edited concurrently.
