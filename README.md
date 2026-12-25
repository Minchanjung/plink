# plink

A terminal music player for Linux, written in C. Browse your folders, pick an
MP3 or a whole folder, and play it without leaving the terminal.

- Browse directories and play MP3 files with a TUI built on ncurses
- Play a single track, or queue up an entire folder
- Play/pause, skip to the next track, and shuffle
- Adjust system volume from inside the player
- Decodes audio with libmpg123 and plays it through PulseAudio (or PipeWire's
  PulseAudio support)

## Download and build

### 1. Install the dependencies

You need a C compiler, `make`, `pkg-config`, and the development packages for
ncurses, libmpg123 and PulseAudio.

**Fedora**

```sh
sudo dnf install gcc make pkgconf-pkg-config ncurses-devel mpg123-devel pulseaudio-libs-devel
```

**Debian / Ubuntu**

```sh
sudo apt install build-essential pkg-config libncurses-dev libmpg123-dev libpulse-dev
```

**Arch Linux**

```sh
sudo pacman -S base-devel ncurses mpg123 libpulse
```

### 2. Clone the repository

```sh
git clone https://github.com/Minchanjung/plink.git
cd plink
```

### 3. Build

```sh
make
```

This produces a `musicplayer` binary in the project folder. Run `make clean` to
remove build files.

## Usage

```sh
./musicplayer [directory]
```

If you leave out the directory, the player starts in the current folder.

### Controls

| Key                          | Action                                         |
| ---------------------------- | ---------------------------------------------- |
| `↑` / `k`                    | Move up                                        |
| `↓` / `j`                    | Move down                                      |
| `Enter` / `→`                | Open folder, or play the selected track        |
| `Backspace` / `←`            | Go to the parent folder                        |
| `p`                          | Play the highlighted folder (or current one)   |
| `Space`                      | Play / pause                                   |
| `n`                          | Next track                                     |
| `s`                          | Toggle shuffle                                 |
| `+` / `-`                    | Volume up / down                               |
| `q`                          | Quit                                           |
