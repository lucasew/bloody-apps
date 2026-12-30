# vulkan

Pure-Blood dynamic Vulkan compute binding with no link-time `libvulkan`. It uses only
Vulkan 1.0 features, negotiates the instance API version (falling back to 1.0 on
Vulkan 1.0-only drivers), and uses target-sized `size_t`/pointer layouts for 32-bit targets.
Loads `libvulkan.so.1`/`libvulkan.so`/`vulkan-1.dll`/`libvulkan.1.dylib` at
runtime with Linux/NixOS search fallbacks and exposes:

- `open` / `close` device lifecycle
- `buffer_new`, `buffer_write`, `buffer_read`, `buffer_free`
- `shader_new` (SPIR-V words + binding count + push size), `shader_free`
- `run(dev, shader, buffers, push, gx, gy, gz)`

Used by compute backends such as `ndarray_vulkan`.
