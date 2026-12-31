# cadence

```text
\           .          \         /|\         /          .           /
 `-.   \   /|    /     _\ /   \ / | \ /   \ /_     \    |\   /   .-'
   _\___X / |\  /  \__/  X     X__|__X     X  \__/  \  /| \ X___/_
.-' /XXX/  /X\     \XXXXx.  \XXXXXXX/  X\    X   /XXXx.  \XXXXXXX/ `-.
   /X/`X  /X^X\     XX `XX\  XX  `X    XX\   X  /X/ `X   XX  `X
--<XX    /X/ \X\   -XX--<XX -XX-X<    -XX-X\ X <XX     --XX-X<
   \X\,X XXXXXXx    XX ,XX/  XX  ,X    XX  \XX  \X\ ,X   XX  ,X
`-._\XXX/XX   XX\  /XXXXx'  /XXXXXXX\  X    \X   \XXX/  /XXXXXXX\_.-'
    /`-X/ |   |  \/ /  \   /   X  |  \  \   | \  /X-'       /  \
  -'  / `-+---'--/X/----`-.__ /|\ | __.-'----\X\--`---+---'    `-
     /    |     /             `X-X-X'          \      |     \
                               \ | /
                                \|/
                                 V
```

A small terminal music player written in C. Play local audio files, build playlists, and watch the ASCII visualizer react to your music.

[Quick start](#quick-start) · [Playlists](#playlists) · [Keybindings](#keybindings) · [Credits](#third-party-credits) · [License](LICENSE)

## Quick start

You'll need Python 3, GNU Make, and a C compiler such as GCC or Clang. The audio and file dialog libraries are included in [`third_party/`](third_party/).

From the repository root:

```sh
cd src
python3 premake.py
make
./bin/cadence
```

To install the player, run `make install` from `src/`.

### Play your first track

1. Press <kbd>p</kbd> to open the player.
2. Press <kbd>/</kbd>, type `new`, and press <kbd>Enter</kbd>. Choose `playlist` and give it a name.
3. Answer `yes` to **Add tracks?** and choose `folder` or `files`. Select a folder or individual audio files in the file picker.
4. Highlight a track and press <kbd>Enter</kbd> to play it.

You can browse other playlists while the music plays. Press <kbd>z</kbd> to jump back to the current track without restarting it.

## Playlists

cadence saves playlists as `.m3u8` files in `~/.local/share/cadence/playlists/`.

Press <kbd>/</kbd> in the player to open the command prompt. Press <kbd>Enter</kbd> after each choice below, or <kbd>Ctrl</kbd>+<kbd>g</kbd> to cancel the prompt.

| Command sequence | Action |
| :--- | :--- |
| `new` → `playlist` | Create a playlist. Choose `no` when asked about tracks to start with an empty list. |
| `edit` → `playlist` → `rename` | Rename the selected playlist and its file. |
| `edit` → `playlist` → `add` | Append individual files or a folder of tracks. |
| `edit` → `playlist` → `remove` | Remove the highlighted track from the playlist. |
| `remove` → `playlist` | Delete the selected playlist file after you type `yes`. |

Removing a track or deleting a playlist **never deletes the audio files**.

## Keybindings

### Main menu

| Key | Action |
| :--- | :--- |
| `p` | Open playlists |
| `/` | Open the command prompt |
| `Space` | Pause or resume playback |
| `q` | Quit cadence |

### Player navigation

| Action | Arrow keys | Vim | Emacs |
| :--- | :---: | :---: | :---: |
| Move up | `↑` | `k` | `Ctrl+p` |
| Move down | `↓` | `j` | `Ctrl+n` |
| Focus playlists | `←` | `h` | `Ctrl+b` |
| Open the selected playlist | `→` | `l` | `Ctrl+f` |

| Key | Action |
| :--- | :--- |
| `Enter` or `Ctrl+j` | Open the selected playlist or play the highlighted track |
| `g` / `G` | Jump to the first / last track |
| `z` | Focus the currently playing playlist and track |
| `/` | Open the command prompt |
| `q` | Return to the main menu without stopping playback |

### Playback

| Key | Action |
| :--- | :--- |
| `Space` | Pause or resume |
| `,` / `<` / `Shift+↓` | Restart the track, or go back in history if you're in the first 3 seconds |
| `.` / `>` / `Shift+↑` | Skip to the next track, even in loop mode |
| `Shift+←` or `Alt+b` | Seek back 5 seconds |
| `Shift+→` or `Alt+f` | Seek forward 5 seconds |
| `-` | Lower the volume |
| `+` or `=` | Raise the volume |
| `a` | Cycle through playback modes |

The info pane shows the current mode. **In order** wraps from the last track to the first. **Shuffle** plays each entry once per round. **Loop** repeats the current track.

## Third-party credits

Thanks to David Reid and Guillaume Vareille for the libraries behind cadence.

| Library | Author | Used for | License |
| :--- | :--- | :--- | :--- |
| [miniaudio](https://miniaud.io) | David Reid | Audio decoding and playback | [Public domain (The Unlicense)](https://unlicense.org/) or [MIT No Attribution (MIT-0)](https://spdx.org/licenses/MIT-0.html) |
| [tinyfiledialogs](https://tinyfiledialogs.sourceforge.net/) | Guillaume Vareille | File and folder selection | [zlib](https://www.zlib.net/zlib_license.html) |

## License

Copyright (c) 2026 malloc-nbytes. cadence is released under the [MIT License](LICENSE). The bundled libraries retain their own licenses listed above.
