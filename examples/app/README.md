# Blood app examples

Native Blood UI apps modelled after lewkit's `examples/app` demos. Each directory is a standalone Blood package using `ui` and `ui.app`.

| App | What it shows |
| --- | --- |
| `basic` | Minimal window with text (`it works!`) |
| `counter` | Increment, decrement, and reset an integer |
| `ticker` | Timer via `ui.Cmds.after` adding one every second |
| `elm` | Two buttons that add and subtract an integer |
| `notepad` | Editable in-memory text buffer with character count |
| `editor` | Multi-line UTF-8 buffer editor with caret, line gutter, tap-to-place caret, and live stats |
| `chess` | 2D chess board against a deterministic CPU with legal-move highlighting |
| `tasks` | Three progress bars advanced on a timer |
| `compute` | Vulkan compute shader output uploaded as a live `pkg/ui` image |
| `deadzone` | Hue-cycling box filling only the alive box over a black window |

## Run an example

```bash
cd examples/app/counter
blood pkg lock
blood check
blood run --release
```

Or package it with the repo CLI from the example directory:

```bash
mise exec -- ../../../dist/bloody-apps build   # current host target
```

From the repo root you can check all examples at once:

```bash
mise run examples
```

Cross-building macOS from any host is done by the CLI itself using the Zig toolchain pinned by mise:

```bash
mise exec -- ./dist/bloody-apps build --dir examples/app/basic macos
```

## Targets

Targets use eletrocromo notation `<os>-<arch>-<medium>` and default to the current
host target when omitted. Examples:

```bash
mise exec -- ../../../dist/bloody-apps build
mise exec -- ../../../dist/bloody-apps build linux-amd64-appimage
mise exec -- ../../../dist/bloody-apps build darwin-arm64-app
mise exec -- ../../../dist/bloody-apps build windows-amd64-exe
mise exec -- ../../../dist/bloody-apps build android-arm64-apk
mise exec -- ../../../dist/bloody-apps build ios-arm64-ipa
```

`run` builds and launches the app on the matching target: foreground on Linux and
Windows, `adb install -r` plus `am start` on Android, `open` for macOS `.app`, and
`xcrun simctl` for the iOS simulator `.app` (`ios-arm64-app`). Extra program
arguments go after `--`:

```bash
mise exec -- ../../../dist/bloody-apps run linux-amd64-appimage -- --demo
```
