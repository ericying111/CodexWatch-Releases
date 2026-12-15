# Qt 6.10.3 sources for Codex Watch Desktop

The Windows build uses PySide6 Essentials 6.10.3 and Shiboken6 6.10.3.
These are the original Qt source archives for the libraries and plugins included
in the application. Use the files in this bundle or download them directly from Qt.

- [qtbase](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qtbase-everywhere-src-6.10.3.tar.xz) — Qt Core, GUI, Network, Widgets and platform plugins. [Qt file details](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qtbase-everywhere-src-6.10.3.tar.xz.mirrorlist)  
  SHA-256 `383dc907816338f0cba72088a524c07458dfc69ce684ca9132fcc4fe91c24b0b`
- [qtsvg](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qtsvg-everywhere-src-6.10.3.tar.xz) — SVG library, icon engine and image plugin. [Qt file details](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qtsvg-everywhere-src-6.10.3.tar.xz.mirrorlist)  
  SHA-256 `b3223fe005f6a4c7f21f34e4ee6ce0094737cff9503ba15bbb171ac18794f76d`
- [qtimageformats](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qtimageformats-everywhere-src-6.10.3.tar.xz) — Additional image plugins including ICNS, TGA, TIFF, WBMP and WebP. [Qt file details](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qtimageformats-everywhere-src-6.10.3.tar.xz.mirrorlist)  
  SHA-256 `84605dd91037482b5b7c7ecc5c27aee8acc1cd7f1fe77bc564777ddf365d7d28`
- [qttranslations](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qttranslations-everywhere-src-6.10.3.tar.xz) — Qt translation catalogs. [Qt file details](https://download.qt.io/archive/qt/6.10/6.10.3/submodules/qttranslations-everywhere-src-6.10.3.tar.xz.mirrorlist)  
  SHA-256 `52689984b114d4d34516d5d7bfb0c75857b1c3ff529921042144f09ab2de3a83`
- [pyside-setup](https://download.qt.io/official_releases/QtForPython/pyside6/PySide6-6.10.3-src/pyside-setup-everywhere-src-6.10.3.tar.xz) — Qt for Python, including PySide6 and Shiboken6. [Qt file details](https://download.qt.io/official_releases/QtForPython/pyside6/PySide6-6.10.3-src/pyside-setup-everywhere-src-6.10.3.tar.xz.mirrorlist)  
  SHA-256 `2c7462fe0cecb5b8ac0a3d92014b8d0b88bd4d9f8646709dab5286d9416f45bc`

## Verification and licenses

Compare each download with the SHA-256 above or the accompanying `SHA256SUMS`.
For example, run this in PowerShell from the download directory.

```powershell
Get-FileHash -Algorithm SHA256 -Path *.tar.xz
tar -xf qtbase-everywhere-src-6.10.3.tar.xz
```

Open `LICENSES/` at the root of each unpacked archive. Qt Base and
Qt for Python include `LGPL-3.0-only.txt` and `GPL-3.0-only.txt`.
See each component's source headers and `qt_attribution.json` files for
component-specific terms and third-party notices.

## Software rendering on Windows

The bundled `opengl32sw.dll` identifies [Mesa 11.2.2](https://archive.mesa3d.org/older-versions/11.x/11.2.2/mesa-11.2.2.tar.xz)
and [LLVM 3.6.2](https://releases.llvm.org/3.6.2/llvm-3.6.2.src.tar.xz).
These two source links refer to separate upstream archives.
See [Qt's Mesa llvmpipe notices](https://doc.qt.io/qt-6.10/qt-attribution-llvmpipe.html).
