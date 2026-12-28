# Building Gaugeworks

You need Windows, Visual Studio with C++ (or its Build Tools) and `vise.h` from the VISE SDK.

```
set VISE_SDK=C:\path\to\the\folder\with\vise.h
build.cmd
```

It compiles the plugin, runs all tests side by side (about two minutes) and makes `Gaugeworks.zip`. It stops at the first thing that fails. The tests need no game. `release-only.cmd` compiles the plugin alone.

## Where things are

- `hud.cpp`: settings, what the game sends, and the speedometer. It includes all the others.
- `menu.hpp`: the menu (F6)
- `fonts.hpp`, `curve.hpp`, `pattern.hpp`, `show.hpp`, `icons.hpp`, `gear.hpp`, `climb.hpp`, `backing.hpp`: what is drawn
- `language.hpp`, `chinese.hpp`, `french.hpp`, `spanish.hpp`: other languages. **To translate the mod, read [LANGUAGES.md](LANGUAGES.md).**
- `Gaugeworks.luau`: the script that reads the game and sends it to the plugin
- `game.hpp`, `ui.hpp`, `engine.hpp`, `radio.hpp`: read the game itself. They are for game version 1.0.2.1 and compare its code first, so on another version these parts stay off.
- `test*.hpp`, `test.cpp`: the tests
- `README.md`: the one that goes into the zip

## Not ours

`canvasapi.h` is the client header of CanvasAPI:

MIT License. Copyright (c) 2026 CanvasAPI contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
