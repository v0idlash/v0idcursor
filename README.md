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

## Pack format

Packs live in a `packs\` folder beside `bin\v0idcursor.exe`. A pack is one
subfolder containing a `pack.ini` and its cursor files:

```
bin\v0idcursor.exe
packs\
  my-cursors\
    pack.ini
    assets\
      01_Arrow.cur
      02_Help.cur
      03_AppStarting.ani
      ...
```

The subfolder name is only a slug (lowercase, non‑alphanumeric characters
collapsed to a single `-`); the app identifies packs by the `pack.ini` inside
them. `pack.ini` must be **UTF‑16 LE with BOM**.

`[pack]` holds the display name. Every cursor role is its own section, and the
section name must be exactly one of these (case‑insensitive):

| Section | Windows cursor |
|---|---|
| `Arrow` | Normal Select |
| `Help` | Help Select |
| `AppStarting` | Working in Background |
| `Wait` | Busy |
| `Crosshair` | Precision Select |
| `IBeam` | Text Select |
| `NWPen` | Handwriting |
| `No` | Unavailable |
| `SizeNS` | Vertical Resize |
| `SizeWE` | Horizontal Resize |
| `SizeNWSE` | Diagonal Resize 1 |
| `SizeNESW` | Diagonal Resize 2 |
| `SizeAll` | Move |
| `UpArrow` | Alternate Select |
| `Hand` | Link Select |
| `Pin` | Location Select |
| `Person` | Person Select |

Each role section looks like this:

```ini
[pack]
name=My Cursors

[Arrow]
file=assets/01_Arrow.cur
source=assets/arrow.png
sheet=0
hotspot_x=2
hotspot_y=2
hotspot_size=32
```

- `file` — **required**; path to a `.cur` or `.ani`, relative to the pack folder
  (absolute paths also work). A role whose file is missing or unreadable is
  skipped.
- `source` — optional original `.png`, `.gif`, `.jpg`, `.jpeg`, or `.bmp` used to
  regenerate that cursor.
- `sheet` — `1` when `source` is a horizontal spritesheet that should be split
  into square frames.
- `hotspot_x`, `hotspot_y`, `hotspot_size` — hotspot in pixels; defaults are
  `0`, `0`, and `32`.

Recognized file types: `.cur` (static) and `.ani` (animated) for the cursor
itself; `.png`, `.gif`, `.jpg`, `.jpeg`, `.bmp` for source images. Anything else
is ignored.

### Importing an existing pack

- **Folder:** the app looks for a `.inf` first. If there is none, it matches
  `*.cur` / `*.ani` by base name against the section keys, plus common hints
  such as `normal`, `help`, `busy`, `working`, `text`, `link`, `move`,
  `vertical`, `horizontal`, `diagonal`, `person`.
- **`.inf` file:** reads `[Strings]` and the standard Windows cursor scheme list
  from `[Scheme.Reg]` (the `Control Panel\Cursors\Schemes` value), in role
  order.

Imported files are copied to `packs\<slug>\assets\NN_Role.ext` (for example
`01_Arrow.cur`) and `pack.ini` is written for you.

## Limitations

- The secure desktop (UAC prompts, lock screen, login screen) always uses the
  system cursor.
- Some fullscreen games draw their own cursor and ignore the Windows one.
- Chrome/Edge middle‑click autoscroll uses cursors built into the browser, so it
  cannot be replaced by a Windows cursor pack.

## License

MIT — see [LICENSE](LICENSE).
