# loopend

[![Ko-fi: tips welcome](https://img.shields.io/badge/Ko--fi-tips%20welcome-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/antinomicus)

**Shift + STOP twice: the OP-1 Field's tape head goes to the loop's end.**

TE's own shortcut goes to the loop's start: STOP on a stopped tape (a "double STOP" from play). Nothing of TE's goes to the loop's end. loopend adds that, as the mirror.

loopend is a pack for [open-field](https://github.com/LaP0573/open-field), on an OP-1 Field running **OS 1.7.3** (the original release, `1.7.3+0`). It has no page and no picture, and changes no place of the firmware: it is a small card with a frame function and an input function.

## The gesture

Hold **shift** and press **STOP twice**, the two presses within 0.4 s.

| The tape | What happens |
| --- | --- |
| stopped | the head goes to the loop's out |
| playing | the tape stops, as with STOP, and the head goes to the loop's out |
| recording | the take ends, as with STOP, and the head goes to the loop's out |
| armed (shift + REC) | disarmed, as with STOP, and the head goes to the loop's out |
| REC held down with no take running (holding REC to arm), or REC pressed while the tape plays (a punch-in) | nothing of loopend's (TE's own STOP does not seek there either) |
| a take started with REC and PLAY, REC still held | the take ends, as with STOP, and the head goes to the loop's out (TE counts this as recording) |

It works from every screen: tape, synth, drum, mixer.

- **The loop off:** the head still goes to the loop's out. TE's double STOP goes to the loop's in with the loop off too.
- **No loop** (its in and out at the same place): the head goes to the end of the last clip on tracks 1 to 4.
- **No loop and an empty tape:** nothing happens.

There is no popup and no page. The tape screen follows the head, as after TE's double STOP.

### Playing on from the end

- Loop on: PLAY from the loop's out starts at the loop's start at once. This is TE's own rule: a head put on the out by hand does the same.
- Loop off: the tape plays on past the out.
- Shift + PLAY (reverse) plays back through the loop from its end.

## TE's shift + STOP: the grid

On the tape screen TE's shift + STOP steps the tape grid's level (four levels). loopend keeps it:

- one press: the grid steps, as always;
- two presses slower than 0.4 s: two steps, as always;
- two presses within 0.4 s: the first steps the grid, the second puts it back and makes the jump. The grid ends where it was.

To step the grid twice, leave half a second between the presses.

On the other screens TE does nothing with shift + STOP.

Plain STOP, and TE's double STOP to the loop's start, are never touched.

## How it works

No page, no picture, no place of the firmware. A card of level 2 with a frame function and an input function, 1.8 KB.

- The first shift + STOP goes to TE. loopend notes the time and the grid's level.
- The second, within 0.4 s and with no other key or knob between, is taken:
  - the grid's level is put back if TE stepped it;
  - a rolling or armed tape is stopped by TE's own STOP function, called on the key thread, where TE's handler runs. At that key's up loopend does what TE's handler of STOP's up does: the record state goes from "stopping" to idle.
- The frame function then calls TE's set-position, the function TE's double STOP uses, with the loop's out. It waits until TE's record state is idle and the transport stands. It asks for at most 120 frames (about 2 s), then gives up and says so in the log.

The log has one line a jump:

```
loopend: the head 1005887 -> 1493778 (the loop 0 .. 1493778, on; 0 frame(s) waited; TE's STOP called 0 time(s), 1 jump(s) so far)
```

What it reads and calls of OS 1.7.3+0 is listed at the top of `loopend/loopend.cpp`.

## With other packs

- No pack the author knows uses shift + STOP.
- With `recstart`, holding REC starts a take as soon as the input is loud. Shift + STOP twice then ends that take and jumps, as for any take.
- `markers`, `lanes`, `8 tracks`, `meter`, `speedlock`, `recstart`, `loom` and `drumchop` ran beside it in the soaks. Other packs' tape screens follow the jump, since it is TE's own seek.
- With `8 tracks`, "the last clip" looks at tracks 1 to 4 only. With a loop set this does not matter.

## Install

You need open-field on the unit, on OS 1.7.3 (any base that runs cards with an input function, level 2). loopend was tried with base 50, on a unit and in the emulator, and with base 51 in the emulator.

- **The install page** (once loopend is listed): open [the install page](https://lap0573.github.io/open-field/), tick **loopend**, and apply.
- **By hand:** download `loopend.pack`, put the unit in disk mode, copy the file into the folder `packs`, leave disk mode and restart.

To take it off, untick it on the install page, or delete `packs/loopend.pack` in disk mode. It keeps nothing on the unit.

## What was tested

- **On a unit:** the author's own OP-1 Field, with base 50 and about 30 other packs, since 2026-12-01. It loaded with every pack, with no fault in the log, and the author used the gesture. That is everyday use, not a measured test: the measured tests ran in the emulator.
- **In an emulator** of the unit (the author's [op1emu](https://github.com/atticusmas/op1emu), running the unit's own firmware), with `loopend.pack` itself and the author's packs:
  - a 33-minute soak with the author's 34 packs at the unit's timing, in three parts with a restart between each: the tape played, stopped, recorded, armed and wound, TE's own double STOP and shift + STOP, the loop's keys, other modes, and shift + STOP twice in all of those states. 509 jumps, each to the loop's out, none given up, none missed; no fault or warning of the pack's;
  - each mode once more on purpose: an empty tape with no loop (nothing happens), a take with no loop (the take's end), the loop on and off, playing, recording, armed, REC held, and the synth, drum, mixer and tempo screens; and the gesture on base 51;
  - Earlier, with the same file: every row of the table above (stopped, playing, recording, armed, REC held; the loop on, off and none; an empty tape; from the synth, drum and mixer screens; the grid kept); a 10-minute soak of shift + STOP pairs (143 of 143 jumps); three 10-minute seeded soaks (444 jumps, none missed, none given up).
- **On a computer:** the gesture and the jump against a model of TE's transport (72 checks, `loopend/tests/run_tests.sh`).
- **Not tested:** STOP sent by MIDI with shift held.

[QA.md](QA.md) has the details.

## Known limits

- With `<<` or `>>` held during the gesture: on a stopped tape the jump waits until the arrow is let go. On a playing tape TE's STOP ends the wind but leaves its record state at "playing" (TE's own path for STOP during a wind), so loopend gives up after 2 s: a log line, no jump.
- The two presses must come within 0.4 s, with no other key or knob between.

## Size

| | |
| --- | --- |
| `loopend.pack` | 1,848 bytes, version 1 |
| SHA-256 | `2c9e5b19527052645ec2b74fd54147a9a055e36c70c5e707ac60dce8bd52a639` |
| Pack room on the unit | 1,752 bytes (body 1,240 + lists 512) |
| Working memory | none |
| Places of the firmware changed | none |

## Building

[BUILDING.md](BUILDING.md) says how. In short, with open-field cloned beside this repository:

```bash
python -I build.py --open-field ../open-field
```

## Credit

open-field, its base, its loader and its build tools are Faust's ([LaP0573/open-field](https://github.com/LaP0573/open-field), MIT). `build.py` is adapted from the build of Faust's [open-field-packs](https://github.com/LaP0573/open-field-packs) (MIT).

## License

MIT: see [LICENSE](LICENSE).

Not affiliated with Teenage Engineering. "OP-1" and "OP-1 Field" are Teenage Engineering's names, used here only to say which instrument loopend runs on. No Teenage Engineering firmware, firmware bytes or unit files are in this repository or in `loopend.pack`.
