# Third-party notices

TinyPoly uses the following libraries. Their licenses are reproduced below.

## microui 2.02

- Source: https://github.com/rxi/microui
- Included unmodified in `src/microui/`

```
Copyright (c) 2024 rxi

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to
deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
sell copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
IN THE SOFTWARE.
```

## raylib 5.5

- Source: https://github.com/raysan5/raylib
- Not included in this repository; CMake downloads it (or uses an installed copy) at build time and links it into the executable

```
Copyright (c) 2013-2024 Ramon Santamaria (@raysan5)

This software is provided "as-is", without any express or implied warranty. In no event
will the authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial
applications, and to alter it and redistribute it freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not claim that you
  wrote the original software. If you use this software in a product, an acknowledgment
  in the product documentation would be appreciated but is not required.

  2. Altered source versions must be plainly marked as such, and must not be misrepresented
  as being the original software.

  3. This notice may not be removed or altered from any source distribution.
```

## Fusion Pixel Font (10px, proportional)

- Source: https://github.com/TakWolf/fusion-pixel-font
- License: SIL Open Font License 1.1, full text in [`assets/fonts/OFL.txt`](assets/fonts/OFL.txt)
- Included in `assets/fonts/` in a modified form: converted and split by `tools/make_fonts.py` into one full font (simplified Chinese version) and small Japanese and traditional Chinese overlay fonts. Because "Fusion Pixel" is a Reserved Font Name, the modified files are named "TinyPoly Pixel 10".
- Fusion Pixel Font is itself built from other OFL pixel fonts (such as Ark Pixel Font, Galmuri and Cubic 11); see its README for the full list and their authors.

```
Copyright (c) 2022, TakWolf (https://takwolf.com), with Reserved Font Name 'Fusion Pixel'.

This Font Software is licensed under the SIL Open Font License, Version 1.1.
```
