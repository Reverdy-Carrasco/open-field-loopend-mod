# loopend-mod

**STOP twice within 0.3 s puts the OP-1 Field's tape head at the loop's end.**

A fork of [atticusmas's loopend](https://github.com/atticusmas/open-field-loopend) that drops the shift key: the gesture is a plain quick double STOP, no modifier, no grid stepping. TE's own slow double STOP (the second after a pause on a stopped tape) still goes to the loop's in, so the two gestures coexist.

Toggleable from the PACKS settings (shift + COM, then T1) under **loopend > double-stop**, default **on**.

loopend-mod is a pack for [open-field](https://github.com/LaP0573/open-field), on an OP-1 Field running OS 1.7.3. It has no page and no picture, and changes no place of the firmware: a level 6 card with a frame function, an input function, and one toggleable option.

## What changes from loopend

- **No shift**: the gesture is STOP twice without any modifier.
- **Window shortened**: 400 ms → **300 ms** between the two STOP presses, to stay clear of TE's own slow double STOP (which goes to the loop's in on a stopped tape).
- **No grid stepping**: without shift, TE no longer touches the tape grid's level, so the save/restore code of the original pack is gone.
- **One option**: `double-stop` (on by default) switches the gesture off without uninstalling the pack. OFF: the pack does nothing and TE sees every STOP normally.
- **Level 6** (was level 2): the card is cumulative, frame + input are unchanged. Needs **base 32 or later**.

## The gesture

Press **STOP twice**, the two presses within 0.3 s, **no shift**.

| The tape | What happens |
| --- | --- |
| stopped | the head goes to the loop's out |
| playing | the tape stops, as with STOP, and the head goes to the loop's out |
| recording | the take ends, as with STOP, and the head goes to the loop's out |
| armed (shift + REC) | disarmed, as with STOP, and the head goes to the loop's out |
| REC held / punch-in | nothing of loopend-mod's (TE's own STOP does not seek there either) |

It works from every screen: tape, synth, drum, mixer.

- **Loop off**: the head still goes to the loop's out.
- **No loop** (in == out): the head goes to the end of the last clip on tracks 1 to 4.
- **No loop and an empty tape**: nothing happens.

**Collision with TE's native double STOP to the loop's in.** On a stopped tape, TE already seeks to the loop's in when you press STOP a second time. loopend-mod wins that race only when the second press lands within 0.3 s of the first — a quick tap. Slower than that (a natural pause between two STOPs), TE's seek stands. If you want the loop's in on a fast double tap, hold shift (shift + STOP is left to TE unchanged).

## The toggle

Open **shift + COM**, then T1 (SETTINGS), then **PACKS** at the bottom left. The pack appears as **loopend** with one row:

```
loopend
  double-stop  ◉ on   ○ off
```

The ochre knob picks the row, the red knob flips the value. OFF disables the gesture immediately — the pack stays loaded but passes every STOP through to TE.

## Install

Needs open-field on the unit, on OS 1.7.3, base 32 or later.

- **The install page**: not applicable until this pack is listed in open-field's catalog. See the catalog PR for status.
- **By hand**: build `loopend-mod.pack` ([BUILDING.md](BUILDING.md)), put the unit in disk mode, copy the file into `packs/` (or `user/pk/` on open-field 0.26+), leave disk mode and restart.

To take it off, delete `loopend-mod.pack` in disk mode. It keeps nothing on the unit except its option value in `user/pf/.options`.

## Known limits

- With `<<` or `>>` held during the gesture: same behaviour as the upstream loopend (jump waits until arrow is let go on a stopped tape; may give up after 2 s on a playing tape).
- The two presses must come within 0.3 s, with no other key or knob between.
- If you naturally double-tap STOP quickly on a stopped tape (expecting TE's seek to the loop's in), you will land on the out instead. Slow the second tap, or turn the option off.

## Building

[BUILDING.md](BUILDING.md) says how. In short, with a checkout of open-field beside this repository:

```bash
python -I build.py --open-field ../open-field --update
```

The `--update` flag regenerates the committed `_card.s` from `recipe.json` and refreshes `built.json` + `loopend-mod.pack` at the top of the repository.

## Credit

Based on [open-field-loopend](https://github.com/atticusmas/open-field-loopend) by atticusmas (MIT), itself built on [open-field](https://github.com/LaP0573/open-field) by Faust (MIT). The build script is adapted from the one in open-field-loopend, which is adapted from [open-field-packs](https://github.com/LaP0573/open-field-packs)' build.

## License

MIT: see [LICENSE](LICENSE).

Not affiliated with Teenage Engineering. "OP-1" and "OP-1 Field" are Teenage Engineering's names, used here only to say which instrument loopend-mod runs on. No Teenage Engineering firmware, firmware bytes or unit files are in this repository or in `loopend-mod.pack`.
