#!/usr/bin/env python3
# Copyright (C) 2026 Benoit Aveline a.k.a MemoireMorte
# SPDX-License-Identifier: GPL-3.0-or-later WITH Classpath-exception-2.0
# See LICENSE (with the linking exception) and COPYING in the sdk folder.
"""Plays examples/snake.c in the emulator with a bot that only sees what the Minitel
would see (the bytes sent to the screen) and answers with keystrokes. Checks that the
snake grows, the score counts, the walls kill, and the program returns to the menu.

    python3 tests/snake_test.py [apples] [keyset] [wait]
        keyset: letters (default), arrows or joystick
        wait:   how long the player stares at the title screen, in polls (changes the random seed)
"""
import re, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SDK = HERE.parent
sys.path.insert(0, str(HERE))
import emu

TARGET = int(sys.argv[1]) if len(sys.argv) > 1 else 3
KEYS = sys.argv[2] if len(sys.argv) > 2 else "letters"
LETTERS = {"up": b"z", "down": b"s", "left": b"q", "right": b"d"}
ARROWS = {"up": b"\x1b[A", "down": b"\x1b[B", "left": b"\x1b[D", "right": b"\x1b[C"}
WAIT = int(sys.argv[3]) if len(sys.argv) > 3 else 0
JOY = {"up": 0x01, "down": 0x02, "left": 0x04, "right": 0x08}   # bit cleared = pressed
MAP = ARROWS if KEYS == "arrows" else LETTERS

subprocess.run([sys.executable, SDK / "tools" / "build.py", SDK / "examples" / "snake.c", "--only", "cart"],
               check=True, stdout=subprocess.DEVNULL)
labels = emu.read_labels(str(SDK / "build" / "snake.cart.lbl"))
m = emu.Machine(str(SDK / "build" / "snake.cart.bin"))

state = {"dir": (1, 0), "seen": 0, "len": 0, "head": (20, 12), "apple": None,
         "title_done": False, "title_polls": 0, "over_done": False, "steps": 0, "score": 0, "heads": []}
PLOT = re.compile(rb"\x1f([\x40-\x7f])([\x40-\x7f])([O*@])")


def screen_state():
    out = bytes(m.output)
    for mt in PLOT.finditer(out, state["seen"]):
        y, x = mt.group(1)[0] - 0x40, mt.group(2)[0] - 0x40
        if mt.group(3) == b"O":
            state["head"] = (x, y)
            state["heads"].append((x, y))
        else:
            state["apple"] = (x, y)
    state["seen"] = max(0, len(out) - 3)
    scores = re.findall(rb"\x1fAH(\d+)", out)
    state["score"] = int(scores[-1]) if scores else 0
    return out


def turn(want):
    dx, dy = state["dir"]
    names = {"up": (0, -1), "down": (0, 1), "left": (-1, 0), "right": (1, 0)}
    if names[want] == (-dx, -dy):
        return False                                    # a snake cannot reverse
    state["dir"] = names[want]
    if KEYS == "joystick":
        m.joy[0] = 0xFF & ~JOY[want]
    else:
        m.type_keys(MAP[want])
    return True


def bot(machine, source="kbhit"):
    out = bytes(m.output)
    if b"GAME OVER" in out:                               # after the flush: answer N
        if not state["over_done"]:
            state["over_done"] = True
            m.type_keys(b"n")
        return
    if b"SCORE:" not in out:                              # title screen
        state["title_polls"] += 1
        if not state["title_done"] and state["title_polls"] > WAIT:
            state["title_done"] = True
            m.type_keys(b"x")
        return
    if (source == "joy") != (KEYS == "joystick"):         # the input path the game reads this step
        return
    if len(out) == state["len"]:                          # same step, second poll
        return
    m.joy[0] = 0xFF                                       # joystick released unless we press it now
    state["len"] = len(out)
    state["steps"] += 1
    screen_state()
    if state["score"] >= TARGET or not state["apple"]:
        return                                            # now run into the wall
    (x, y), (ax, ay), (dx, dy) = state["head"], state["apple"], state["dir"]
    wanted = []
    if ax > x: wanted.append("right")
    if ax < x: wanted.append("left")
    if ay > y: wanted.append("down")
    if ay < y: wanted.append("up")
    # keep going straight if that is already a good direction
    straight = {(1, 0): "right", (-1, 0): "left", (0, 1): "down", (0, -1): "up"}[(dx, dy)]
    if straight in wanted:
        return
    for w in wanted:
        if turn(w):
            return
    turn("down" if dx and y < 24 else "up" if dx else "right" if x < 40 else "left")   # apple behind us


m.hooks[labels["_mt_kbhit"]] = bot
m.hooks[labels["_joy_read"]] = lambda mm: bot(mm, "joy")
finished = m.run(max_steps=60_000_000)
out = bytes(m.output)
screen_state()

problems = []
if not finished:                          problems.append("program did not return to the menu")
if state["score"] < TARGET:               problems.append(f"score {state['score']}, wanted {TARGET}")
if b"GAME OVER" not in out:               problems.append("no GAME OVER")
bad = [h for h in state["heads"] if not (1 <= h[0] <= 40 and 2 <= h[1] <= 24)]
if bad:                                   problems.append(f"head drawn outside the field: {bad[:3]}")
if len(state["heads"]) < TARGET + 5:      problems.append("snake barely moved")
print(f"keys={KEYS} score={state['score']} steps={state['steps']} bytes sent={len(out)} finished={finished}")
print("ok" if not problems else "FAIL: " + "; ".join(problems))
sys.exit(1 if problems else 0)
