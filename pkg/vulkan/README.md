# vulkan

Pure-Blood dynamic Vulkan 1.1 compute binding (no link-time `libvulkan`).
Loads `libvulkan.so.1`/`libvulkan.so`/`vulkan-1.dll`/`libvulkan.1.dylib` at
runtime with Linux/NixOS search fallbacks and exposes:

- `open` / `close` device lifecycle
- `buffer_new`, `buffer_write`, `buffer_read`, `buffer_free`
- `shader_new` (SPIR-V words + binding count + push size), `shader_free`
- `run(dev, shader, buffers, push, gx, gy, gz)`

Used by compute backends such as `ndarray_vulkan`.
