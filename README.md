# bloody-apps

Write native apps in Blood and package them for Linux, macOS, Windows, iOS, and Android.

`new` creates a real Blood UI project using Blood's own `pkg/ui` and `ui.app` APIs.
`build` compiles it with `blood build` and wraps the result in the target artifact:

| Target | Output | Notes |
| --- | --- | --- |
| `linux` | `dist/<product>_linux_<arch>.AppImage` | Blood binary + FreeDesktop `.desktop`, PNG icon, and `.lewkit-app` trailer |
| `macos` | `dist/<product>.app` | `Contents/Info.plist`, `Contents/MacOS/<product>`, optional `.icns`; ad-hoc `codesign` on macOS |
| `windows` | `dist/<product>_windows_<arch>.exe` | Built with Blood on Windows, or pass `--binary` |
| `ios` | `dist/<product>_ios_<arch>.ipa` | Packs an existing `.app` with `--app` into `Payload/<product>.app`; without `--app` builds a Blood static library + XcodeGen host on macOS |
| `android` | `dist/<product>_android_<arch>.apk` | Packages a Blood/native `.so` with `--lib` using `aapt2`, `zip`, and `zipalign`; without `--lib` builds an `android-arm64` Blood cdylib |

## Requirements

The repo pins its toolchain in `mise.toml`:

```bash
mise install
```

Tools: `github:anomalyco/blood@0.0.19` and `conda:clang@23.1.7`.

Extra host tools are detected when needed:

- **Android APK**: Android SDK `build-tools` (`aapt2`, `zipalign`) and a platform `android.jar`, found through `ANDROID_HOME` / `ANDROID_SDK_ROOT` or mise's Android SDK install. The `zip` command must be on `PATH`. Cross-compiling the Blood cdylib needs an Android NDK (`ANDROID_NDK_HOME`).
- **iOS IPA**: packing an existing `.app` needs nothing extra; building from source needs macOS with Xcode, `xcodegen`, and the Blood iOS SDK (`BLOOD_IOS_SDK`).
- **macOS `.app`**: packing an existing binary works anywhere with `--binary`; building from source needs macOS with Blood and the Metal/Cocoa tools.

## Quick start

```bash
mise run build

./dist/bloody-apps new demo --id br.tec.lew.demo --name "Demo"
cd demo
cp ../mise.toml .        # use the same pinned Blood/Clang toolchain
mise exec -- blood pkg lock
mise exec -- blood check
mise exec -- blood run --release
```

Packaging from the app directory:

```bash
../dist/bloody-apps build linux
../dist/bloody-apps build macos
../dist/bloody-apps build windows
../dist/bloody-apps build android --out ../dist/Demo.apk
../dist/bloody-apps build ios --out ../dist/Demo.ipa    # or --app path/to/Demo.app
```

Use `--binary PATH` to package a prebuilt binary/library instead of invoking `blood build`
(useful for CI or for testing the packaging step alone). Other commands:

```bash
bloody-apps show --dir ./demo       # resolved eletrocromo.json as JSON
bloody-apps desktop --dir ./demo    # FreeDesktop entry
bloody-apps create mac|ios|android --dir ./demo --out ./host-dir --force
```

`create` scaffolds host metadata:

- `mac`: `Contents/Info.plist` + `Contents/MacOS`/`Resources` directories
- `ios`: `Info.plist`, XcodeGen `project.yml` linking `libBloodApp.a`, and README
- `android`: `AndroidManifest.xml` for a code-less `android.app.NativeActivity` plus README

## Generated app

`new PATH` writes:

| File | Role |
| --- | --- |
| `package.blood` | Blood manifest with `ui` and `ui.app` deps and `allow_ffi` callbacks |
| `main.blood` | Native UI state, `draw`, `on`, and `ui.app.run` entry |
| `eletrocromo.json` | App identity (`package_id`, `app_name`, `version_name`, `version_code`, `go_main`) |
| `README.md`, `.gitignore` | Development and packaging instructions |

The generated app uses `standalone` Blood UI APIs and checks with `blood check` after
`blood pkg lock`; no Go, Java, or Swift app code is generated.

## Scope and caveats

- Desktop targets produce self-contained artifacts from Blood binaries today.
- Blood 0.0.19 is pre-alpha. `pkg/ui/android` and `pkg/ui/ios` currently ship the
  surface drivers and host adapters, but the public mobile app entry glue is still
  evolving. `build android` and `build ios` fully package an existing Blood/native
  library or `.app`; building the mobile runtime from a desktop-only Blood project
  may need the matching Blood host adapter exports for your app.
- Windows `.exe` packaging copies the Blood binary; icon/version resource stamping
  is not implemented yet.

## Development

```bash
mise run check
mise run test   # blood test --release
mise run lint
mise run ci
```

Use `--release` for native tests with this toolchain: Blood 0.0.19 built in
debug mode links its thread-local allocator counter against the precompiled
std archive with conda's GNU ld and hits a TLS definition mismatch. Release
mode links cleanly.

## Examples

Six native Blood UI examples live under `examples/app`: `basic`, `counter`, `ticker`, `elm`, `notepad`, and `tasks`. They mirror the spirit of lewkit's `examples/app` demos using `pkg/ui`. Run `mise run examples` to lock and check them all, or see `examples/app/README.md` for running and packaging one.

## Source map

| File | Role |
| --- | --- |
| `src/config.blood` | `eletrocromo.json` parsing, merging, defaults, capabilities validation, git version stamp |
| `src/capabilities.blood` | Android intent filters, Apple plist fragments, UTI mapping, wake scheme |
| `src/spec.blood` | Specification loading, entry parsing, overlay resolution |
| `src/template.blood` | Go-style template subset and render data for generated files |
| `src/templates_data.blood` | Embedded `templates/app` files for `new` |
| `src/scaffold.blood` | `new_app` and mac/ios/android host metadata scaffolds, Info.plist and manifest writers |
| `src/build.blood` | Blood compilation, Linux trailer, macOS bundle, IPA and APK packagers |
| `src/zip.blood` | Stored ZIP writer used for IPA bundles |
| `src/trailer.blood` | Linux AppImage trailer writer |
| `src/desktop.blood` | FreeDesktop entry generation |
| `src/naming.blood` | Product, package, path, and artifact naming |
| `src/main.blood` | CLI: `new`, `build`, `show`, `desktop`, `create`, `version`, `help` |
| `src/*_tests.blood` | Unit tests for config, capabilities, scaffolding, packaging, templates, desktop, trailer |
