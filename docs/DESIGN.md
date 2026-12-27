# Design spec v1

## Rules
- One circle at a time.
- Only new touches count: `KEY_TOUCH` from `hidKeysDown()`.
- Hit: distance from touch to center <= radius + 4 px. Streak +1.
- Tap outside, or circle expires: streak = 0, spawn a new circle.
- If a tap and the expiry fall in the same frame, judge the tap first.
- Measure time in milliseconds, not frames.
- While streak is 0, the circle does not expire (no misses before the player starts).

## Difficulty (default: Normal)
| Name | Radius | Lifetime | Delay after hit |
|---|---|---|---|
| Easy | 28 px | 2000 ms | 300 ms |
| Normal | 22 px | 1400 ms | 200 ms |
| Hard | 16 px | 900 ms | 100 ms |

## Spawning (320x240)
- Margin 10 px for the shrinking ring (ring radius never exceeds radius + 8).
- x in [r+10, 310-r], y in [r+10, 230-r].
- Center at least 60 px from the previous one. Try up to 20 times, then use the farthest candidate.

## Controls and pause
- L / R cycle difficulty, during play or pause.
- Changing difficulty: streak = 0, clear the MISS flash, spawn a new circle.
- START pauses: all timers (including the MISS flash) freeze, touch is ignored.
- SELECT quits.

## Screens (citro2d)
- Top: streak (large), best, difficulty, "MISS!" for 500 ms, "PAUSED".
- Bottom: circle and time-left ring.

## Save: sdmc:/3ds/StilyTapper/best.bin
- 20 bytes, little-endian: magic "CTAP", u32 version = 1, u32 best[3] (Easy, Normal, Hard).
- Create `sdmc:/3ds` and `sdmc:/3ds/StilyTapper` if absent.
- Missing file, wrong size, magic or version: all bests = 0.
- Write only if a best has changed, when a streak ends, on pause, on difficulty change and on exit.

## Later
- Sound effects (ndsp on hardware needs a dumped DSP firmware).

## Ownership
- Claude: README.md, docs/DESIGN.md, .gitignore
- Gemini: source/main.c, Makefile
- Copilot: .github/workflows/build.yml, cia/app.rsf, icon, banner

## v1.1: top-screen dancers (start after the v1 build is green)
- Shapes only (citro2d); no sprite sheets or romfs.
- `bool sad`: set on a miss; cleared on the next hit or a difficulty change.
- State: sad -> SAD; else streak > 0 -> DANCING; else IDLE.
- Pause freezes `dance_phase_ms`.
- Tempo steps up at streak 10 and 25; accumulate the phase so the pose does not jump.
- Text stays on the left, dancers on the right (x 220-390).
- Code: source/dancers.c and dancers.h (Gemini); main.c only adds the flag and one draw call.
- Later: extra dancers, sparkles, hit squash.
