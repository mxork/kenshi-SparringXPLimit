# Sparring XP Limit

An [RE_Kenshi](https://github.com/BFrizzleFoShizzle/RE_Kenshi) plugin that limits
the XP your characters gain from sparring each other, so that sparring helps a
weaker character catch up without becoming an endless way to train. The max trainable level
is limited by the strongest *unmodified* skill level of the participants (configurable in settings).

It is a companion to the [Sparring 切磋](https://steamcommunity.com/sharedfiles/filedetails/?id=3776308916)
mod. No affiliation.

Somewhat inspired by my apprecation for and disappointment with [Partner Training Mat](https://steamcommunity.com/sharedfiles/filedetails/?id=3772196462). Characters actually sparring is just cooler then a training machine.

Written with Claude.

## Requirements

- Kenshi (tested on 1.0.65)
- [RE_Kenshi](https://github.com/BFrizzleFoShizzle/RE_Kenshi) (tested with 0.3.5)
- [Sparring 切磋](https://steamcommunity.com/sharedfiles/filedetails/?id=3776308916)

## XP rate

The limit is applied to each stat separately, every time XP is awarded.

**1. The cap** for a stat depends on the two characters fighting:

    cap = min(ratio × higher of the two unmodified skill levels, 101)

`ratio` is the slider in the settings window, from 0x to 2x (default 1x). 101 is
the vanilla maximum skill.

**2. The gain** you keep shrinks as the stat approaches the cap:

    kept XP = normal XP × (cap − current) / cap

A gain never goes past the cap. At or above the cap you gain nothing, and no stat
is ever lowered.

For example, at 1x with a partner whose skill is 40:

| Your skill | XP you keep |
|---|---|
| 0 | 100% |
| 10 | 75% |
| 20 | 50% |
| 30 | 25% |
| 40 or higher | 0% |

So at 1x, whoever leads in a stat gains nothing in it, and the other character
slows down while catching up.

**Ratios above 1x** let the leader train too. The cap is then measured from the
leader's own skill and rises with it, so at 1.5x the leader keeps a third of
their XP all the way until the cap reaches 101. A ratio of 0x blocks all
limited XP.

This applies on top of Kenshi's own slowdown for high skills.

### What is not limited

- Precision shooting, crossbows, turrets and perception, so that stray bolts
  between your characters are unaffected
- First aid (medic skills)
- Anything gained while not attacking another player character

## Settings

Open the game's options, go to the **MODS** tab and click **Sparring XP settings**.
You can turn the limit on or off, set the cap ratio, and turn on logging of stat
changes to `RE_Kenshi_log.txt`.

Settings are saved to `settings.ini` in the mod folder. If another mod raises the
maximum skill, set `maxSkill` in that file.

## Known limitations

- The limit applies to **any** fight between two player characters, including
  fights not started by the Sparring mod.
- A stray bolt that hits a character during a melee spar may still have its
  non-ranged XP, such as toughness, limited.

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

## License

[GPLv3](LICENSE), as required by KenshiLib.
