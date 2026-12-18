# D2R Melee Splash

Current release: **1.4.8**. Windows x64; **D2RLoader 1.4.1-beta / Plugin ABI 5**. Built with PluginSDK 0.5.0, pinned to `8d6bf3633554800f0f870d9ae84fc1935ce223a3`. Existing native byte/layout validation remains enabled.

D2RLoader plugin that adds configurable melee splash damage to Diablo II: Resurrected. The `meleesplash` item stat is additive: values on charms and equipped items sum together, up to a total of 1000%.

## What it does

- A successful supported melee hit applies a scaled copy of that hit to nearby monsters. The primary hit must hit a monster; misses do not splash.
- Splash copies the primary hit's damage packet, including supported physical-to-element conversions. Berserk's converted physical damage is applied as magic damage; separately added elemental damage retains its type.
- The plugin disables the game's legacy splash callback and uses a 0% base value, so the `meleesplash` item stat controls the total.
- The default radius is configurable separately for normal weapons and exceptional/elite weapons; individual skills can override it in the plugin TOML.
- Skill-specific splash percentages can be configured in the plugin TOML with `all`, `additive`, or `whitelist` mode.
- Prepared skill damage is captured before target defenses, including skills that calculate physical, shield or kick damage outside the ordinary attack path. Prepared packets retain native critical damage and elemental conversions; ordinary captures retain independent secondary critical rolls.
- The plugin supports normal attacks and eligible melee skills. Unsupported executable layouts fail closed without installing hooks.

## Install

Download the DLL from [GitHub Releases](https://github.com/MadMike616/d2rl-melee-splash/releases).
The install steps below apply to v1.4.0 and later.

You need D2RLoader with Plugin ABI 5 support and an unpacked, writable mod.
The native compatibility profile is D2R 3.4.95032 with D2RLoader 1.4.1-beta.
In the standard layout, the mod's loose data is under
`mods/<ModName>/<ModName>.mpq/data/`, where `<ModName>.mpq` is a directory.

1. Keep the mod's existing loose copies of the five files below. For
   any missing files, use Ladik's Casc Viewer to extract the originals
   from your own game's CASC. Place them in the shared folder
   `mods/<ModName>/d2rloader/plugins/basefiles-and-backups/basefiles/`.
   Keep the paths below relative to the extracted `data/` directory.
   Blizzard's base data is copyrighted and is not bundled with the DLL.
2. With the game closed, copy `d2rl-melee-splash.dll` to
   `mods/<ModName>/d2rloader/plugins/`. Start D2RLoader with that mod selected.
3. Look for **first-run install complete** in
   `mods/<ModName>/d2rloader/logs/d2rl-melee-splash.log`. Exit and restart
   D2RLoader with the same mod so the game loads the changed files.
   Splash becomes active on that next launch.

| Folder under `basefiles/` | Required files |
| --- | --- |
| `global/excel/` | `itemstatcost.txt`, `properties.txt`, `magicsuffix.txt` |
| `local/lng/strings/` | `item-modifiers.json`, `item-nameaffixes.json` |

For example, `data/global/excel/itemstatcost.txt` from CASC goes in
`basefiles/global/excel/itemstatcost.txt`. The installer prefers the
mod's loose copy of each file and uses the shared copy only to create a
missing file. It leaves the shared originals untouched. If a required
file is missing in both places, setup reports both paths and stops
before editing the mod. If you have files in the old
`d2rloader/config/d2rl-melee-splash/base/` folder, copy any still needed
into the matching folders under the new `basefiles/` directory.

The DLL contains the rows and translations it merges. It prefers stat ID
398 and property ID 314 and selects unused IDs when those are taken. It
checks the mod's loose localization files before assigning string IDs.
When adding table rows, setup matches columns by exact name. If either
header is invalid or a populated template column is missing in the mod,
setup logs the table and column and stops before changing the mod files.
New rows set `*Creator` to `MadMike` when that column exists.
The charm suffixes roll 1–3% on small charms, 2–6% on large charms, and
3–9% on grand charms. Mod authors can assign `meleesplash` to other
items in their own item tables.

The installer backs up each existing file it changes under
`mods/<ModName>/d2rloader/plugins/basefiles-and-backups/backups/d2rl-melee-splash/<timestamp>/`
before writing. A `created-files.txt` in that backup lists any new files.
If a write fails, setup restores prior edits and removes any files created
during that attempt. It shares an install lock with The Unruned Oath and
Quest Reward Reset 1.0.24 or later.

To upgrade, close the game, replace the DLL, and start D2RLoader with the
same mod. The plugin recognizes existing or manually staged splash data
and keeps its IDs, custom rows, strings, and TOML settings. A restart is
only required if the installer reports that it changed the mod files.
A completion token in `[installation]` skips completed setup on later
launches. If mod files are replaced after setup, set `complete = false`
to recheck and repair the installation. On each data table load the DLL verifies `item_melee_splash` by name in the compiled tables for
Classic, LoD, and Reign of the Warlock. If it cannot verify the stat for
the character's game mode, item splash is disabled for that mode.
Fixed skill values can still apply.

To uninstall the data, first remove splash items from characters and
stashes that will continue to use the mod. With the game closed, remove
the DLL and restore the affected files from the install backup, merging
any later mod edits you want to keep. Remove files listed in
`created-files.txt` if present. Backups from older installations remain
under `d2rloader/backups/d2rl-melee-splash/`; some contain a
`created-from-casc-base.txt` list instead.

## Skill-specific splash settings

The same `d2rloader/config/d2rl-melee-splash.toml` file can assign a fixed splash percentage to individual skills. Use the internal skill name from the active mod's `Skills.txt` `skill` column, or its numeric `*Id`:

```toml
[melee_splash]
skill_mode = "all" # "all", "additive", or "whitelist"
normal_weapon_radius_tiles = 4
exceptional_elite_weapon_radius_tiles = 5

[melee_splash.skills]
Whirlwind = 100
Bash = 100
"Left Hand Swing" = 50 # Quote names that contain spaces
# 151 = 100 # Numeric alternative to Whirlwind above; use one key per skill

[melee_splash.skill_radius_tiles]
Whirlwind = 8 # This skill uses an 8-tile radius with either weapon tier
Bash = 8
```

Skill names are case-insensitive and resolve from the active mod's `Skills.txt` `skill` column. If `Skills.txt` is absent, the plugin checks D2RLoader's compiled mod data. Numeric `*Id` keys remain available when no skill table can be found.

The `skill_mode` value is case-insensitive.

In `all` mode, eligible melee skills use the summed item `meleesplash` stat unless they have a row; a listed skill uses exactly its row's percentage and ignores the item stat. In `additive` mode, every eligible melee skill uses the summed item stat, and a listed skill adds its row's percentage on top. For example, 25% from items plus `Whirlwind = 8` produces 33% splash for Whirlwind. In `whitelist` mode, only skills with rows in `[melee_splash.skills]` splash, each using exactly its row's percentage and ignoring the item stat. Values can be 0–1000; 0 adds nothing in `additive`, disables the listed skill in `all`, and yields no splash for that skill in `whitelist`.

`normal_weapon_radius_tiles` and `exceptional_elite_weapon_radius_tiles` set the default radius by weapon tier (defaults: 4 and 5 tiles). A skill listed under `[melee_splash.skill_radius_tiles]` uses that radius instead of either weapon-tier default. Radius values can be 0–32767 tiles. Radius entries only change the radius: they do not enable a skill or add it to the whitelist. To whitelist a skill, also add its fixed splash percentage under `[melee_splash.skills]`.

Overrides follow the skill the game actually executes. If a skill request falls back to a normal attack (for example, because mana is insufficient), it uses the `Attack` row or the ordinary item total instead of the requested skill's percentage and radius. In `all` mode, set `Attack = 0` in `[melee_splash.skills]` to disable normal-attack splash explicitly. Successful skills remain eligible after spending their last mana.

The plugin reads these settings when it loads. Restart D2RLoader after editing the TOML file.

The first-run TOML uses `skill_mode = "all"` by default. It includes commented Whirlwind and Bash examples under `[melee_splash.skills]` for trying any of the three modes, plus commented 8-tile per-skill radius examples.

## Diagnostics

The `melee-splash` status command reports counters, hook state, and
verified stat IDs. The plugin log records setup results, startup status,
and compatibility warnings.
Startup and status messages use the same version definition as the loader
metadata and Windows file/product versions. The `preparedCaptures` counter reports
hits captured through the prepared skill path; `secondaryHits` counts actual
splash targets. Comparing these counters before and after a skill is more
reliable than judging native area effects visually.

## Build

See [BUILD.md](BUILD.md) for the pinned SDK, prerequisites and complete CMake
Release configure/build/test/package commands. The maintained Windows x64
preset uses Ninja, MSVC C++20, Release optimization and the static Release
runtime. Build, dependency and generated output stay outside the source tree.

## Third-party source

The native damage-packet capture and secondary-hit implementation adapts RuffnecKk's `MeleeSplash` source, with explicit permission from the original coder. Earlier skill-input signatures and the retained read-only table witnesses were verified against RuffDood's D2RLoader Suite. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for both attributions and the applicable license notice.


## Installation completion

After successful first-run setup, the plugin records a completion token in its TOML configuration. Later launches skip that completed setup and preserve existing files and settings. Failed setup remains retryable.

An existing legacy completion marker is validated and upgraded once. The token also preserves the installed splash stat ID.

To rerun setup intentionally, close the game and set `complete = false` in the relevant token section (`[installation]` by default).


## Validation

Twelve standalone test groups exercise the production capture and secondary-hit
code, including the verified native executing-skill getter against fake skill
lists, prepared damage, criticals, conversions, defenses and rejected requests.
The out-of-mana fallback fix was also confirmed in-game. See
[HOOK_INVENTORY.md](HOOK_INVENTORY.md) for native compatibility and audit scope.

## Optional redistribution credit

If you redistribute this plugin or a modified version, credit to **MadMike** in your README or release description is appreciated. This credit is optional under the MIT License and is not an additional license condition. MIT's copyright and license notice requirements still apply.

## Changelog

See [CHANGELOG.md](CHANGELOG.md) for release history.
