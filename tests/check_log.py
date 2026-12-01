#!/usr/bin/env python3
"""Check the numbers in a SparringXPLimit testing log.

usage: check_log.py RE_Kenshi_log.txt [...]    ("-" reads standard input)

Recomputes every logged XP call from its inputs. The rules are written out again
here rather than shared with the plugin. Exit status: 0 all correct, 1 a wrong
number, 2 nothing to check.
"""
import collections
import json
import sys

WEAPONS = {"katanas", "sabres", "hackers", "heavy_weapons", "blunt", "polearms",
           "weapons"}
COMBAT = {"melee_attack", "melee_defence", "dodge", "martial_arts"}
ATTACKING = WEAPONS | {"melee_attack", "martial_arts"}
DEFENDING = {"melee_defence", "dodge"}
ATTRIBUTES = {"strength", "dexterity", "toughness", "perception"}
RANGED = {"crossbows", "turrets"}
COVERED = ATTRIBUTES | COMBAT | WEAPONS | RANGED  # nothing else may be logged

# the game stores stats as 32-bit floats; one step near 101 is about 8e-6
TOLERANCE = 2e-5


def close(a, b):
    return abs(a - b) <= TOLERANCE


def opposing(stat, unarmed, shot, vs_dodge):
    if shot and stat in COMBAT | WEAPONS:
        return shot
    if stat in ("crossbows", "turrets") and vs_dodge:
        return "dodge"
    if stat in ATTACKING:
        return "martial_arts" if unarmed else "melee_defence"
    if stat in DEFENDING:
        return "martial_arts" if unarmed else "melee_attack"
    return stat


def expected_kept(before, game, cap):
    if game <= before:
        return game
    if cap <= 0 or before >= cap:
        return before
    return min(before + (game - before) * (cap - before) / cap, cap)


def switch_for(stat):
    if stat in ATTRIBUTES:
        return "limitAttributes"
    if stat in COMBAT:
        return "limitCombat"
    if stat in RANGED:
        return "limitRanged"
    return "limitWeapons"


def problems(r, settings):
    """Everything wrong with one call record, given the settings in force."""
    if r["stat"] not in COVERED:
        return ["%s is not a covered stat" % r["stat"]]
    wrong = []
    if settings is None:
        wrong.append("no settings record before this call")
    else:
        switch = switch_for(r["stat"])
        if r["on"] != settings[switch]:
            wrong.append("on=%s, but %s=%s" % (r["on"], switch, settings[switch]))
        for key in ("ratio", "max"):
            if not close(r[key], settings[key]):
                wrong.append("%s %s, but the setting is %s" % (key, r[key], settings[key]))
    if r["partner"] is None:
        if not close(r["kept"], r["game"]):
            wrong.append("not sparring, but kept %s != game %s" % (r["kept"], r["game"]))
        return wrong

    shot = r.get("shot")
    if shot and shot not in ("crossbows", "turrets"):
        wrong.append("unexpected shot %s" % shot)
    vs_dodge = settings is not None and settings.get("kepRangedDodge", False)
    against = opposing(r["stat"], r["unarmed"], shot, vs_dodge)
    if r["against"] != against:
        wrong.append("compared against %s, expected %s" % (r["against"], against))
    cap = min(r["ratio"] * max(r["before"], r["theirs"]), r["max"])
    if not close(r["cap"], cap):
        wrong.append("cap %s, expected %.9g" % (r["cap"], cap))
    kept = expected_kept(r["before"], r["game"], cap) if r["on"] else r["game"]
    if not close(r["kept"], kept):
        wrong.append("kept %s, expected %.9g" % (r["kept"], kept))
    return wrong


def outcome(r):
    if r["partner"] is None:
        return "not sparring"
    if not r["on"]:
        return "switched off"
    if r["game"] <= r["before"]:
        return "loss"
    return "blocked" if r["kept"] <= r["before"] else "reduced"


def main(paths):
    if not paths:
        print(__doc__)
        return 2
    calls = failures = 0
    seen = collections.Counter()
    unhooked = collections.Counter()
    shots = collections.Counter()
    fired = collections.Counter()
    for path in paths:
        settings = None  # each log starts with its own
        stream = sys.stdin if path == "-" else open(path, encoding="utf-8", errors="replace")
        for number, line in enumerate(stream, 1):
            start = line.find("SXL {")
            if start < 0:
                continue
            try:
                r = json.loads(line[start + 4:])
                if r["type"] == "settings":
                    changed = ["%s=%s" % (k, r[k]) for k in r
                               if k != "type" and (settings is None or r[k] != settings.get(k))]
                    print("settings %s:%d: %s" % (path, number, " ".join(changed)))
                    settings = r
                    continue
                if r["type"] == "dodge":
                    print("dodge %s:%d: %s" % (path, number, line[start + 4:].strip()))
                    continue
                if r["type"] == "shot":
                    shots[(r["stat"], "aimed" if r["aim"] == r["hit"] else "stray",
                           r["onPurpose"])] += 1
                    continue
                if r["type"] == "fired":
                    fired[(r["stat"], r["target"] is not None)] += 1
                    continue
                if r["type"] == "unhooked":
                    if r["stat"] not in COVERED:
                        raise ValueError("%s is not a covered stat" % r["stat"])
                    unhooked[r["stat"]] += 1
                    continue
                wrong = problems(r, settings)
                calls += 1
                seen[(r["stat"], r.get("against", "-"), outcome(r))] += 1
            except (ValueError, KeyError, TypeError) as error:
                wrong = ["unreadable record: %r" % error]
            for message in wrong:
                failures += 1
                print("FAIL %s:%d: %s\n     %s" % (path, number, message, line[start:].strip()))

    if seen:
        print("%-20s %-16s %-13s %s" % ("stat", "against", "outcome", "calls"))
        for key in sorted(seen):
            print("%-20s %-16s %-13s %d" % (key + (seen[key],)))
    for key in sorted(shots):
        print("shots: %s, %s, onPurpose=%s: %d" % (key + (shots[key],)))
    for key in sorted(fired):
        print("fired: %s, at a character=%s: %d" % (key + (fired[key],)))
    for stat in sorted(unhooked):
        print("note: %d unhooked change(s) to %s" % (unhooked[stat], stat))
    print("%d calls checked, %d failures" % (calls, failures))
    if failures:
        return 1
    return 0 if calls else 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
