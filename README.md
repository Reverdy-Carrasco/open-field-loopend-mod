# loop-end jump

**Hold STOP, press SHIFT: the OP-1 Field's tape head goes to the loop's end.**

A fork of [atticusmas's loopend](https://github.com/atticusmas/open-field-loopend) that changes the gesture: TE's native hold-SHIFT + press-STOP steps the tape grid, and this pack gives the mirror gesture — hold STOP, press SHIFT — the jump to the loop's end. Any SHIFT press works while STOP is held; no window to beat.

Toggleable from the PACKS settings (shift + COM, then T1) under **loop-end jump > stop+shift**, default **on**.

loop-end jump is a pack for [open-field](https://github.com/LaP0573/open-field), on an OP-1 Field running OS 1.7.3. It has no page and no picture, and changes no place of the firmware: a level 6 card with a frame function, an input function, and one toggleable option.

## What changes from atticusmas's loopend

- **Gesture**: shift + STOP twice (within 400 ms) → **hold STOP + press SHIFT** (no window — any SHIFT press while STOP is held). Mirror of TE's hold-SHIFT + press-STOP (grid-step) instead of mirror of TE's double-STOP (loop in).
- We take the plain STOP down ourselves and emulate TE's own STOP through its own function (rolling tape stops, idle tape seeks to the loop's in). TE's hold-STOP + arrow seeks (STOP + << / STOP + >>) continue to work.
- **Level 6** (was level 2): adds a toggleable option under PACKS to turn the gesture off without uninstalling the pack. Needs **base 32 or later**.

## The gesture

Hold **STOP** down, then press **SHIFT** at any time while STOP is still held.

| The tape | What happens |
| --- | --- |
| stopped | the head goes to the loop's out |
| playing | the tape stops, as with STOP, and the head goes to the loop's out |
| recording | the take ends, as with STOP, and the head goes to the loop's out |
| armed (shift + REC) | disarmed, as with STOP, and the head goes to the loop's out |
| REC held | nothing of ours (TE's own STOP does not seek there either) |

It works from every screen: tape, synth, drum, mixer.

- **Loop off**: the head still goes to the loop's out.
- **No loop** (in == out): the head goes to the end of the last clip on tracks 1 to 4.
- **No loop and an empty tape**: nothing happens.

## The toggle

Open **shift + COM**, then **T1** (SETTINGS), then **PACKS** at the bottom left:

```
LOOP-END JUMP
  STOP+SHIFT  ◉ ON   ○ OFF
```

OFF disables the gesture — STOP passes through to TE normally.

## Install

Needs open-field on the unit, on OS 1.7.3, base 32 or later.

Build `loop-end jump.pack` ([BUILDING.md](BUILDING.md)), put the unit in disk mode, copy the file into `user/pk/`, leave disk mode and restart. To take it off, delete the file in disk mode. The pack keeps nothing on the unit except its option value in `user/pf/.options`.

## Building

With a checkout of open-field beside this repository:

```bash
python -I build.py --open-field ../open-field --update
```

The `--update` flag regenerates the committed `_card.s` from `recipe.json` and refreshes `built.json` + `loop-end jump.pack` at the top of the repository.

## Credit

Based on [open-field-loopend](https://github.com/atticusmas/open-field-loopend) by atticusmas (MIT), itself built on [open-field](https://github.com/LaP0573/open-field) by Faust (MIT). The build script is adapted from the one in open-field-loopend.

## License

MIT: see [LICENSE](LICENSE).

Not affiliated with Teenage Engineering. "OP-1" and "OP-1 Field" are Teenage Engineering's names, used here only to say which instrument loop-end jump runs on. No Teenage Engineering firmware, firmware bytes or unit files are in this repository or in `loop-end jump.pack`.
