# ndarray_vulkan

Vulkan compute backend for `pkg/ndarray`.

`kernel_spirv(kernel)` lowers a compiled `ndarray.Kernel` to a SPIR-V 1.0
compute shader directly (no GLSL toolchain required). Bindings are storage
buffers of `u32` words: binding 0 is the output, bindings 1..N are the kernel
inputs in order. `U8` values use the low 8 bits of each word.

`eval_bytes(dev, graph, tensor, out)` uploads inputs, dispatches
`ceil(size / 128)` workgroups, and reads the result back. `to_f32`, `to_i32`,
and `to_u8` are convenience wrappers. The CPU evaluator in `pkg/ndarray`
remains the fallback and reference implementation.
