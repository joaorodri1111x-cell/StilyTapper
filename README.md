# StilyTapper (3DS)

A homebrew game: tap the circles on the bottom screen and build a streak. One miss resets it.

## Controls
| Input | Action |
|---|---|
| Touch | Hit the circle |
| L / R | Previous / next difficulty |
| START | Pause / resume |
| SELECT | Quit |
| X | Toggle music and sound effects |

## Building
Requires devkitPro with `3ds-dev` (libctru, citro2d), plus `bannertool` and `makerom`.
Run `mkdir -p romfs && curl -fsSL https://curl.se/ca/cacert.pem -o romfs/cacert.pem && make`
to build the `.3dsx`, then `make cia` to package the `.cia`.
The CIA banner is packed as a CGFX 3D banner by `bannertool`.

## Testing
Test in the Azahar emulator first, then on hardware (`.3dsx` via Homebrew Launcher, `.cia` via FBI).

Full rules: [docs/DESIGN.md](docs/DESIGN.md)
