// Standalone Windows tests of the production capture and secondary-hit code.
// No game is launched, attached to, patched or required by this executable.
#include <cstdint>
namespace { std::int32_t TestBoundStatId = -1; }
#include "../src/plugin.cpp"
#include <iostream>
#include <stdexcept>

namespace RuffnecKk::MeleeSplash {
auto FindActiveModRootPath(const D2RL::PluginContext*) noexcept -> std::filesystem::path { return {}; }
auto RunFirstRunInstall(const D2RL::PluginContext*) noexcept -> FirstRunResult { return {}; }
bool RegisterMeleeSplashStatLookup(const D2RL::PluginContext*, std::int32_t) noexcept { return false; }
void ClearMeleeSplashStatBindings() noexcept {}
std::int32_t MeleeSplashStatIdForUnit(const void*) noexcept { return TestBoundStatId; }
std::int32_t VerifiedMeleeSplashStatId(std::size_t) noexcept { return TestBoundStatId; }
}
extern "C" void MeleeSplashPreConversionRelay() {}

namespace {
using namespace RuffnecKk::MeleeSplash;
#define CHECK(expression) do { if (!(expression)) throw std::runtime_error(#expression); } while (false)

using Packet = std::array<std::byte, DamageSize>;
struct FakeUnit { alignas(16) std::array<std::byte, 0x1C0> bytes{}; };
FakeUnit Attacker, Primary, Secondary;
std::array<std::byte, 8> SkillRecord{};
void* SkillNode = SkillRecord.data();
std::array<std::byte, 8> NormalSkillRecord{};
void* NormalSkillNode = NormalSkillRecord.data();
std::array<std::byte, 0x20> SkillList{};
GetUnitPointerFn NativeUsedSkillGetter{};
int Game{};
int ItemSplash{}, CriticalChance{}, PrimaryCalculations{}, SecondaryCalculations{};
int Executions{}, Finalizations{}, RngCalls{}, PrimaryDivisor{2}, SecondaryDivisor{2};
Packet LastSecondary{};
NativeSeedPair Seed{};

void* __fastcall FakeCopy(void* destination, const void* source) noexcept {
    std::memcpy(destination, source, DamageSize);
    const auto capacity = Read<std::uint64_t>(source, DamagePoisonVectorCapacityOffset);
    if ((capacity >> 63) != 0) {
        Write(destination, DamagePoisonVectorOffset,
            reinterpret_cast<PoisonEntry*>(static_cast<std::byte*>(destination) + DamagePoisonInlineStorageOffset));
    }
    return destination;
}
void __fastcall FakeDestroy(void*) noexcept {}
void* __fastcall NoWeapon(void*) noexcept { return nullptr; }
void* __fastcall FakeRoom(void*) noexcept { return &Game; }
std::uint16_t __fastcall FakeCoordinate(void*) noexcept { return 7; }
std::int32_t __fastcall FakeState(void*, std::int32_t) noexcept { return 0; }
std::int32_t __fastcall FakeCanDamage(void*, void*, void*) noexcept { return 1; }
std::int32_t __fastcall FakeStat(void*, std::int32_t id, std::uint16_t) noexcept {
    if (id == TestBoundStatId && id >= 0) return ItemSplash;
    if (id == PassiveCriticalStatId) return CriticalChance;
    if (id == HitPointsStatId) return 100000000;
    return 0;
}
NativeSeedPair* __fastcall FakeSeed(void*) noexcept { return &Seed; }
std::uint32_t __fastcall FakeRandom(NativeSeedPair*, std::int32_t) noexcept {
    ++RngCalls;
    return 0;
}
void* __fastcall FakeServerUnit(void*, std::int32_t type, std::uint32_t guid) noexcept {
    for (auto* unit : {&Attacker, &Primary, &Secondary}) {
        if (Identity(unit->bytes.data()) == UnitIdentity{type, guid}) return unit->bytes.data();
    }
    return nullptr;
}
void __fastcall FakeCalculate(void*, void*, void* target, void* damage) noexcept {
    const bool primary = target == Primary.bytes.data();
    if (primary) ++PrimaryCalculations; else ++SecondaryCalculations;
    const auto divisor = primary ? PrimaryDivisor : SecondaryDivisor;
    for (auto offset : {DamagePhysicalOffset, DamageFireOffset, DamageBurnOffset,
            DamageLightningOffset, DamageMagicOffset, DamageColdOffset, DamagePoisonOffset}) {
        Write(damage, offset, Read<std::int32_t>(damage, offset) / divisor);
    }
}
void __fastcall FakeExecute(void*, void*, void*, std::int32_t, void* damage) noexcept {
    ++Executions;
    FakeCopy(LastSecondary.data(), damage);
}
void __fastcall FakeFinalize(void*, void*, void*, void*) noexcept { ++Finalizations; }
void __fastcall FakeEnumerate(void*, void*, void*, std::int32_t, std::uint32_t,
        AreaCallbackFn callback, void* collection, std::int32_t, const char*, std::int32_t) noexcept {
    std::array<std::byte, 0x20> context{};
    Write(context.data(), 0x18, collection);
    callback(context.data(), Attacker.bytes.data());
    callback(context.data(), Primary.bytes.data());
    callback(context.data(), Secondary.bytes.data());
    callback(context.data(), Secondary.bytes.data());
}

// This adapter forwards four ordinary x64 arguments. Its CALL supplies the
// exact qualified return address to the production hook's provenance gate.
class CallAdapter {
    void* memory_{};
public:
    CallAdapter() {
        std::array<std::uint8_t, 21> bytes{
            0x48,0x83,0xEC,0x28, 0x48,0xB8,0,0,0,0,0,0,0,0, 0xFF,0xD0,
            0x48,0x83,0xC4,0x28,0xC3};
        auto target = reinterpret_cast<std::uintptr_t>(&HookQueuedMeleeBeforeDefense);
        std::memcpy(bytes.data() + 6, &target, sizeof(target));
        memory_ = VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        CHECK(memory_);
        std::memcpy(memory_, bytes.data(), bytes.size());
        DWORD previous{};
        CHECK(VirtualProtect(memory_, 4096, PAGE_EXECUTE_READ, &previous));
        FlushInstructionCache(GetCurrentProcess(), memory_, bytes.size());
    }
    ~CallAdapter() { if (memory_) VirtualFree(memory_, 0, MEM_RELEASE); }
    void Qualify() {
        Base = reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(memory_) + 16
            - (QueuedMeleeBeforeDefenseRva + 5));
    }
    void Invoke(Packet& packet) {
        reinterpret_cast<DamageStageFn>(memory_)(&Game, Attacker.bytes.data(), Primary.bytes.data(), packet.data());
    }
};
CallAdapter* Adapter{};

// Exercise the verified native getter body rather than replacing skill lookup
// with a mock that simply returns the configured skill. Only its tail jump is
// relocated to the local copy of its verified list-slot accessor. The unit
// pointer is always valid, so the native assertion branch is never entered.
class UsedSkillGetterAdapter {
    void* memory_{};
public:
    UsedSkillGetterAdapter() {
        CHECK(GetUsedSkillExpected.size() == 50 && GetUsedSkillExpected[45] == 0xE9);
        memory_ = VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        CHECK(memory_);
        auto* bytes = static_cast<std::byte*>(memory_);
        std::memcpy(bytes, GetUsedSkillExpected.data(), GetUsedSkillExpected.size());
        std::memcpy(bytes + 128, UsedSkillListAccessorExpected.data(), UsedSkillListAccessorExpected.size());
        const std::int32_t displacement = 128 - 50;
        std::memcpy(bytes + 46, &displacement, sizeof(displacement));
        DWORD previous{};
        CHECK(VirtualProtect(memory_, 4096, PAGE_EXECUTE_READ, &previous));
        FlushInstructionCache(GetCurrentProcess(), memory_, 4096);
    }
    ~UsedSkillGetterAdapter() { if (memory_) VirtualFree(memory_, 0, MEM_RELEASE); }
    GetUnitPointerFn Function() const { return reinterpret_cast<GetUnitPointerFn>(memory_); }
};

void Reset(std::int32_t skillId = 19, std::int32_t percent = 50) {
    PendingCaptures.clear();
    ResetState();
    TestBoundStatId = -1;
    ActiveConfig = Config{};
    ActiveConfig.enablePhysicalConversion = true;
    ActiveConfig.activationMode = ActivationMode::Whitelist;
    ActiveConfig.includedSkillIds = {skillId};
    ActiveConfig.skillOverrides[skillId].fixedSplashDamagePercent = percent;
    Write(SkillRecord.data(), 0, static_cast<std::int16_t>(skillId));
    std::uint32_t guid = 1;
    for (auto* unit : {&Attacker, &Primary, &Secondary}) {
        unit->bytes.fill(std::byte{});
        Write(unit->bytes.data(), UnitTypeOffset, unit == &Attacker ? UnitPlayer : UnitMonster);
        Write(unit->bytes.data(), UnitGuidOffset, guid++);
        Write(unit->bytes.data(), UnitPathOffset, static_cast<void*>(&Game));
    }
    SkillList.fill(std::byte{});
    Write(SkillList.data(), 0x00, static_cast<void*>(&NormalSkillNode));
    Write(SkillList.data(), 0x08, static_cast<void*>(&NormalSkillNode));
    Write(SkillList.data(), 0x10, static_cast<void*>(&SkillNode));
    Write(SkillList.data(), 0x18, static_cast<void*>(&SkillNode));
    Write(Attacker.bytes.data(), 0x100, static_cast<void*>(SkillList.data()));
    CopyDamage = FakeCopy;
    DestroyDamage = FakeDestroy;
    GetUsedSkill = NativeUsedSkillGetter;
    ResolveActiveWeapon = NoWeapon;
    GetUnitStat = GetLayeredStat = FakeStat;
    GetRoom = FakeRoom;
    GetPathX = GetPathY = FakeCoordinate;
    CheckState = FakeState;
    GetServerUnit = FakeServerUnit;
    CanDamageTarget = FakeCanDamage;
    EnumerateUnits = FakeEnumerate;
    CalculateTotalDamage = FakeCalculate;
    OriginalExecute = FakeExecute;
    FinalizeDamage = FakeFinalize;
    GetSeed = FakeSeed;
    RollLimitedRandom = FakeRandom;
    BKVCombatApi.store(nullptr);
    ItemSplash = CriticalChance = PrimaryCalculations = SecondaryCalculations = 0;
    Executions = Finalizations = RngCalls = 0;
    PrimaryDivisor = SecondaryDivisor = 2;
    SecondaryDepth = 0;
    Operational.store(true);
    Adapter->Qualify();
}
Packet Damage(std::int32_t physical = 1000) {
    Packet packet{};
    Write(packet.data(), DamageHitFlagsOffset, std::uint32_t{3});
    Write(packet.data(), DamageResultFlagsOffset, ResultSuccess);
    Write(packet.data(), DamagePhysicalOffset, physical);
    return packet;
}
auto Take(Packet& source) {
    auto pending = TakePendingCapture(source.data(), &Game,
        Identity(Attacker.bytes.data()), Identity(Primary.bytes.data()));
    CHECK(pending);
    return pending;
}
void Emit(std::unique_ptr<PendingCapture> pending, bool successful = true) {
    CombatSidecar sidecar{
        .gameToken = &Game,
        .metadata = pending->metadata,
        .damage = std::move(pending->damage),
    };
    PrimaryFrame frame{
        .sidecar = &sidecar,
        .game = &Game,
        .attacker = Attacker.bytes.data(),
        .defender = Primary.bytes.data(),
        .primaryHitSucceeded = successful,
    };
    TriggerSplash(frame);
}
void ReportedSkills() {
    for (auto id : {19, 96, 97, 111, 239, 242, 255, 260, 275}) {
        Reset(id);
        auto packet = Damage();
        if (id == 19 || id == 96 || id == 111) {
            Write(packet.data(), DamageHitFlagsOffset, std::uint32_t{1});
            FillFrame partial{.damage = packet.data(), .candidate = true};
            CHECK(!CaptureNormalizedPacket(partial, packet.data()));
        }
        Adapter->Invoke(packet);
        CHECK(PrimaryCalculations == 1);
        CHECK(PreparedCaptures.load() == 1);
        auto pending = Take(packet);
        CHECK(pending->metadata.skillId == id && !pending->metadata.rerollCritical);
        Emit(std::move(pending));
        CHECK(SecondaryHits.load() == 1 && Bursts.load() == 1);
        CHECK(Executions == 1 && Finalizations == 1);
        CHECK(Read<std::int32_t>(LastSecondary.data(), DamagePhysicalOffset) == 250);
    }
}
void SkillAdjustments() {
    Reset(242);
    auto hunger = Damage(250); // The skill has already applied its 75% reduction.
    Adapter->Invoke(hunger);
    Emit(Take(hunger));
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamagePhysicalOffset) == 62);
    Reset(111);
    auto vengeance = Damage();
    Write(vengeance.data(), DamageFireOffset, 700);
    Write(vengeance.data(), DamageLightningOffset, 800);
    Write(vengeance.data(), DamageColdOffset, 900);
    Adapter->Invoke(vengeance);
    Emit(Take(vengeance));
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamagePhysicalOffset) == 250);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamageFireOffset) == 175);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamageLightningOffset) == 200);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamageColdOffset) == 225);
}
void PreparedCriticalAndConversion() {
    Reset(239);
    CriticalChance = 100;
    auto packet = Damage(1000);
    Write(packet.data(), DamageMagicOffset, 1000);
    Write(packet.data(), DamageConversionTypeOffset, std::uint8_t{3});
    Write(packet.data(), DamageConversionPercentOffset, 50);
    Write(packet.data(), DamageResultFlagsOffset,
        static_cast<std::uint16_t>(ResultSuccess | CriticalDeadlyResultFlag | 8));
    Adapter->Invoke(packet);
    CHECK(Read<std::uint8_t>(packet.data(), DamageConversionTypeOffset) == 3);
    auto pending = Take(packet);
    CHECK(Read<std::uint8_t>(pending->damage->Get(), DamageConversionTypeOffset) == 0);
    Emit(std::move(pending));
    CHECK(RngCalls == 0);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamagePhysicalOffset) == 250);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamageMagicOffset) == 250);
    const auto flags = Read<std::uint16_t>(LastSecondary.data(), DamageResultFlagsOffset);
    CHECK((flags & CriticalDeadlyResultFlag) != 0 && (flags & 8) == 0);
}
void ExistingBerserkCapturePreferred() {
    Reset(152);
    CriticalChance = 100;
    auto packet = Damage(2000);
    Write(packet.data(), DamageFireOffset, 200);
    Write(packet.data(), DamageConversionTypeOffset, std::uint8_t{3});
    Write(packet.data(), DamageConversionPercentOffset, 100);
    Write(packet.data(), DamageResultFlagsOffset,
        static_cast<std::uint16_t>(ResultSuccess | CriticalDeadlyResultFlag));
    FillFrame fill{
        .game = &Game, .attacker = Attacker.bytes.data(), .defender = Primary.bytes.data(),
        .damage = packet.data(), .candidate = true, .preCriticalSeen = true,
        .preConversionSeen = true, .preCriticalPhysical = 1000, .preCriticalFlags = ResultSuccess,
    };
    CHECK(CaptureNormalizedPacket(fill, packet.data()));
    PushPendingCapture(fill, BuildMetadata(Attacker.bytes.data(), Primary.bytes.data(), 0));
    // The primary completes conversion before reaching the new capture seam.
    Write(packet.data(), DamagePhysicalOffset, 0);
    Write(packet.data(), DamageMagicOffset, 2000);
    Adapter->Invoke(packet);
    CHECK(PendingCaptures.size() == 1 && PreparedCaptures.load() == 0);
    auto pending = Take(packet);
    CHECK(pending->metadata.rerollCritical);
    Emit(std::move(pending));
    CHECK(RngCalls == 1 && SecondaryHits.load() == 1);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamagePhysicalOffset) == 0);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamageMagicOffset) == 500);
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamageFireOffset) == 50);
}
void IndependentDefenses() {
    Reset(97);
    SecondaryDivisor = 4;
    auto packet = Damage();
    Adapter->Invoke(packet);
    CHECK(Read<std::int32_t>(packet.data(), DamagePhysicalOffset) == 500);
    auto pending = Take(packet);
    CHECK(Read<std::int32_t>(pending->damage->Get(), DamagePhysicalOffset) == 1000);
    Emit(std::move(pending));
    CHECK(Read<std::int32_t>(LastSecondary.data(), DamagePhysicalOffset) == 125);
    CHECK(PrimaryCalculations == 1 && SecondaryCalculations == 1);
}
void PoisonCopy() {
    Reset(19, 25);
    auto packet = Damage();
    Write(packet.data(), DamagePoisonOffset, 800);
    Write(packet.data(), DamagePoisonVectorCapacityOffset, (UINT64_C(1) << 63) | 16);
    Write(packet.data(), DamagePoisonVectorCountOffset, UINT64_C(1));
    auto* entry = reinterpret_cast<PoisonEntry*>(packet.data() + DamagePoisonInlineStorageOffset);
    Write(packet.data(), DamagePoisonVectorOffset, entry);
    *entry = {.sourceKey = 7, .damage = 800, .length = 160};
    Adapter->Invoke(packet);
    auto pending = Take(packet);
    auto* copied = Read<PoisonEntry*>(pending->damage->Get(), DamagePoisonVectorOffset);
    CHECK(copied != entry && copied->damage == 800);
    CHECK(ScaleOffensivePacket(pending->damage->Get(), 25));
    CHECK(copied->damage == 200 && copied->length == 160 && entry->damage == 800);
}
void ConfigurationModes() {
    for (auto mode : {ActivationMode::AllEligibleMelee, ActivationMode::Additive, ActivationMode::Whitelist}) {
        Reset(19, 25);
        TestBoundStatId = 399;
        ItemSplash = 35;
        ActiveConfig.activationMode = mode;
        auto packet = Damage();
        Adapter->Invoke(packet);
        auto pending = Take(packet);
        CHECK(pending->metadata.splashPercent == (mode == ActivationMode::Additive ? 60 : 25));
    }
    Reset(19);
    TestBoundStatId = 399;
    ItemSplash = 1500;
    ActiveConfig.activationMode = ActivationMode::AllEligibleMelee;
    ActiveConfig.skillOverrides.clear();
    auto packet = Damage();
    Adapter->Invoke(packet);
    CHECK(Take(packet)->metadata.splashPercent == 1000);
}
void RejectedHitCases() {
    for (auto flags : {std::uint16_t{0}, static_cast<std::uint16_t>(ResultSuccess | 0x80)}) {
        Reset();
        auto packet = Damage();
        Write(packet.data(), DamageResultFlagsOffset, flags);
        Adapter->Invoke(packet);
        CHECK(PendingCaptures.empty() && PreparedCaptures.load() == 0 && PrimaryCalculations == 1);
    }
    Reset(19, 0);
    auto zero = Damage();
    Adapter->Invoke(zero);
    CHECK(PendingCaptures.empty());
    Reset();
    Write(SkillRecord.data(), 0, std::int16_t{20});
    auto unlisted = Damage();
    Adapter->Invoke(unlisted);
    CHECK(PendingCaptures.empty());
    Reset();
    auto failed = Damage();
    Adapter->Invoke(failed);
    Emit(Take(failed), false);
    CHECK(Bursts.load() == 0 && SecondaryHits.load() == 0);
}
void RecursionAndProvenance() {
    Reset();
    auto packet = Damage();
    SecondaryDepth = 1;
    Adapter->Invoke(packet);
    CHECK(PendingCaptures.empty() && PrimaryCalculations == 1);
    Reset();
    Base = reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(Base) + 1);
    auto wrongCaller = Damage();
    Adapter->Invoke(wrongCaller);
    CHECK(PendingCaptures.empty() && PrimaryCalculations == 1);
    Reset();
    Operational.store(false);
    auto disabled = Damage();
    Adapter->Invoke(disabled);
    CHECK(PendingCaptures.empty() && PrimaryCalculations == 1);
}
void DuplicateCapture() {
    Reset();
    auto packet = Damage();
    Adapter->Invoke(packet);
    Adapter->Invoke(packet);
    CHECK(PendingCaptures.size() == 1 && Captures.load() == 1 && PreparedCaptures.load() == 1);
}
void ExecutingSkillLookup() {
    Reset(111, 60);
    ActiveConfig.activationMode = ActivationMode::AllEligibleMelee;
    ActiveConfig.skillOverrides[0].fixedSplashDamagePercent = 0;
    ActiveConfig.skillOverrides[111].baseRadiusTiles = 15;
    // The first learned skill and left assignment are Attack. Right assignment
    // can differ from the skill already executing without changing that hit.
    std::array<std::byte, 8> selectedRecord{};
    Write(selectedRecord.data(), 0, std::int16_t{97});
    void* selectedNode = selectedRecord.data();
    Write(SkillList.data(), 0x10, static_cast<void*>(&selectedNode));
    CHECK(SkillIdFromActualHit(Attacker.bytes.data()) == 111);
    auto metadata = BuildMetadata(Attacker.bytes.data(), Primary.bytes.data(), 0);
    CHECK(metadata && metadata->skillId == 111 && metadata->splashPercent == 60 && metadata->radiusTiles == 15);
    Write(SkillList.data(), 0x18, static_cast<void*>(&selectedNode));
    CHECK(SkillIdFromActualHit(Attacker.bytes.data()) == 97);
    Write(SkillList.data(), 0x18, static_cast<void*>(nullptr));
    CHECK(SkillIdFromActualHit(Attacker.bytes.data()) == NormalAttackSkillId);
    Write(Attacker.bytes.data(), 0x100, static_cast<void*>(nullptr));
    CHECK(SkillIdFromActualHit(Attacker.bytes.data()) == NormalAttackSkillId);
    CHECK(SkillIdFromActualHit(nullptr) == NormalAttackSkillId);
}
void RejectedSkillFallback() {
    for (auto id : {111, 97, 126}) {
        Reset(id, 100);
        ActiveConfig.activationMode = ActivationMode::AllEligibleMelee;
        ActiveConfig.skillOverrides[0].fixedSplashDamagePercent = 0;
        ActiveConfig.skillOverrides[id].baseRadiusTiles = 15;
        // Current mana is zero in FakeStat. A skill which already started and
        // spent its last mana still uses its actual executing skill identity.
        auto cast = Damage();
        Adapter->Invoke(cast);
        auto pending = Take(cast);
        CHECK(pending->metadata.skillId == id && pending->metadata.splashPercent == 100);
        CHECK(pending->metadata.radiusTiles == 15);
        Emit(std::move(pending));
        CHECK(SecondaryHits.load() == 1);
        // The rejected request leaves the requested skill assigned on the
        // right, but the game executes Attack. It must not inherit that row.
        Write(SkillList.data(), 0x18, static_cast<void*>(&NormalSkillNode));
        auto fallback = Damage();
        Adapter->Invoke(fallback);
        CHECK(PendingCaptures.empty() && PreparedCaptures.load() == 1 && SecondaryHits.load() == 1);
        // Without an explicit Attack override, its own summed item value is
        // still legitimate. Neither the requested percentage nor radius leaks.
        ActiveConfig.skillOverrides.erase(0);
        TestBoundStatId = 399;
        ItemSplash = 35;
        auto itemAttack = Damage();
        Adapter->Invoke(itemAttack);
        auto normal = Take(itemAttack);
        CHECK(normal->metadata.skillId == 0 && normal->metadata.splashPercent == 35);
        CHECK(normal->metadata.radiusTiles == 4);
    }
}
}

int main() {
    try {
        UsedSkillGetterAdapter usedSkill;
        NativeUsedSkillGetter = usedSkill.Function();
        CallAdapter adapter;
        Adapter = &adapter;
        for (auto test : {
                std::pair{"reported skill IDs and burst delivery", ReportedSkills},
                std::pair{"skill damage adjustments", SkillAdjustments},
                std::pair{"prepared critical and conversion", PreparedCriticalAndConversion},
                std::pair{"existing Berserk capture preference", ExistingBerserkCapturePreferred},
                std::pair{"independent target defenses", IndependentDefenses},
                std::pair{"owned poison copy", PoisonCopy},
                std::pair{"configuration modes and cap", ConfigurationModes},
                std::pair{"failed and excluded hits", RejectedHitCases},
                std::pair{"recursion and call-site provenance", RecursionAndProvenance},
                std::pair{"duplicate capture suppression", DuplicateCapture},
                std::pair{"native executing-skill lookup", ExecutingSkillLookup},
                std::pair{"rejected skill and last-mana cast identity", RejectedSkillFallback}}) {
            test.second();
            std::cout << "PASS: " << test.first << '\n';
        }
        PendingCaptures.clear();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
