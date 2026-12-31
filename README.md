# cadence

A small TUI music player.

    MIT License

    Copyright (c) 2026 malloc-nbytes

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

## Dependencies

1. `python3` for prebuilding
2. A standard C compiler.

## Building

1. Run the `premake.py` script to build the `config.mk` file.

        cd src
        python3 premake.py

2. Use the `Makefile`

        make

3. To install, run

        make install


## Keybinds

### Main Menu

| Bind  | Description  |
|:-----:|:------------:|
|   q   |     Quit     |
|   /   |   Command    |
|   p   |  Playlists   |
| space | Play / Pause |

### Player

#### Agnostic

|    Bind     |         Description          |
|:-----------:|:----------------------------:|
|      q      |             Quit             |
|      /      |           Command            |
|    space    |          Play/Pause          |
|    Enter    |  Open Playlist / Play Track  |
|    Left     |          Pane Left           |
|    Right    |          Pane Right          |
|     Up      |         Selection Up         |
|    Down     |        Selection Down        |
| Shift Left  |        Seek Backwards        |
| Shift Right |        Seek Forwards         |
|  Shift Up   |          Next Track          |
| Shift Down  |        Previous Track        |
|     \-      |         Volume Down          |
|   + or =    |          Volume Up           |
|   , or <    |        Previous Track        |
|   . or >    |          Next Track          |
|      a      |    Change Next Track Mode    |
|      g      |  Jump to Top of Track List   |
|      G      | Jump to Bottom of Track List |
|      z      |  Jump to Currently Playing   |

#### Emacs

| Bind |        Description         |
|:----:|:--------------------------:|
| C-n  |       Selection Down       |
| C-p  |        Selection Up        |
| C-f  |         Pane Right         |
| C-b  |         Pane Left          |
| M-f  |       Seek Forwards        |
| M-b  |       Seek Backwards       |
| C-j  | Open Playlist / Play Track |

#### Vim

| Bind |  Description   |
|:----:|:--------------:|
|  h   |   Pane Left    |
|  l   |   Pane Right   |
|  k   |  Selection Up  |
|  j   | Selection Down |

## Third-party credits

Thank you to David Reid and Guillaume Vareille for the libraries that make cadence possible.

| Library                                                     | Author             | Used for                    | License                                                                                                                       |
|:------------------------------------------------------------|:-------------------|:----------------------------|:------------------------------------------------------------------------------------------------------------------------------|
| [miniaudio](https://miniaud.io)                             | David Reid         | Audio decoding and playback | [Public domain (The Unlicense)](https://unlicense.org/) or [MIT No Attribution (MIT-0)](https://spdx.org/licenses/MIT-0.html) |
| [tinyfiledialogs](https://tinyfiledialogs.sourceforge.net/) | Guillaume Vareille | File and folder selection   | [zlib](https://www.zlib.net/zlib_license.html)                                                                 |

The libraries in [`third_party/`](third_party/) retain their own licenses, separate from cadence’s MIT license.
