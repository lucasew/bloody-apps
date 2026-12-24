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
| `lines` | Three task rows rewrite in place until each prints `done` |
| `loop` | One progress bar advancing five timed steps |
| `many` | Maps 256 CPU-pool items and shows a live completion grid |
| `map` | Runs one task per file path under one overall progress bar |
| `nested` | Child tasks inside an isolated error boundary |
| `plain` | Dependency chain `fetch -> process -> write` |
| `rsync` | Simulated file transfers with percent and MB/s rows |
| `tree` | Nested release task tree (`fetch`, `compile`, `package`) |
| `scroll` | Looping rounded translucent bars; Space pauses |
| `triangle` | Rotating RGB Gouraud triangle; +/− step the spin rate |
| `fractal` | Animated Julia set rendered on the CPU and uploaded as an image |
| `perlin` | Animated fBm Perlin noise rendered on the CPU and uploaded as an image |
| `dvd` | Bouncing DVD logo with wall-hit color changes |
| `duck` | Low-poly rotating mallard over a credits card |
| `welcome` | Start screen with recent-folder picks |
| `tray` | Status menu with Ping, nested About, and Quit |
| `filedialog` | File/folder picker flow and saved note preview |
| `webview` | Embedded page with a working counter island |
| `spa` | Client-side routes and local state without reloads |
| `site` | Two-page static site (`index` → `about`) |
| `astro` | Static shell with a hydrating client island |
| `zip` | Extracts a bundled `site.zip` into two pages |
| `host` | Host-driver dashboard with brightness and clipboard actions |
| `drivers` | Driver doctor list and per-driver operations |
| `inbox` | Simulated URL/file open events and inbox history |
| `gemini` | Small gemtext browser over built-in capsules |
| `sound` | Sink selection, playback progress, waveform, and mix output |
| `music` | Album shelf, album view, and now-playing screen |

## Run an example

```bash
cd examples/app/counter
blood check
blood run --release
```

All examples share one Blood workspace under `examples/` (`examples/workspace.blood` and
`examples/package.lock`) plus the reusable `examples_shared` runner package. Refresh the
workspace lock from `examples/` with `blood pkg lock` after dependency changes.

Or package it with the repo CLI from the example directory:

```bash
mise exec -- ../../../dist/bloody-apps build   # current host target
```

On Linux the generated AppImage opens an X11 window through the pure-Blood X11/Cairo host, so
it runs on X11 desktops and under Sway/Wayland via Xwayland (`DISPLAY`/`XAUTHORITY` from the
session).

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
