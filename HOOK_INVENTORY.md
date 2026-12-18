# Hook Inventory — D2R Melee Splash

## Plugin metadata

| Field | Value |
|---|---|
| Plugin name | Melee Splash |
| Plugin ID | d2rl-melee-splash |
| Release version | 1.4.8 |
| Inventory updated | 2026-12-18 |
| Source revision | v1.4.8 release source |
| D2R build(s) audited | D2R 3.4.95032 / D2RLoader 1.4.1-beta; native inspection and in-game fallback confirmation |
| D2RLoader SDK / Plugin ABI | SDK 0.5.0, ABI 5 |
| Audit status | Partial |

## Scope and method

Inspected src/plugin.cpp, src/pre_conversion.asm, src/stat_lookup.cpp and the installer. Current source owns ten inline detours and nine CALL patches (19 sites, with five source-roll patches conditional). The trace-only EventFunc15/EventFunc16 hooks and the obsolete skill-input hooks are removed. Runtime stat lookup and executing-skill lookup are read-only.

Addresses are hexadecimal RVAs relative to the D2R executable module base. Native mutations require expected instruction bytes and structural witnesses. Inline hooks use SDK InstallInlineHook; call-site redirects encode a rel32 CALL to a nearby relay through expected-byte-checked PatchBytes. Physical-conversion and source-roll patches are conditional on configuration. Executing-skill lookup verifies the wrapper at RVA 0x34BA40, its list-slot accessor at RVA 0x33E090 and the record-ID accessor at RVA 0x33E080 before any mutation.

## Hook sites

| Site ID | Type | Target | Address / identifier | Operation | Guard / validation | Source reference | Notes |
|---|---|---|---|---|---|---|---|
| H-01 | Inline | FillDamageValues | RVA 0x44C030 | InstallInlineHook to HookFill | FillExpected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-02 | Inline | AllocateCombatRecord | RVA 0x4507B0 | InstallInlineHook to HookAllocate | AllocateExpected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-03 | Inline | ConsumeCombatRecord | RVA 0x44B2B0 | InstallInlineHook to HookConsume | ConsumeExpected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-04 | Inline | ExecuteEvents | RVA 0x44CE80 | InstallInlineHook to HookExecute | ExecuteExpected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-05 | Inline | EventFunc7 | RVA 0x583E00 | InstallInlineHook to HookEvent7 | Event7Expected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-06 | Inline | EventFunc9 | RVA 0x583400 | InstallInlineHook to HookEvent9 | Event9Expected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-07 | Inline | EventFunc14 | RVA 0x583580 | InstallInlineHook to HookEvent14 | Event14Expected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-10 | Inline | EventFunc19 | RVA 0x5849D0 | InstallInlineHook to HookEvent19 | Event19Expected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-11 | Inline | EventFunc20 | RVA 0x583B30 | InstallInlineHook to HookEvent20 | Event20Expected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Same entry also hooked by RuffDood Cast Triggers in the current workspace inventory. |
| H-12 | Inline | EventFunc21 | RVA 0x5837F0 | InstallInlineHook to HookEvent21 | Event21Expected bytes checked before mutation and by the SDK hook install | src/plugin.cpp — ValidateOwnedSites / InstallHooks | Installed when plugin is enabled. |
| H-15 | CALL | Pre-critical damage capture | RVA 0x44C2AC | PatchBytes writes rel32 CALL to relay slot 0 | PreCriticalContextExpected and PreCriticalCallExpected checked before mutation | src/plugin.cpp — ValidateOwnedSites / InstallHooks / PatchCallToRelay | Installed when plugin is enabled. |
| H-16 | CALL | Pre-Event3 capture | RVA 0x44CB9E | PatchBytes writes rel32 CALL to relay slot 1 | Complete surrounding context and five loader NOPs checked before mutation; observer returns without replaying the removed event | src/plugin.cpp — ValidateOwnedSites / InstallHooks / PatchCallToRelay | Installed when plugin is enabled. |
| H-17 | CALL | Pre-conversion capture | RVA 0x44CBA3 | PatchBytes writes rel32 CALL to MeleeSplashPreConversionRelay | PreConversionExpected context checked before mutation; patch extent is 8 bytes | src/plugin.cpp / src/pre_conversion.asm — ValidateExtensionSites / InstallHooks | Conditional: physical conversion is enabled by default settings, or a skill override requests weapon-source capture. Relay preserves state and replays the displaced MOVZX. |
| H-18 | CALL | Elemental source roll 1 | RVA 0x44C611 | PatchBytes writes rel32 CALL to HookSourceRoll relay | SourceRollContexts[0] checked before mutation | src/plugin.cpp — ValidateExtensionSites / InstallHooks / SourceRollCalls | Conditional: a skill override requests weapon-source-only capture. |
| H-19 | CALL | Elemental source roll 2 | RVA 0x44C679 | PatchBytes writes rel32 CALL to HookSourceRoll relay | SourceRollContexts[1] checked before mutation | src/plugin.cpp — ValidateExtensionSites / InstallHooks / SourceRollCalls | Conditional: a skill override requests weapon-source-only capture. |
| H-20 | CALL | Elemental source roll 3 | RVA 0x44C6E1 | PatchBytes writes rel32 CALL to HookSourceRoll relay | SourceRollContexts[2] checked before mutation | src/plugin.cpp — ValidateExtensionSites / InstallHooks / SourceRollCalls | Conditional: a skill override requests weapon-source-only capture. |
| H-21 | CALL | Elemental source roll 4 | RVA 0x44C749 | PatchBytes writes rel32 CALL to HookSourceRoll relay | SourceRollContexts[3] checked before mutation | src/plugin.cpp — ValidateExtensionSites / InstallHooks / SourceRollCalls | Conditional: a skill override requests weapon-source-only capture. |
| H-22 | CALL | Poison source roll | RVA 0x44CA47 | PatchBytes writes rel32 CALL to HookSourceRoll relay | PoisonRollContext checked before mutation | src/plugin.cpp — ValidateExtensionSites / InstallHooks / SourceRollCalls | Conditional: a skill override requests weapon-source-only capture. |
| H-23 | CALL | Queued melee before target defenses | RVA 0x44B6AC | PatchBytes writes rel32 CALL to HookQueuedMeleeBeforeDefense through relay slot 8 | Full 84-byte queue context at RVA 0x44B65D and original five-byte CALL checked before mutation | src/plugin.cpp — QueuedMeleeContextExpected / ValidateOwnedSites / InstallHooks | Captures prepared offensive packets immediately before the original CalculateTotalDamage call, which still executes exactly once. |

## Known collision overlaps

| Other plugin | Shared target | Relationship | Evidence / notes |
|---|---|---|---|
| RuffDood Cast Triggers | EventFunc20, RVA 0x583B30 | Same inline entry | Source directory plugins/cast-triggers; listed in the workspace aggregate inventory. |

## Audit notes

Compared with v1.4.5, H-23 adds prepared offensive capture before the original
CalculateTotalDamage call. H-13/H-14 input detours are removed, along with the
remembered-input cache. The remaining interception sites, byte contracts and
assembly adapter are unchanged. The native executing-skill getter at RVA
0x34BA40 reads the skill-list +0x18 slot; the old RVA 0x34B720 returned the first
learned skill and is no longer used. Getter/list/record witnesses are read-only
validation sites, as are the stat-table accessor/linker witnesses. No vtable or
OS input/message hooks are present.

The 84-byte queue context and the executing-skill witnesses were compared
against the retained D2R 3.4.95032 / loader 1.4.1 code. Runtime byte/layout
validation remains authoritative; this audit does not establish other builds.
Twelve standalone groups exercise production capture and secondary-hit code
with fake units/native services. The verified getter body is executed against
skill lists with differing learned, selected and executing skills. The author
confirmed the out-of-mana fallback fix in-game; an exhaustive per-class skill,
multiplayer and lifecycle matrix was not recorded. Audit status remains Partial.

Optimization review retained collection-local membership hints and removed the
input cache lock and its two detours. No additional worthwhile runtime change
was identified for this release. User-facing startup/errors and the status
command remain; no temporary per-hit diagnostic traces are shipped.
