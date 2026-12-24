# ndarray

Pure-Blood lazy n-dimensional tensor engine ported from lewkit `x/ndarray`.

- `Shape`: row-major dimensions, `-1` reshape inference, broadcast rules, strides.
- `DType`: `F32`, `I32`, `U8`.
- `Graph` / `Tensor`: arena-backed lazy expression graph with scalar input nodes,
  constants, `Coord`, and the 21 ALU ops (`add`, `mul`, `div`, `idiv`, `mod`,
  `max`, `min`-via-`where`, `exp2`, `log2`, `sin`, `sqrt`, `recip`, `neg`,
  `cast`, comparisons, bit ops, `where`, `multiply_accumulate`).
- `compile`: flattens the reachable graph into a typed `Kernel` schedule with
  broadcast-aware load maps and register instructions.
- CPU evaluator: `eval_bytes`, `eval_f32`, `eval_i32`, `eval_u8`, and
  `to_bytes` / `to_f32` / `to_i32` / `to_u8`.
- Shapes broadcast with standard right-aligned rules (scalar constants broadcast
  against any tensor shape).

Backends consume the same compiled `Kernel`; GPU evaluators (Vulkan and later
others) can lower its instruction schedule to SPIR-V without changing graph code.
