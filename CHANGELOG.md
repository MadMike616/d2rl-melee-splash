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

Older release notes are retained in the versioned `RELEASE_NOTES_*.md` files.
