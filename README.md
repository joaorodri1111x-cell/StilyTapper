# StilyTapper (3DS)

A homebrew game: tap the circles on the bottom screen and build a streak. One miss resets it.

## Controls
| Input | Action |
|---|---|
| Touch | Hit the circle |
| L / R | Previous / next difficulty |
| START | Pause / resume |
| SELECT | Quit |

## Building
Requires devkitPro with `3ds-dev` (libctru, citro2d). Run `make`.
The `.cia` is built from the `.elf` with `makerom`, using `bannertool` for the icon and banner.

## Testing
Test in the Azahar emulator first, then on hardware (`.3dsx` via Homebrew Launcher, `.cia` via FBI).

Full rules: [docs/DESIGN.md](docs/DESIGN.md)
