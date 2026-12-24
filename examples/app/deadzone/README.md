# Dead Zone

Port of lewkit's `examples/app/deadzone`: a black window with one box filling the alive (usable) area, its color cycling around the hue wheel at 30 FPS.

On Android the host clips the usable viewport using real `WindowInsets` (system bars, cutout, and IME); the area outside that rect stays black. The color box fills only the usable content box. Press `Escape` or close the window to quit.

## Run

```bash
mise exec -E build -- blood pkg lock
mise exec -E build -- blood check
mise exec -- ../../../dist/bloody-apps build android-arm64-apk
```
