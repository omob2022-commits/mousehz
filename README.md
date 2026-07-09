# mousehz

A tiny command-line tool that measures the real polling rate (Hz) of your
mouse or trackpad on Linux, straight from evdev — no browser, no display
refresh-rate cap, no dependencies beyond glibc.

## Why

Most "polling rate checkers" either run in a browser (capped by your
monitor's refresh rate) or require Windows. `mousehz` reads `/dev/input`
directly, so it reports the actual rate your kernel is receiving motion
events at.

## Install (Arch Linux)

Via the AUR, once published:

```bash
yay -S mousehz
# or
paru -S mousehz
```

Manually, from this repo:

```bash
git clone https://github.com/YOUR_USERNAME/mousehz.git
cd mousehz
makepkg -si
```

## Build from source (any Linux)

```bash
gcc -O2 -Wall -o mousehz mousehz.c
sudo install -Dm755 mousehz /usr/local/bin/mousehz
```

## Usage

```bash
sudo mousehz
```

Move your mouse around. Each connected pointer device that reports motion
gets its own line showing the latest instantaneous Hz and a rolling
average over the last 32 samples. Press `Ctrl-C` to exit.

Root is required because reading raw evdev nodes under `/dev/input/`
needs it (unless your user is in the `input` group and udev rules grant
read access).

## License

MIT
