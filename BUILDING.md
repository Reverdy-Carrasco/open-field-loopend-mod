# Building loopend-mod

loopend-mod is built the way any pack by anyone is built: with open-field's own tools, linker scripts and the base's card header, and nothing else of open-field. `open-field.json` names the commit of open-field they are taken from. loopend-mod changes no place of the firmware, so it is built with open-field's own profile of OS 1.7.3, `profiles/op1f-1.7.3.json`, from the same commit. The build needs no firmware file and reads none.

## What you need

- A checkout of [open-field](https://github.com/LaP0573/open-field) that has the commit `open-field.json` names (`5a1cd08bd3b1ebe3b976cf774059352f79169e61` or later on `main`). It does not have to stand at that commit: the build takes the files out of the checkout's history with `git archive`.
- The toolchain in that checkout's folder `open-xy/`. open-field's [docs/build.md](https://github.com/LaP0573/open-field/blob/main/docs/build.md) says how to get it. Or name another folder with `--open-xy`.
- Python 3.10 or later. The build uses the standard library only.
- A unit on open-field **base 32 or later** to install the result. Earlier bases do not know the options ask kind and will skip the pack with an unknown-capability log line.

## Build

From the top of this repository, with open-field cloned beside it:

```bash
python -I build.py --open-field ../open-field --update
```

Answers `0` if the built file matches `built.json`, `1` if it differs, `2` on a build error. The `--update` flag refreshes the generated `_card.s`, `built.json` and `loopend-mod.pack` in place; without it, the build only reports diffs without writing.

## Notes on first build after a change to recipe.json

`tools/pack_build.py card` regenerates `loopend-mod/loopend-mod_card.s` from `recipe.json`. The build holds the generated file against the committed one. If they differ (new option, bumped version, renamed symbol), rebuild with `--update` to refresh the committed `_card.s`, commit the result, and move on.
