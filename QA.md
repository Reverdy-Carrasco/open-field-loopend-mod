# What was tested, and how

Everything below ran in an emulator of the OP-1 Field, [op1emu](https://github.com/atticusmas/op1emu), which runs the unit's own firmware (OS 1.7.3+0) with open-field's loader. Each run counted ran to its end (op1emu's verdict `RUN-OK`); a run that did not finish counts as a failure.

A test in an emulator is not a test on a unit. What ran on a unit is in the README, under "What was tested".

## The release soak (2026-12-01, this repository's `loopend.pack`, SHA-256 `2c9e5b19…`)

**The set:** the author's unit as it stood that night, 34 packs (`markers`, `lanes`, `8 tracks` 14, `meter`, `speedlock`, `recstart`, `loom`, `drumchop`, tempo snap among them), base 50 as the unit runs it. Every start ran all 34 and left none out. The emulator ran at the unit's timing (`--timing unit`), with a guitar on the line input.

**The soak:** three segments of about 11 minutes on one disk, each starting from the disk the last one left (a restart). The input is seeded (seeds 3401, 3402, 3403): the tape played, stopped, recorded and armed; TE's double STOP; TE's shift + STOP alone and in slow pairs; the loop's keys; the arrows; reverse play; the tape tricks; mode changes; notes; knobs; and shift + STOP twice in every one of those states, the second press sometimes held.

| Segment | Result | Fast pairs in the script | Jumps | Given up | No loop and no clip | TE's STOP called |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | RUN-OK 657.0 s; 2,242 of 2,242 events | 153 + 15 | 168 | 0 | 0 | 70 |
| 2 | RUN-OK 657.5 s; 2,326 of 2,326 events | 153 + 14 | 167 | 0 | 0 | 62 |
| 3 | RUN-OK 658.7 s; 2,309 of 2,309 events | 162 + 12 | 174 | 0 | 0 | 68 |

Every jump went to the loop's out (or, with no loop, the last clip's end). loopend's frame call took 0 µs idle and at most 0.71 ms in a frame that writes its line. The OS heap's free top: 7,919 → 7,111 KiB, 7,888 → 7,386, 7,875 → 7,377; each start begins near 7,900.

**The "+ 15, + 14, + 12".** The script holds REC and presses shift + STOP twice 18, 17 and 14 times, a case the script's own plan expects loopend to leave to TE. In 15, 14 and 12 of them `recstart` (in the set) had already started a take from the line input (`recstart: input started the recording`), so TE's record state was "recording", and loopend ended the take and jumped, as it does for any take. Each extra jump is one of those, to the pair. The README says so under "With other packs".

**The modes it crosses** (the soak above, plus two scripted runs, `le1rc-modes` on a tape with a loop and `le1rc-modes-noloop` on an empty tape with none):

| Mode | What it did |
| --- | --- |
| An empty tape, no loop | Nothing: `no loop (0 .. 0) and no clip on the tape: the head stays at 0` |
| A take, no loop | The head to the take's end |
| The loop on, the loop off | The head to the loop's out, both times |
| Playing | TE's STOP, then the jump |
| Recording (REC and PLAY, REC let go) | The take ends, then the jump |
| A take started with REC and PLAY, REC still held | The take ends, then the jump: TE counts it as recording |
| Armed (shift + REC) | Disarmed, then the jump |
| The synth, drum, mixer and tempo screens, the tape playing | The tape stops, the jump |

**The gates.** loopend has two counters that are not jumps: "gave up" (it waited 2 s for TE's record state to be idle and did not jump) and "no loop and no clip" (nothing to jump to).

| Counter | Count | Why |
| --- | --- | --- |
| gave up | 0 | |
| no loop and no clip | 1, in `le1rc-modes-noloop` | That run's first step asks for it on purpose: an empty tape with no loop. The README's "No loop and an empty tape: nothing happens" |
| loopend's warnings and errors | 0 | |
| late audio blocks | 6, 5, 1 | The set's own: in loopend's earlier soak, the same script without loopend had them at the same takes' starts (below) |
| Other packs' lines (watchdog's note of the start before, after each restart; vtape's start legend) | 8 to 15 a segment | Not loopend's lines |

**On base 51** (open-field's `builder/base.pack` at the commit `open-field.json` names): the earlier gesture script A (`le1-base51`): 5 jumps, each to the loop's out, the tape stopped first where it rolled.

## Earlier, with the same file (2026-11-30)

- Every row of the README's table, one by one (stopped, playing, recording, armed, REC held; the loop on, off and none; an empty tape; from the synth, drum and mixer screens; TE's grid kept).
- A 10-minute soak of shift + STOP pairs: 143 of 143 jumps.
- Three seeded 10-minute soaks (444 jumps, none missed, none given up). The same script without loopend had its late audio blocks at the same takes' starts.

## On a computer

```bash
sh loopend/tests/run_tests.sh
```

The gesture and the jump against a model of TE's transport, under the sanitizers: 72 checks.

## The key scripts

`qa/inputs/` holds the soak's three input scripts and the modes' script, in op1emu's form (one event a line: `TIME_MS down|up|press KEY`, `TIME_MS turn KNOB STEPS`, `TIME_MS shot NAME`). Key 35 is STOP, 38 shift, 33 REC, 34 PLAY, 4 tape, 45 / 46 the loop's in and out, 47 the loop's switch. Shots of the unit's screen may be shared; the disk, the firmware and the unit's files may not.
