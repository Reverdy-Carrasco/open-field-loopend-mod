# Building loopend

loopend is built the way any pack by anyone is built: with open-field's own tools, linker scripts and the base's card header, and nothing else of open-field. `open-field.json` names the commit of open-field they are taken from. loopend changes no place of the firmware, so it is built with open-field's own profile of OS 1.7.3, `profiles/op1f-1.7.3.json`, from the same commit. The build needs no firmware file and reads none.

## What you need

- A checkout of [open-field](https://github.com/LaP0573/open-field) that has the commit `open-field.json` names (`0a202aac2d72c55020e55896beda54d669dd63bd`, on open-field's `main`). It does not have to stand at that commit: the build takes the files out of the checkout's history with `git archive`.
- The toolchain in that checkout's folder `open-xy/`. open-field's [docs/build.md](https://github.com/LaP0573/open-field/blob/main/docs/build.md) says how to get it. Or name another folder with `--open-xy`.
- Python 3.10 or later. The build uses the standard library only.

## Build

From this repository's folder, with open-field cloned beside it:

```bash
python -I build.py --open-field ../open-field
```

It builds into `out/` (the folder must be new or empty; name another with `--out`), and prints:

```
the same  loopend.pack           1848 bytes  2c9e5b19527052645ec2b74fd54147a9a055e36c70c5e707ac60dce8bd52a639
room: 1752 bytes of pack room (body 1240 + lists 512)
```

`the same` means the file came out byte for byte as `built.json` keeps it, and as `loopend.pack` at the top of this repository is. It answers 0 then, 1 when the file differs, and 2 when it could not build. The full log of each step is `out/build.log`.

What it does:

1. Makes `out/work`: open-field's `tools/`, `linker/` and `module/build_m2_card.h` and `profiles/op1f-1.7.3.json` at the named commit, a link to the toolchain, and a copy of `loopend/`.
2. Makes the card again from `loopend/recipe.json` (`tools/pack_build.py card`) and holds it to its file.
3. Builds the pack (`tools/pack_build.py build3`) and checks it (`tools/pack_build.py check`). A name the pack wants that no pack offers would leave it out on a unit, so that stops the build.
4. Holds the result to `built.json` and to `loopend.pack`.

## The sources

| File | What |
| --- | --- |
| `loopend/loopend.cpp` | The pack: the input function (the gesture) and the frame function (the jump); what it reads and calls of OS 1.7.3+0 is listed at its top |
| `loopend/loopend_core.h` | The gesture's rules and the jump's target, with no address of the firmware in it |
| `loopend/recipe.json` | The recipe: its card (level 2) |
| `loopend/loopend_card.s` | Made by open-field's tools from the recipe. Never edit it by hand |
| `loopend/tests/` | Checks on a computer: `sh loopend/tests/run_tests.sh` |

## Changing loopend

1. Change the source in `loopend/`.
2. Give the pack a higher `version` in `loopend/recipe.json`.
3. Make the made files again, in a scratch folder outside this repository, and copy them back:

   ```bash
   mkdir -p /tmp/loopend-made && cd /tmp/loopend-made
   git -C <your open-field> archive 0a202aac2d72c55020e55896beda54d669dd63bd tools profiles | tar -x
   cp -R <this repository>/loopend loopend
   python -I tools/pack_build.py card --recipe loopend/recipe.json --out loopend/loopend_card.s
   cp loopend/loopend_card.s <this repository>/loopend/
   ```

4. Build and keep the result (this writes `built.json` and `loopend.pack` anew):

   ```bash
   python -I build.py --open-field ../open-field --out out-new --update
   ```

Never edit `built.json` by hand.

loopend changes no place of the firmware. If a change ever needs one, it needs a profile of its own (open-field's docs/build.md), with each checksum from open-field's `tools/place_sum.py` run on your own copy of OS 1.7.3+0's file. The firmware's bytes never go into this repository.

A build on a computer is not a try on a unit. The README says what was tried where.
