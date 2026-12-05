# Test images

Used by the command-line tests in `tests/CMakeLists.txt`.

| File | Size | Contents |
|---|---|---|
| `square-32.png` | 32×32 | RGBA. A transparent border of 2 pixels around a square: the top left quarter red (`ff0000`), top right green (`00ff00`), bottom left blue (`0000ff`), bottom right yellow (`ffff00`) with a 2-pixel black (`000000`) band on its right edge. |
| `square-16.png` | 16×16 | The same at 16×16. |

They were written by a short Python script (no libraries but `zlib` and
`struct`), as 8-bit RGBA PNGs. To change them, write new ones with any
editor and update the tests' expected values.
