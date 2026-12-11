#!/usr/bin/env python3
"""Build loop-end jump.pack with open-field's tools and headers, and hold it to the kept file.

  python -I build.py --open-field <your checkout of open-field> [--out out] [--update]

Run it from anywhere. It needs a checkout of open-field that has the commit open-field.json names, and the toolchain
in that checkout's folder open-xy/ (open-field's docs/build.md says how to get it), or where --open-xy names it. It
needs no firmware file and reads none.

loop-end jump is built as any pack by someone else is: with open-field's tools/, its linker scripts and the base's
card header, and nothing else of open-field. They are taken out of the commit open-field.json names, never out of the
checkout's working files, so the same sources give the same bytes whatever the checkout stands at. loop-end jump
changes no place of the firmware and is built with open-field's own profile of OS 1.7.3 (profiles/op1f-1.7.3.json).

What it does:

  1. makes a work folder, <out>/work: the tools, the linker scripts and the header of that commit, a link to the
     toolchain, and the folder loop-end-jump/ beside them;
  2. makes the card from loop-end-jump/recipe.json (tools/pack_build.py card), and holds it to the file in the folder;
  3. builds the pack (tools/pack_build.py build3) and checks it (tools/pack_build.py check): a name the pack wants
     that no pack offers (a compiler's helper) would leave it out on a unit, so that stops the build;
  4. holds the result to built.json and to 'loop-end jump.pack' at the top of this repository.

Answers 0 when the file is the kept one, 1 when it is not, 2 when it could not build. It writes only under the folder
--out names, which must be new or empty, and, with --update, built.json, 'loop-end jump.pack' and the generated card.s.

Standard library only. Adapted from the build.py of open-field-packs (https://github.com/LaP0573/open-field-packs, MIT,
Copyright (c) 2026 open-field contributors), for one pack, its card, its table.
"""

import argparse
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import tarfile

sys.dont_write_bytecode = True
ROOT = os.path.dirname(os.path.abspath(__file__))
KEPT = os.path.join(ROOT, "built.json")
NAMED = os.path.join(ROOT, "open-field.json")
DIR = "loop-end-jump"           # the sources' folder, as the recipe names it
STEM = "loop-end-jump"          # the stem of the made files: <stem>_table.s, <stem>_card.s, <stem>_pictures.s
FILE = "loop-end jump.pack"         # the pack's file (name matches recipe.json's "name", with the space)
PICTURES = False          # the recipe has pictures: their directory is made again too
OWN_PROFILE = False       # the pack changes places of the firmware: its own profile and table; else open-field's profile


class Problem(Exception):
    pass


def read(path):
    with open(path, "rb") as f:
        return f.read()


def read_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def taken_from_open_field(checkout, named, work):
    """The tools, the linker scripts and the named headers of the named commit, written into work."""
    commit = named["commit"]
    there = subprocess.run(["git", "-C", checkout, "cat-file", "-e", commit + "^{commit}"], capture_output=True)
    if there.returncode:
        raise Problem("%s has no commit %s of open-field: run git fetch there" % (checkout, commit))
    paths = ["tools", "linker"] + named["headers"] + named.get("profiles", [])
    done = subprocess.run(["git", "-C", checkout, "-c", "core.autocrlf=false", "archive", "--format=tar", commit, "--"] + paths,
                          capture_output=True)
    if done.returncode:
        raise Problem("git archive of open-field: %s" % done.stderr.decode("utf-8", "replace").strip())
    with tarfile.open(fileobj=io.BytesIO(done.stdout)) as archive:
        archive.extractall(work, **({"filter": "data"} if hasattr(tarfile, "data_filter") else {}))      # git's own archive


def put_toolchain(source, work):
    for part in ("tooling", os.path.join("local", "toolchain")):
        if not os.path.isdir(os.path.join(source, part)):
            raise Problem("%s is not there: open-field's docs/build.md says how to get the toolchain" % os.path.join(source, part))
    os.symlink(os.path.abspath(source), os.path.join(work, "open-xy"))


def put_pack(work):
    target = os.path.join(work, DIR)
    os.makedirs(target)
    for name in sorted(os.listdir(os.path.join(ROOT, DIR))):
        if os.path.isfile(os.path.join(ROOT, DIR, name)):
            with open(os.path.join(target, name), "wb") as f:
                f.write(read(os.path.join(ROOT, DIR, name)))


def run(work, words, log):
    log.write("\n$ python -I %s\n" % " ".join(words))
    log.flush()
    done = subprocess.run([sys.executable, "-I", "-B"] + words, cwd=work, stdout=log, stderr=subprocess.STDOUT)
    if done.returncode:
        raise Problem("%s answered %d: %s says why" % (" ".join(words[:2]), done.returncode, log.name))


def held(work, made, kept, how, update=False):
    made_path = os.path.join(work, made)
    kept_path = os.path.join(ROOT, DIR, kept)
    if read(made_path) != read(kept_path):
        if update:
            with open(kept_path, "wb") as f:
                f.write(read(made_path))
            print("updated   %-18s  from %s" % (kept, how))
            return
        raise Problem("%s/%s is not what %s gives: run with --update to refresh it (BUILDING.md)" % (DIR, kept, how))


def build(named, work, log, update=False):
    """The pack's bytes."""
    recipe = DIR + "/recipe.json"
    profile = DIR + "/profile.json" if OWN_PROFILE else "profiles/op1f-1.7.3.json"
    os.makedirs(os.path.join(work, "made"))
    if OWN_PROFILE:   # the table of places: table_build.py writes it beside the profile, in the work copy of the folder
        run(work, ["tools/table_build.py", "--profile", profile, "--all"], log)
        held(work, "%s/%s_table.s" % (DIR, STEM), STEM + "_table.s", DIR + "/profile.json", update)
    if PICTURES:
        run(work, ["tools/pack_build.py", "pictures", "--recipe", recipe, "--out", "made/pictures.s"], log)
        held(work, "made/pictures.s", STEM + "_pictures.s", DIR + "/recipe.json", update)
    run(work, ["tools/pack_build.py", "card", "--recipe", recipe, "--out", "made/card.s"], log)
    held(work, "made/card.s", STEM + "_card.s", DIR + "/recipe.json", update)
    out = os.path.join(work, "built", FILE)
    os.makedirs(os.path.dirname(out))
    run(work, ["tools/pack_build.py", "build3", "--recipe", recipe, "--profile", profile, "--out", out], log)
    checked = subprocess.run([sys.executable, "-I", "-B", "tools/pack_build.py", "check", "--pack", out], cwd=work,
                             capture_output=True, text=True)
    log.write("\n$ python -I tools/pack_build.py check --pack %s\n%s%s" % (out, checked.stdout, checked.stderr))
    if checked.returncode:
        raise Problem("tools/pack_build.py check answered %d: %s says why" % (checked.returncode, log.name))
    for line in checked.stdout.splitlines():
        if line.startswith("wants:"):
            unknown = [w.strip() for w in line[len("wants:"):].split(",") if w.strip() and not w.strip().startswith("op1f_")]
            if unknown:
                raise Problem("the pack wants names no pack offers: %s" % ", ".join(unknown))
    return read(out), checked.stdout


def room_of(check):
    """The pack room on a unit: the body and the lists, as the check reports them; None when it says neither."""
    found = {k: int(v) for k, v in re.findall(r'"(body_bytes|lists_bytes)": (\d+)', check)}
    if len(found) != 2:
        return None
    return "room: %d bytes of pack room (body %d + lists %d)" % (found["body_bytes"] + found["lists_bytes"], found["body_bytes"], found["lists_bytes"])


def hold(data, out, update, check):
    record = read_json(KEPT)
    with open(os.path.join(out, FILE), "wb") as f:
        f.write(data)
    facts = {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}
    top = os.path.join(ROOT, FILE)
    before = read(top) if os.path.isfile(top) else None
    if record["files"].get(FILE) == facts and before == data:
        word = "the same"
    elif update:
        record["files"][FILE] = facts
        with open(top, "wb") as f:
            f.write(data)
        with open(KEPT, "w", encoding="utf-8", newline="\n") as f:
            f.write(json.dumps(record, indent=1) + "\n")
        word = "updated"
    else:
        word = "DIFFERS"
    print("%-9s %-18s %8d bytes  %s" % (word, FILE, facts["bytes"], facts["sha256"]))
    room = room_of(check)
    if room:
        print(room)
    return 1 if word == "DIFFERS" else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--open-field", required=True, help="a checkout of open-field that has the commit open-field.json names")
    ap.add_argument("--open-xy", help="the toolchain's folder (default: open-xy in that checkout)")
    ap.add_argument("--out", default=os.path.join(ROOT, "out"), help="the folder to build in (new or empty; default: out beside this file)")
    ap.add_argument("--update", action="store_true", help="keep what was built: built.json and %s written anew" % FILE)
    args = ap.parse_args(argv)
    args.open_field = os.path.abspath(args.open_field)
    out = os.path.abspath(args.out)
    if os.path.isdir(out) and os.listdir(out):
        print("error: %s is not empty: this tool overwrites nothing there" % out)
        return 2
    try:
        named = read_json(NAMED)
        work = os.path.join(out, "work")
        os.makedirs(work)
        taken_from_open_field(args.open_field, named, work)
        put_toolchain(args.open_xy or os.path.join(args.open_field, "open-xy"), work)
        put_pack(work)
        with open(os.path.join(out, "build.log"), "w", encoding="utf-8") as log:
            data, check = build(named, work, log, args.update)
        return hold(data, out, args.update, check)
    except (Problem, OSError, KeyError, ValueError) as problem:
        print("error: %s" % problem)
        return 2


if __name__ == "__main__":
    sys.exit(main())
