## Comments

TODO Comments should be tagged as follows:

- `// TODO @Tag ... `
- `/* TODO @Tag ... */`

| Tag          | Summary        | When to use                                                                                |
|--------------|----------------|--------------------------------------------------------------------------------------------|
| `@Fix`       | It's broken    | Active bugs, leaks, missing checks that cause wrong behavior                               |
| `@Feature`   | It's new       | Unimplemented functionality, placeholders for future capability                            |
| `@Refactor`  | It's messy     | Hacks, dead code, restructuring, naming, tech debt                                         |
| `@Review`    | It's uncertain | Open design/API decisions, fragile assumptions, "should we do X?" questions needing a call |
| `@Perf`      | It's slow      | Known perf cost, avoidable allocation/copy, algorithmic improvement                        |