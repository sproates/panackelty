# Panackelty documentation

Start here if you're learning Panackelty or looking for a specific feature.
The current release is [alpha.16](https://github.com/sproates/panackelty/releases/tag/v0.1.0-alpha.16).

## Write your first program

1. [Install Panackelty](guides/INSTALLATION.md).
2. Follow the [language tour](guides/LANGUAGE_TOUR.md).
3. Run an [example](../examples/README.md), or build an [HTTP service](guides/HTTP_PLAYBOOK.md).

## Find what you need

| I want to… | Read |
| --- | --- |
| Use the standard library | [Standard-library reference](reference/STANDARD_LIBRARY.md) and [API recipes](guides/API_RECIPES.md) |
| Use anonymous functions, closures or shared state | [Callables and State](guides/CALLABLES_AND_STATE.md) |
| Work with async I/O and resources | [Async guides](guides/README.md#async-programs) |
| Extract data from saved HTML | [HTML extraction guide](guides/HTML_EXTRACTION.md) and [reference](reference/html.md) |
| Crawl pages and export records | [Crawler guide](guides/CRAWLING.md) and [reference](reference/crawl.md) |
| Understand a compiler decision | [Compiler explanations](guides/COMPILER_EXPLANATIONS.md) |
| Define and validate domain types | [Validated domain types](guides/VALIDATED_DOMAIN_TYPES.md) |
| Compile, run or check a project | [Toolchain guide](guides/TOOLCHAIN.md) and [incremental compilation](guides/INCREMENTAL_COMPILATION.md) |
| Check exact language rules | [Language specification](reference/SPEC.md) |
| Contribute to Panackelty | [Contribution guide](../CONTRIBUTING.md) and [development guide](internals/DEVELOPMENT.md) |

## Project records

[Next release status](https://github.com/sproates/panackelty/blob/next/docs/NEXT_RELEASE_STATUS.md) gives the current delivery position.
The [roadmap](../ROADMAP.md) records planned work.

[Internals](internals/README.md), [design records](design/README.md) and
[release procedures](releases/README.md) are for contributors working on the
implementation. Completed plans, experiments and acceptance evidence live in the
[archive](history/README.md). You don't need to read those to use the language.

When adding documentation, put user instructions in guides, exact contracts in
reference, and implementation detail in internals or design. Move completed plans
and trial logs into an indexed archive collection, updating incoming links.
Keep `NEXT_RELEASE_STATUS.md` at its stable path for current status.
