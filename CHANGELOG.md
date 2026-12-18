# Changelog

## 1.4.8 — 2026-12-18

- Resolve splash settings from the skill the game actually executes, including
  normal attacks substituted for rejected or unaffordable skill requests.
- Remove remembered input substitution and its two native input hooks.
- Keep successful casts eligible after spending their last mana; fallback
  normal attacks use only their own splash settings or item stat.

## 1.4.7 — local testing build

- Capture melee skills that prepare their own damage, including shield and
  kick attacks, before target defenses are applied.
- Preserve native critical damage, conversions and skill damage adjustments
  on prepared packets without applying them twice.
- Add `preparedCaptures` to the `melee-splash` status command.

## 1.4.6 — local testing build

- Correct startup/status versions using the same version definition as DLL
  metadata.

## 1.4.5

- Restore splash with D2RLoader 1.4.1's native event changes while preserving
  the loader's duplicate-proc fix.

## 1.4.0

- Fill missing first-run files from the shared basefiles folder, preferring the mod's loose files and leaving supplied originals unchanged.
- Store installer backups under the shared plugin backup layout and list newly created files in `created-files.txt`.
- Remove per-hit debug logging while retaining the status command and verified stat IDs.

## 1.3.9

- Resolve `item_melee_splash` by name in loaded Classic, Lord of Destruction and Reign of the Warlock tables, allowing mod-specific stat IDs.
- Disable detailed combat logging by default to avoid hitches during multi-target splash.
- Check all five setup inputs before editing; back up changed files, roll back failures and reuse existing splash rows and settings.

## 0.3.7 - 2026-11-08

- Reissue 0.3.6 as an optimized Release build with the static Release runtime; gameplay and native hook sites are unchanged.

## 0.3.6 - 2026-11-08

- Add `skill_mode = "additive"`: configured skill percentages add to the summed item splash stat.
- Keep `all` as the default and retain whitelist mode; accept mode names without case sensitivity.

## 0.3.5 - 2026-11-08

- Configure fixed splash percentages or a whitelist by skill name or numeric ID.
- Configure separate normal and exceptional/elite weapon radii, with per-skill overrides.
- Include commented Whirlwind, Bash and radius examples in the generated TOML.
- Resolve skill-specific settings through native skill-input hooks in this historical version; 1.4.8 replaces those hooks with the executing-skill getter.

## 0.3.1

- Create missing first-run target files from player-supplied base data, backing up existing mod files.
- Prefer unused stat/property IDs 398 and 314 and add splash strings and charm suffixes: 1-3% small, 2-6% large and 3-9% grand charms.
- Leave item-assignment tables unchanged and require a restart after first-run data changes.
