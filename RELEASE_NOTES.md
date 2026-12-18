# Melee Splash 1.4.8

- Fix splash capture for melee skills that prepare their own physical, shield
  or kick damage before target defenses are applied.
- Use the skill actually executed by the game. Out-of-mana fallback attacks
  use normal-attack settings instead of inheriting the rejected skill's
  percentage or radius. Successful casts still work after spending their last mana.
- Preserve prepared critical damage, conversions and skill adjustments without
  applying them twice. Existing ordinary-hit capture remains available.
- Correct startup/status versions and add `preparedCaptures` to the status command.

## Compatibility and upgrade

Windows x64; D2RLoader **1.4.1-beta / Plugin ABI 5**. Built with pinned
PluginSDK 0.5.0. Native byte/layout validation remains enabled.

With the game closed, replace `mods/<ModName>/d2rloader/plugins/d2rl-melee-splash.dll`.
Keep your existing TOML and mod files. The DLL generates default configuration
on first setup; no completed-install token or testing configuration is bundled.

## First installation and copyrighted base data

If a target file is absent from the mod, extract the original from your own
Diablo II: Resurrected CASC using **Ladik's Casc Viewer**. Blizzard's base data
is copyrighted and is not included in the plugin. Place extracted files under
`mods/<ModName>/d2rloader/plugins/basefiles-and-backups/basefiles/`, with these
paths relative to CASC's `data/` directory:

- `global/excel/itemstatcost.txt`
- `global/excel/properties.txt`
- `global/excel/magicsuffix.txt`
- `local/lng/strings/item-modifiers.json`
- `local/lng/strings/item-nameaffixes.json`

Existing loose mod files take precedence. Setup backs up changed files and
records completion only after success. **After first-run setup edits files,
exit and restart D2RLoader with the same mod** so the game loads the new data.

## Validation

Release x64 build; twelve standalone capture/identity test groups passed.
The out-of-mana fallback fix was confirmed in-game. See the included hook
inventory for compatibility scope and audit limitations.
