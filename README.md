# Sparring XP Limit

An [RE_Kenshi](https://github.com/BFrizzleFoShizzle/RE_Kenshi) plugin that limits
the XP your characters gain from sparring each other, so that sparring helps a
weaker character catch up without becoming an endless way to train.

How high you can train is limited by your own skill or your partner's opposing skill, whichever is higher, using *unmodified* levels (the ratio is configurable in settings).

It is a companion to the [Sparring 切磋](https://steamcommunity.com/sharedfiles/filedetails/?id=3776308916)
mod. No affiliation. Or use [Sparring Redux](https://steamcommunity.com/sharedfiles/filedetails/?id=3848953368), my
drop-in replacement for that mod, which adds group spars and ranged sparring. Use one sparring mod or the other, not both.

Somewhat inspired by my appreciation for and disappointment with [Partner Training Mat](https://steamcommunity.com/sharedfiles/filedetails/?id=3772196462). Characters actually sparring is just cooler than a training machine.

Written with Claude.

[Sparring XP Limit on the Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3848240741)

## Requirements

- Kenshi (tested on 1.0.65)
- [RE_Kenshi](https://github.com/BFrizzleFoShizzle/RE_Kenshi) (tested with 0.3.5)
- [Sparring 切磋](https://steamcommunity.com/sharedfiles/filedetails/?id=3776308916) or [Sparring Redux](https://steamcommunity.com/sharedfiles/filedetails/?id=3848953368)

## XP rate

The limit is applied to each stat separately, every time XP is awarded.

**1. The cap** for a stat depends on your skill and your partner's *opposing*
skill:

    cap = min(ratio × higher of (your skill, partner's opposing skill), 101)

Which skill opposes yours follows Kenshi's
[stronger opponent logic](https://kenshi.wiki/stronger-opponent-logic):

| Your stat | Partner armed | Partner unarmed |
|---|---|---|
| Melee attack, weapon skills, martial arts | Melee defence | Martial arts |
| Melee defence, dodge | Melee attack | Martial arts |
| Strength, dexterity, toughness, perception | The same stat | The same stat |
| Crossbows, turrets | The same stat | The same stat |

Crossbows and turrets are measured against your partner's dodge instead if the
Kenshi Extension Plugin is installed with Combat Expansion on, which lets
characters dodge bolts. This is automatic, but that option is only checked when
Kenshi starts and when a save is loaded: load a save after changing it.
Perception is always opposed by perception.

All levels are unmodified: equipment, encumbrance and weather are ignored.

`ratio` is the slider in the settings window, from 0x to 2x (default 1x). 101 is
the vanilla maximum skill.

**2. The gain** you keep shrinks as the stat approaches the cap:

    kept XP = normal XP × (cap − current) / cap

A gain never goes past the cap. At or above the cap you gain nothing, and no stat
is ever lowered.

For example, at 1x with a partner whose opposing skill is 40:

| Your skill | XP you keep |
|---|---|
| 0 | 100% |
| 10 | 75% |
| 20 | 50% |
| 30 | 25% |
| 40 or higher | 0% |

So at 1x, a stat that has reached the partner's opposing skill gains nothing, and
a stat behind it slows down while catching up.

**Ratios above 1x** let the leader train too. When your skill is the higher one,
the cap is measured from it and rises with it, so at 1.5x you keep a third of
your XP all the way until the cap reaches 101. A ratio of 0x blocks all
limited XP.

This applies on top of Kenshi's own slowdown for high skills.

### What is not limited

Only attributes (strength, dexterity, toughness, perception), combat skills (melee attack,
melee defence, dodge, martial arts), weapon skills and ranged skills (crossbows,
turrets) are limited. Any other skill, or anything gained while not
attacking another player character, is not limited.

Precision shooting is never limited. Note that hitting a sparring partner, even by
accident, does not level precision shooting. Partners count as enemies during a
spar.

## Settings

Open the game's options, go to the **MODS** tab and click **Sparring XP settings**.
There you can:

- limit each group of stats separately (all on by default), grouped as on the
  character stats panel:
  - attributes: strength, dexterity, toughness, perception
  - combat skills: melee attack, melee defence, dodge, martial arts
  - weapon skills
  - ranged skills: crossbows, turrets
- set the cap ratio
- turn on logging of stat changes to `RE_Kenshi_log.txt`, for testing

Settings are saved to `settings.ini` in the mod folder. If another mod raises the
maximum skill, set `maxSkill` in that file.

## Known limitations

- The limit applies to **any** fight between two player characters, including
  fights not started by the Sparring mod.
- A stray bolt from a real fight does not limit anyone's XP for the shot or the
  hit. XP from getting back up afterwards goes by whoever the character is
  fighting then.

## Installing manually

Build the plugin, copy the contents of `mod/` to `Kenshi/mods/SparringXPLimit/`
and enable the mod in the launcher.

## Building

`./build.sh` builds on Linux with the Visual C++ 2010 x64 compiler running under
Wine, and copies the DLL into `mod/`. It expects a toolchain directory
(default `~/.local/share/kenshi-toolchain`, override with `TOOLCHAIN=`):

- `msroot/`: the VC++ 2010 compiler, headers and libraries unpacked from the
  Windows SDK 7.1
- `deps/`: [KenshiLib_Examples_deps](https://github.com/BFrizzleFoShizzle/KenshiLib_Examples_deps),
  providing [KenshiLib](https://github.com/BFrizzleFoShizzle/KenshiLib) and Boost 1.60.0
- `wineprefix/`: a Wine prefix for the compiler

The limit math has a test that needs no game files:

    g++ -std=c++98 tests/test_limit.cpp -o /tmp/test_limit && /tmp/test_limit

To check the limit in game, turn on logging in the settings window, spar, then
check every logged XP award (needs Python 3):

    python3 tests/check_log.py path/to/RE_Kenshi_log.txt

The log is overwritten each time the game starts. The checker can be tried
without the game on sample lines:

    g++ -std=c++98 tests/sample_log.cpp -o /tmp/sample_log && /tmp/sample_log | python3 tests/check_log.py -

## License

[GPLv3](LICENSE), as required by KenshiLib.
