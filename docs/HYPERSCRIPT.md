# HyperScript UI v1

For the eight connected Formatting pages, see [workspace HyperScript](FEATURES.md). The commands below describe the original quick HUD file format.

Hyper Studio edits a local HUD using a declarative language. Each `.hui` file can have up to 64 lines and 2,048 bytes. Use one command per line. Start a comment with `#`.

```text
# My HUD
panel on
color #c5a8ff
size 12
label Attempts: {attempts}
label Retries: {resets}
bar attempts 100
on reset
```

| Command | Values |
| --- | --- |
| `label` | Up to four labels with 1–100 printable ASCII characters each. Variables include `{attempts}`, `{resets}` and `{completions}`. |
| `panel` | `on` or `off` |
| `color` | Hex RGB value such as `#c5a8ff` |
| `size` | Integer from 8 to 22 |
| `bar` | `off`, or a statistic (`attempts`, `resets` or `completions`) followed by a goal from 1 to 1,000,000 |
| `on` | `reset` refreshes the HUD on a retry. `manual` keeps the initial values between resets. |

The last value of a repeated setting wins. Design and Logic preserve comments and unrelated directives. Statistics come from game counters and locally observed retries. Scripts have no access to files, system commands, networks or native code.

## Editing and preview

- Open a file from the explorer. The plus button creates a new starter. Closing a tab keeps the file. Confirm deletion by tapping the bin twice. The first file resets to the starter.
- Code saves drafts as you type, including unfinished edits. Use Find and Next to select a match. Undo and redo keep up to 24 changes per file while the menu is open.
- Build HUD checks the active file. On mobile, tap the bug icon to check it. Problems appear in the desktop console or mobile status area. The editor marks a line number when the parser reports a line.
- Run opens a preview. Apply HUD saves a separate snapshot, so your next edit leaves the active HUD alone until you apply again. Disable restores the built-in HUD settings.
- Export writes a numbered `.hui` file to the mod save folder. Files and favourites stay local. The editor uses Roboto Mono under the included SIL Open Font License.
