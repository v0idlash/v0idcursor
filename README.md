<p align="center">
  <img src="assets/icon.svg" width="128" height="128" alt="v0idcursor icon">
</p>

<h1 align="center">v0idcursor</h1>

<p align="center">
A lightweight native Windows tray app that replaces <b>every</b> Windows cursor
state with a custom cursor — static or animated.
</p>

## What it is

v0idcursor changes the cursors Windows uses across the system: normal select,
text, link select, busy, working in background, resize, move, and the rest of
the 17 standard cursor states. You can build a set from your own images, or
import an existing third‑party cursor pack and apply it.

## Features

- **All 17 Windows cursor states** — each one static or animated.
- **Import cursor packs** from a folder or `.inf` file.
- **Build cursors from PNG, JPG, BMP, GIF, or a spritesheet.**
- **Live preview** with an adjustable hotspot.
- **Size and speed control** for animated cursors.
- **Backs up your original cursors once** and always restores them.
- **Auto‑restore on exit**, plus crash recovery if the app was force‑closed.
- **Single instance**, tray menu, and optional run at login.

## Requirements

- **Windows 10 or 11, 64‑bit**
- [TinyCC](https://bellard.org/tcc/) (x86_64) to build from source

## Build

```bat
build.bat
```

The build produces `bin\v0idcursor.exe`.

If TinyCC is not on your `PATH`, point the build at it first:

```bat
set TCC=C:\path\to\tcc.exe
build.bat
```

`build.bat` checks `%TCC%` first, then looks for `tcc.exe` on `PATH`, and prints
setup instructions if it cannot find a compiler.

## Usage

1. Run `bin\v0idcursor.exe`.
2. Pick a cursor state from the list.
3. Assign an image/GIF/spritesheet, or click **Import Pack…**.
4. Adjust **Size** and **FPS** if you want — these only change the preview.
5. Click **Apply Cursors**, check the confirmation, then confirm.
6. Use **Restore Default** to put your original cursors back immediately.

Closing the window restores your original cursors. Minimizing hides the app to
the tray.

## Limitations

- The secure desktop (UAC prompts, lock screen, login screen) always uses the
  system cursor.
- Some fullscreen games draw their own cursor and ignore the Windows one.
- Chrome/Edge middle‑click autoscroll uses cursors built into the browser, so it
  cannot be replaced by a Windows cursor pack.

## License

MIT — see [LICENSE](LICENSE).
