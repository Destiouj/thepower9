# The Power 9

**The Powder Toy v83.0** (legacy C99 engine) ported natively to PowerPC **Mac OS 9.1–9.2.2**.

- **Zero SDL dependency**: custom native Mac OS 9 QuickDraw `GWorld` + `CopyBits` renderer (direct zero-copy 32-bit `xRGB8888` blit and automatic 16-bit `RGB555` conversion) and `WaitNextEvent` input loop.
- **100% single-threaded & offline-ready**: synchronous Newtonian gravity (no POSIX threads required), bundled `bzip2 1.0.8` for local saves/stamps, and offline HTTP stubs.
- **1-button Mac OS 9 mouse controls**:
  - **Click**: Draw primary element
  - **Cmd + Click**: Secondary element / erase (right-click)
  - **Option + Click**: Sample element / eyedropper (middle-click)
  - **`[` / `]`** or **`+` / `-`**: Brush size
  - **`Space`**: Pause / resume simulation
  - **`Cmd + Q`**: Quit

## Requirements on Mac OS 9
- PowerPC Macintosh (G3/G4 recommended) running Mac OS 9.1–9.2.2
- 16–32 MB free RAM partition

## Building
- Host smoke test: `./build.sh host`
- Mac OS 9 PowerPC application (requires Retro68): `./build.sh ppc`

## License
GPLv3 — based on [The Powder Toy](https://github.com/The-Powder-Toy/The-Powder-Toy) (`legacy` v83.0 branch).
