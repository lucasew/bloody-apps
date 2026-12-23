# Blood app examples

Native Blood UI apps modelled after lewkit's `examples/app` demos. Each directory is a standalone Blood package using `ui` and `ui.app`.

| App | What it shows |
| --- | --- |
| `basic` | Minimal window with text (`it works!`) |
| `counter` | Increment, decrement, and reset an integer |
| `ticker` | Timer via `ui.Cmds.after` adding one every second |
| `elm` | Two buttons that add and subtract an integer |
| `notepad` | Editable in-memory text buffer with character count |
| `tasks` | Three progress bars advanced on a timer |

## Run an example

```bash
cd examples/app/counter
blood pkg lock
blood check
blood run --release
```

Or package it with the repo CLI from the example directory:

```bash
mise exec -- ../../../dist/bloody-apps build linux   # or macos / windows / android / ios
```

From the repo root you can check all examples at once:

```bash
mise run examples
```
