# chess

Native Blood 3D chess example ported from lewkit's `examples/app/chess` rules
and deterministic CPU heuristic. The board, slab, and low-poly piece meshes are
projected in Blood with a perspective camera and drawn through `pkg/ui`
triangles; taps are ray-picked against the board plane.

Tap a white piece to select it (it lifts slightly) and highlight legal
destinations green. Tap a highlighted square to move; the CPU answers as Black.
Capturing a king ends the game and `Reset` starts a new one. As in lewkit's
example, castling, en passant, and promotion are not implemented.
