# editor

Native Blood multi-line text editor example. The document is one UTF-8 buffer
with embedded `\n` separators and a byte caret, rendered line by line with a
gutter, active-line highlight, caret marker, and live line/word/character
counts.

A focused 1pt `pkg/ui` field supplies platform IME text and key bindings, while
the buffer model owns all edits: typing inserts at the caret, `Enter` splits
the line at the caret, `Backspace` deletes the previous scalar, `Left`/`Right`
move the caret (with working `Up`/`Down`/`Home`/`End` bindings for hardware
keyboards), and tapping a rendered line moves the caret there. `Clear` resets
the buffer.

On Android, the soft keyboard's Enter key inserts a newline through the same
`Enter` path, and the root layout adapts to the usable area above system bars
and the keyboard without letterboxing.
