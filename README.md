# neotunes

neotunes is a TUI for playing music. It was inspired by Jeremy Stevens' terminal-music-player.

## Installation

neotunes has been tested on Arch Linux and Artix Linux. In theory it should work on any Unix-like operating system with ffplay and ncurses installed (though automatic library refreshes are currently linux only, as they use the linux-only inotify).

To install neotunes is very simple.

First, install the ncurses library.

Then, install ffplay.

Set `XDG_MUSIC_DIR` as an environment variable. That is where neotunes will look for mp3 files (it looks non-recursively, and files must have the ".mp3" extension).

Next, run these commands:

```console
git clone git@github.com:AI3X123/neotunes.git

cd neotunes

touch src/bluetooth.h # This can be empty; it's fine. You can also place your Bluetooth device's MAC address here if you would like to be able to connect to it from within neotunes. You need to write C that defines BLUETOOTH_MAC_ADDRESS as your MAC address.

make
```

Congratulations! You now have a binary. I recommend moving it to `~/.local/bin`.

## Modes and Keybinds

neotunes is designed to be comfortable for vim users.

### Normal Mode


| Key | Action |
| --- | --- |
| `j, k, g, G` | Move up and down the library in standard vim fashion |
| `q` | Exit neotunes |
| `p, enter` | Add the currently selected song to the end of the queue |
| `n` | Add the currently selected song next in the queue |
| `d` | Delete the currently playing song from the queue |
| `s` | Skip the currently playing song |
| `b` | Play the previous song |
| `/` | Enter search mode |
| `t` | Uses bluetoothctl to connect to a device; currently not well supported. This requires bluetooth.h to be properly written, as described in the comment in the above commands |
| `h, l` | These keys are part of the poorly made currently-existing queue manipulation feature set; they change what neotunes thinks is currently playing in order to allow for deleting or adding songs at arbitrary locations in the queue. If the "currently playing" song is not moved back to the song that's actually currently playing by the time that the currently playing song is finished, then neotunes will start playing the song after the "currently playing" song, which could be undesirable. I intend to make the queue manipulation features work differently in a future version. |
| `x` | Close neotunes, but let the currently playing song finish playing in the background |


### Search Mode

Search mode can be entered from normal mode with '/'.

| Key | Action |
| --- | --- |
| `escape` | Leave search mode (this, by design, doesn't move the selector back to where it was before entering search mode) |
| `enter` | Add the currently selected song to the end of the queue and leave search mode |
| `=` | Every song containing the search string as a substring (case-insensitive) is added to the queue, in the order that they appear in the library. Search mode is exited. I quite enjoy employing "/weezer=" |
| `Backspace` | Pops a character from the query string |
| Every other key | Adds to the search query |


## License

This project is licensed under the GNU General Public License v3.0.
