// 《卡牌生存：热带岛屿》iOS 1.05.30 (Unity 2019.4.38f1 IL2CPP ARM64)
// 全部偏移、结构体步长与 RVA 均经 Il2CppDumper dump.cs / il2cpp.h / ARM64 反汇编逐项实证锁定
#pragma once
#include <cstdint>
#include <cstddef>

namespace csti {

// ============================================================================
// 基础 IL2CPP / Unity 内存布局常量
// ============================================================================
struct Il2CppObject {
    void* klass;
    void* monitor;
};
static_assert(offsetof(Il2CppObject, klass) == 0x0, "Il2CppObject::klass 必须位于 +0x0");

struct Il2CppString {
    Il2CppObject object;
    int32_t length;
    char16_t chars[1]; // UTF-16LE
};

struct Il2CppArrayHeader {
    Il2CppObject object;
    void* bounds;
    uintptr_t max_length;
    // 元素起始偏移 = 0x20
};

struct Il2CppListHeader {
    Il2CppObject object;
    Il2CppArrayHeader* items; // +0x10
    int32_t size;             // +0x18
    int32_t version;          // +0x1C
};

// System.Collections.Generic.Dictionary<TKey, TValue> 头部布局 (il2cpp.h & 0xFEFA94 反汇编实证)
struct Il2CppDictHeader {
    Il2CppObject object;
    Il2CppArrayHeader* buckets; // +0x10
    Il2CppArrayHeader* entries; // +0x18
    int32_t count;              // +0x20
    int32_t version;            // +0x24
    int32_t freeList;           // +0x28
    int32_t freeCount;          // +0x2C
};
static_assert(offsetof(Il2CppDictHeader, entries) == 0x18, "Dictionary._entries 偏移必须为 0x18");
static_assert(offsetof(Il2CppDictHeader, count) == 0x20, "Dictionary._count 偏移必须为 0x20");

struct Vector2 {
    float x;
    float y;
};

struct Vector2Int {
    int32_t x;
    int32_t y;
};

struct Vector3Int {
    int32_t x;
    int32_t y;
    int32_t z;
};

struct Rect {
    float m_XMin;
    float m_YMin;
    float m_Width;
    float m_Height;
};

// UnityEngine.Touch 精确 68 字节 POD 布局 (il2cpp.h 实证)
struct UnityTouch {
    int32_t m_FingerId;
    Vector2 m_Position;
    Vector2 m_RawPosition;
    Vector2 m_PositionDelta;
    float m_TimeDelta;
    int32_t m_TapCount;
    int32_t m_Phase; // 0=Began, 1=Moved, 2=Stationary, 3=Ended, 4=Canceled
    int32_t m_Type;
    float m_Pressure;
    float m_maximumPossiblePressure;
    float m_Radius;
    float m_RadiusVariance;
    float m_AltitudeAngle;
    float m_AzimuthAngle;
};
static_assert(sizeof(UnityTouch) == 68, "UnityTouch 必须精确为 68 字节");

// LocalizedString 32 字节值结构体
struct LocalizedString {
    Il2CppString* ParentObjectID;  // +0x00
    Il2CppString* LocalizationKey; // +0x08
    Il2CppString* DefaultText;     // +0x10
    Il2CppString* LocalizedText;   // +0x18
};
static_assert(sizeof(LocalizedString) == 32, "LocalizedString 必须为 32 字节");

// LiquidDrop 24 字节值结构体 (dump.cs & 0xCA3B40 反汇编实证)
struct LiquidDrop {
    void* LiquidCard;         // +0x00 (CardData*)
    Vector2 Quantity;         // +0x08
    void* LiquidDurabilities; // +0x10 (TransferedDurabilities*)
};
static_assert(sizeof(LiquidDrop) == 24, "LiquidDrop 必须为 24 字节");

// PassiveEffect 336 (0x150) 字节值结构体 (dump.cs & il2cpp.h 实证)
struct PassiveEffect {
    Il2CppString* EffectName;                // +0x00
    uint8_t OnlyWhenEquipped;                // +0x08
    uint8_t OnlyOnBaseActions;               // +0x09
    uint8_t OnlyWhenNotInBG;                 // +0x0A
    uint8_t _pad0[5];                        // +0x0B..+0x0F
    uint8_t Conditions[0xB0];                // +0x10..+0xBF (GeneralCondition 内联 176 字节)
    Il2CppArrayHeader* StatModifiers;        // +0xC0
    uint8_t EffectStacksWithRequiredCards;   // +0xC8
    uint8_t _pad1[3];                        // +0xC9..+0xCB
    int32_t OnBoardEffectCap;                // +0xCC
    void* SpoilageRateModifier;              // +0xD0 (OptionalFloatValue*)
    void* UsageRateModifier;                 // +0xD8
    void* FuelRateModifier;                  // +0xE0
    void* ConsumableChargesModifier;         // +0xE8
    void* Special1RateModifier;              // +0xF0
    void* Special2RateModifier;              // +0xF8
    void* Special3RateModifier;              // +0x100
    void* Special4RateModifier;              // +0x108
    float LiquidRateModifier;                // +0x110
    uint32_t _pad2;                          // +0x114
    LiquidDrop GeneratedLiquid;              // +0x118 (24B)
    float WeightCapacityModifier;            // +0x130
    int32_t CurrentStack;                    // +0x134
    int32_t PrevStack;                       // +0x138
    uint32_t _pad3;                          // +0x13C
    void* ConditionsCard;                    // +0x140
    void* ConditionsSlot;                    // +0x148
};
static_assert(sizeof(PassiveEffect) == 0x150, "PassiveEffect 必须为 0x150 字节");
static_assert(offsetof(PassiveEffect, EffectName) == 0x00, "PassiveEffect.EffectName 偏移校验");
static_assert(offsetof(PassiveEffect, EffectStacksWithRequiredCards) == 0xC8, "PassiveEffect.EffectStacksWithRequiredCards 偏移校验");
static_assert(offsetof(PassiveEffect, SpoilageRateModifier) == 0xD0, "PassiveEffect.SpoilageRateModifier 偏移校验");
static_assert(offsetof(PassiveEffect, Special4RateModifier) == 0x108, "PassiveEffect.Special4RateModifier 偏移校验");
static_assert(offsetof(PassiveEffect, LiquidRateModifier) == 0x110, "PassiveEffect.LiquidRateModifier 偏移校验");
static_assert(offsetof(PassiveEffect, CurrentStack) == 0x134, "PassiveEffect.CurrentStack 偏移校验");

// Dictionary<string, PassiveEffect>.Entry 352 (0x160) 字节布局 (0xFEFB10: mov w11, #0x160 实证)
struct DictEntryPassiveEffect {
    int32_t hashCode;  // +0x00 (< 0 表示墓碑/空槽，遍历时严格跳过)
    int32_t next;      // +0x04
    Il2CppString* key; // +0x08
    PassiveEffect value; // +0x10
};
static_assert(sizeof(DictEntryPassiveEffect) == 0x160, "DictEntryPassiveEffect 步长必须精确为 0x160 字节");
static_assert(offsetof(DictEntryPassiveEffect, hashCode) == 0x00, "Entry.hashCode 偏移必须为 0x00");
static_assert(offsetof(DictEntryPassiveEffect, next) == 0x04, "Entry.next 偏移必须为 0x04");
static_assert(offsetof(DictEntryPassiveEffect, key) == 0x08, "Entry.key 偏移必须为 0x08");
static_assert(offsetof(DictEntryPassiveEffect, value) == 0x10, "Entry.value 偏移必须为 0x10");

// LocalCounterEffect 72 (0x48) 字节值结构体 (dump.cs & 0xD34A38: add x21, x21, #0x48 实证)
struct LocalCounterEffect {
    void* Counter;                    // +0x00 (LocalTickCounter*)
    void* SpoilageRateModifier;       // +0x08 (OptionalFloatValue*)
    void* UsageRateModifier;          // +0x10
    void* FuelRateModifier;           // +0x18
    void* ConsumableChargesModifier;  // +0x20
    void* Special1RateModifier;       // +0x28
    void* Special2RateModifier;       // +0x30
    void* Special3RateModifier;       // +0x38
    void* Special4RateModifier;       // +0x40
};
static_assert(sizeof(LocalCounterEffect) == 0x48, "LocalCounterEffect 必须为 0x48 字节");

// CookingConditions 内联值结构体（CardData + 0x298）
struct CookingConditions {
    uint8_t NeedsSpoilage;    // +0x00
    uint8_t NeedsUsage;       // +0x01
    uint8_t NeedsFuel;        // +0x02
    uint8_t NeedsProgress;    // +0x03
    uint8_t NeedsSpecial1;    // +0x04
    uint8_t NeedsSpecial2;    // +0x05
    uint8_t NeedsSpecial3;    // +0x06
    uint8_t NeedsSpecial4;    // +0x07
    float ExtraSpoilageRate;  // +0x08
    float ExtraUsageRate;     // +0x0C
    float ExtraFuelRate;      // +0x10
    float ExtraProgressRate;  // +0x14
    float ExtraSpecial1Rate;  // +0x18
    float ExtraSpecial2Rate;  // +0x1C
    float ExtraSpecial3Rate;  // +0x20
    float ExtraSpecial4Rate;  // +0x24
};
static_assert(offsetof(CookingConditions, ExtraSpoilageRate) == 0x08, "CookingConditions.ExtraSpoilageRate 偏移校验");
static_assert(offsetof(CookingConditions, ExtraSpecial4Rate) == 0x24, "CookingConditions.ExtraSpecial4Rate 偏移校验");

// LiquidContentCondition 32 字节值结构体（CardOnCardAction + 0x360）
struct LiquidContentCondition {
    uint8_t IsActive;         // +0x00
    uint8_t _pad[7];          // +0x01..+0x07
    void* RequiredLiquid;     // +0x08 (CardData*)
    void* RequiredGroup;      // +0x10 (CardTabGroup*)
    Vector2 RequiredQuantity; // +0x18
};
static_assert(sizeof(LiquidContentCondition) == 32, "LiquidContentCondition 必须为 32 字节");

// StatModifierSource 48 字节值结构体
struct StatModifierSource {
    float Value;     // +0x00
    float Rate;      // +0x04
    void* Stat;      // +0x08 (InGameStat*)
    void* Card;      // +0x10 (InGameCardBase*)
    void* Character; // +0x18 (PlayerCharacter*)
    void* Perk;      // +0x20 (CharacterPerk*)
    void* TimeOfDay; // +0x28 (TimeOfDayStatModSource*)
};
static_assert(sizeof(StatModifierSource) == 48, "StatModifierSource 必须为 48 字节");

// StalenessData 16 字节值结构体
struct StalenessData {
    Il2CppString* ModifierSource; // +0x00
    int32_t Quantity;             // +0x08
    int32_t LastTick;             // +0x0C
};
static_assert(sizeof(StalenessData) == 16, "StalenessData 必须为 16 字节");

// StatModifier 56 字节值结构体 (dump.cs / il2cpp.h 实证)
struct StatModifier {
    void* Stat;                      // +0x00 (GameStat*)
    Vector2 ValueModifier;           // +0x08
    Vector2 RateModifier;            // +0x10
    uint8_t ApplyEachTick;           // +0x18
    uint8_t InstantModifier;         // +0x19
    uint8_t IsInverse;               // +0x1A
    uint8_t _pad[5];
    Il2CppString* ReportSource;      // +0x20
    Il2CppString* ActionSource;      // +0x28
    int32_t ActionTick;              // +0x30
    int32_t _pad2;
};
static_assert(sizeof(StatModifier) == 56, "StatModifier 必须为 56 字节");

struct StatDropWeightModReport {
    void* Stat;          // +0x00 (GameStat*)
    int32_t BonusWeight; // +0x08
    int32_t _pad;
};
static_assert(sizeof(StatDropWeightModReport) == 16, "StatDropWeightModReport 必须为 16 字节");

struct CardDropWeightModReport {
    void* Card;        // +0x00 (InGameCardBase*)
    float BonusWeight; // +0x08
    int32_t _pad;
};
static_assert(sizeof(CardDropWeightModReport) == 16, "CardDropWeightModReport 必须为 16 字节");

struct DurabilityDropWeightModReport {
    float SpoilageWeight;
    float UsageWeight;
    float FuelWeight;
    float ProgressWeight;
    float Special1Weight;
    float Special2Weight;
    float Special3Weight;
    float Special4Weight;
};
static_assert(sizeof(DurabilityDropWeightModReport) == 32, "DurabilityDropWeightModReport 必须为 32 字节");

struct CollectionDropInfo {
    Il2CppString* CollectionName;                         // +0x00
    uint8_t IsSuccess;                                    // +0x08
    uint8_t RevealInventory;                              // +0x09
    uint8_t _pad0[2];
    int32_t BaseWeight;                                   // +0x0C
    Il2CppListHeader* StatWeightMods;                     // +0x10
    Il2CppListHeader* CardWeightMods;                     // +0x18
    DurabilityDropWeightModReport DurabilitiesWeightMods; // +0x20 (32B)
    int32_t RangeUpTo;                                    // +0x40
    int32_t _pad1;
    Il2CppArrayHeader* Drops;                             // +0x48 (CardData*[])
    Vector2Int CollectionUses;                            // +0x50
    Il2CppArrayHeader* StatMods;                          // +0x58 (StatModifier[])
};
static_assert(sizeof(CollectionDropInfo) == 96, "CollectionDropInfo 必须为 96 字节");

struct CollectionDropReport {
    Vector3Int TickInfo;          // +0x00 (12B)
    int32_t _pad0;                // +0x0C
    void* FromCard;               // +0x10 (InGameCardBase*)
    void* FromData;               // +0x18 (CardData*)
    void* FromAction;             // +0x20 (CardAction*)
    Il2CppArrayHeader* DropsInfo; // +0x28 (CollectionDropInfo[])
    int32_t TotalValue;           // +0x30
    int32_t BaseValue;            // +0x34
    float RandomValue;            // +0x38
    int32_t SelectedDrop;         // +0x3C
};
static_assert(sizeof(CollectionDropReport) == 64, "CollectionDropReport 必须为 64 字节");

struct CardStateChange {
    int32_t ModType;             // +0x00 (0=None,1=DurabilityChanges,2=Transform,3=Destroy)
    int32_t _pad0;
    void* TransformInto;         // +0x08 (CardData*)
    uint8_t TransferSpoilage;    // +0x10
    uint8_t TransferUsage;       // +0x11
    uint8_t TransferFuel;        // +0x12
    uint8_t TransferCharges;     // +0x13
    uint8_t TransferSpecial1;    // +0x14
    uint8_t TransferSpecial2;    // +0x15
    uint8_t TransferSpecial3;    // +0x16
    uint8_t TransferSpecial4;    // +0x17
    uint8_t TransferInventory;   // +0x18
    uint8_t TransferLiquid;      // +0x19
    uint8_t ModifyDurability;    // +0x1A
    uint8_t ModifyLiquid;        // +0x1B
    uint8_t DropOnDestroyList;   // +0x1C
    uint8_t _pad1[3];
    int32_t LiquidEffectScaling; // +0x20
    Vector2 SpoilageChange;      // +0x24
    Vector2 UsageChange;         // +0x2C
    Vector2 FuelChange;          // +0x34
    Vector2 ChargesChange;       // +0x3C
    Vector2 LiquidQuantityChange;// +0x44
    Vector2 Special1Change;      // +0x4C
    Vector2 Special2Change;      // +0x54
    Vector2 Special3Change;      // +0x5C
    Vector2 Special4Change;      // +0x64
};
static_assert(sizeof(CardStateChange) == 0x70, "CardStateChange 必须为 0x70 字节");

// BlueprintElement 208 (0xD0) 字节值结构体 (il2cpp.h & 0xC1C770: mov w25, #0xd0 反汇编实证)
struct BlueprintElement {
    void* RequiredCard;                         // +0x00 (CardData*)
    void* RequiredTabGroup;                     // +0x08 (CardTabGroup*)
    int32_t RequiredQuantity;                   // +0x10
    int32_t Spoilage;                           // +0x14
    int32_t Usage;                              // +0x18
    int32_t Fuel;                               // +0x1C
    int32_t Progress;                           // +0x20
    int32_t Special1;                           // +0x24
    int32_t Special2;                           // +0x28
    int32_t Special3;                           // +0x2C
    int32_t Special4;                           // +0x30
    uint8_t DontSpend;                          // +0x34
    uint8_t _pad0[3];                           // +0x35..+0x37
    LiquidContentCondition RequiredLiquidContent; // +0x38 (32B)
    CardStateChange EffectOnIngredient;         // +0x58 (0x70B)
    uint8_t LiquidBecomesResult;                // +0xC8
    uint8_t _pad1[7];                           // +0xC9..+0xCF
};
static_assert(sizeof(BlueprintElement) == 0xD0, "BlueprintElement 步长必须精确为 0xD0 字节");
static_assert(offsetof(BlueprintElement, RequiredCard) == 0x00, "BlueprintElement.RequiredCard 偏移校验");
static_assert(offsetof(BlueprintElement, RequiredTabGroup) == 0x08, "BlueprintElement.RequiredTabGroup 偏移校验");
static_assert(offsetof(BlueprintElement, RequiredQuantity) == 0x10, "BlueprintElement.RequiredQuantity 偏移校验");
static_assert(offsetof(BlueprintElement, DontSpend) == 0x34, "BlueprintElement.DontSpend 偏移校验");
static_assert(offsetof(BlueprintElement, RequiredLiquidContent) == 0x38, "BlueprintElement.RequiredLiquidContent 偏移校验");
static_assert(offsetof(BlueprintElement, EffectOnIngredient) == 0x58, "BlueprintElement.EffectOnIngredient 偏移校验");
static_assert(offsetof(BlueprintElement, LiquidBecomesResult) == 0xC8, "BlueprintElement.LiquidBecomesResult 偏移校验");

// CardDrop 16 (0x10) 字节值结构体 (il2cpp.h & 0xC30864: add x23, x23, #0x10 反汇编实证)
struct CardDrop {
    void* DroppedCard;   // +0x00 (CardData*)
    Vector2Int Quantity; // +0x08
};
static_assert(sizeof(CardDrop) == 0x10, "CardDrop 步长必须精确为 0x10 字节");
static_assert(offsetof(CardDrop, DroppedCard) == 0x00, "CardDrop.DroppedCard 偏移校验");
static_assert(offsetof(CardDrop, Quantity) == 0x08, "CardDrop.Quantity 偏移校验");

// CardOnBoardCondition 16 (0x10) 字节值结构体 (il2cpp.h & 0xC2D07C: add x26, x26, #0x10 反汇编实证)
struct CardOnBoardCondition {
    void* TriggerCard;          // +0x00 (CardData*)
    uint8_t OnlyInHand;         // +0x08
    uint8_t NotInHand;          // +0x09
    uint8_t ExcludeInventories; // +0x0A
    uint8_t Inverted;           // +0x0B
    uint8_t _pad[4];            // +0x0C..+0x0F
};
static_assert(sizeof(CardOnBoardCondition) == 0x10, "CardOnBoardCondition 步长必须精确为 0x10 字节");
static_assert(offsetof(CardOnBoardCondition, TriggerCard) == 0x00, "CardOnBoardCondition.TriggerCard 偏移校验");
static_assert(offsetof(CardOnBoardCondition, Inverted) == 0x0B, "CardOnBoardCondition.Inverted 偏移校验");

// TagOnBoardCondition 16 (0x10) 字节值结构体 (il2cpp.h & 0xC2D5F0: add x26, x26, #0x10 反汇编实证)
struct TagOnBoardCondition {
    void* TriggerTag;           // +0x00 (CardTag*)
    uint8_t OnlyInHand;         // +0x08
    uint8_t NotInHand;          // +0x09
    uint8_t ExcludeInventories; // +0x0A
    uint8_t Inverted;           // +0x0B
    uint8_t _pad[4];            // +0x0C..+0x0F
};
static_assert(sizeof(TagOnBoardCondition) == 0x10, "TagOnBoardCondition 步长必须精确为 0x10 字节");
static_assert(offsetof(TagOnBoardCondition, TriggerTag) == 0x00, "TagOnBoardCondition.TriggerTag 偏移校验");
static_assert(offsetof(TagOnBoardCondition, Inverted) == 0x0B, "TagOnBoardCondition.Inverted 偏移校验");

// StatValueTrigger 24 (0x18) 字节值结构体 (il2cpp.h & 0xC2C68C: add x27, x27, #0x18 反汇编实证)
struct StatValueTrigger {
    void* Stat;                // +0x00 (GameStat*)
    Vector2 TriggerRange;      // +0x08
    uint8_t NotifyWhenNotMet;  // +0x10
    uint8_t HideAllWhenNotMet; // +0x11
    uint8_t _pad[6];           // +0x12..+0x17
};
static_assert(sizeof(StatValueTrigger) == 0x18, "StatValueTrigger 步长必须精确为 0x18 字节");
static_assert(offsetof(StatValueTrigger, Stat) == 0x00, "StatValueTrigger.Stat 偏移校验");
static_assert(offsetof(StatValueTrigger, TriggerRange) == 0x08, "StatValueTrigger.TriggerRange 偏移校验");
static_assert(offsetof(StatValueTrigger, NotifyWhenNotMet) == 0x10, "StatValueTrigger.NotifyWhenNotMet 偏移校验");
static_assert(offsetof(StatValueTrigger, HideAllWhenNotMet) == 0x11, "StatValueTrigger.HideAllWhenNotMet 偏移校验");

// ============================================================================
// 字段偏移表 (全部来自 iOS 1.05.30 dump.cs 实证)
// ============================================================================
namespace off {
    // UnityEngine.Object
    constexpr size_t UnityObject_m_CachedPtr = 0x10;

    // SlotInfo & SlotsTypes
    constexpr size_t SlotInfo_SlotType  = 0x10;
    constexpr size_t SlotInfo_SlotIndex = 0x14;
    constexpr int32_t kSlotsTypes_Hand  = 6;

    // CardTypes 枚举常量
    constexpr int32_t kCardTypes_Item        = 0;
    constexpr int32_t kCardTypes_Base        = 1;
    constexpr int32_t kCardTypes_Location    = 2;
    constexpr int32_t kCardTypes_Event       = 3;
    constexpr int32_t kCardTypes_Environment = 4;
    constexpr int32_t kCardTypes_Weather     = 5;
    constexpr int32_t kCardTypes_Hand        = 6;
    constexpr int32_t kCardTypes_Blueprint   = 7;
    constexpr int32_t kCardTypes_Explorable  = 8;
    constexpr int32_t kCardTypes_Liquid      = 9;

    // TextOverflowModes / FitMode
    constexpr int32_t kTextOverflowModes_Page = 5;
    constexpr int32_t kFitMode_Unconstrained  = 0;

    // CardGraphics
    constexpr size_t CardGraphics_DontBlockRaycasts = 0x18;

    // TooltipText
    constexpr size_t TooltipText_TooltipTitle       = 0x10;
    constexpr size_t TooltipText_TooltipContent     = 0x18;
    constexpr size_t TooltipText_Priority           = 0x20;
    constexpr size_t TooltipText_NormalizedHoldTime = 0x24;
    constexpr size_t TooltipText_HoldText           = 0x28;

    // TooltipProvider & MenuCardPreview
    constexpr size_t TooltipProvider_MyTooltip = 0x18;
    constexpr size_t TooltipProvider_IsHovered = 0x20;
    constexpr size_t MenuCardPreview_NoTooltip      = 0x31;
    constexpr size_t MenuCardPreview_AssociatedCard = 0x60;

    // Tooltip
    constexpr size_t Tooltip_IsForPhones    = 0x18;
    constexpr size_t Tooltip_ScreenRect     = 0x28;
    constexpr size_t Tooltip_TooltipPopup   = 0x38;
    constexpr size_t Tooltip_TooltipTitle   = 0x48;
    constexpr size_t Tooltip_TooltipContent = 0x50;
    constexpr size_t Tooltip_TooltipRect    = 0x80;
    constexpr size_t Tooltip_MainCam        = 0xA0;
    constexpr size_t Tooltip_TooltipCount   = 0xA8;

    // TMP_Text & TMP_TextInfo
    constexpr size_t TMP_Text_m_text         = 0xC0;
    constexpr size_t TMP_Text_m_overflowMode = 0x2C8;
    constexpr size_t TMP_Text_m_pageToDisplay= 0x320;
    constexpr size_t TMP_Text_m_textInfo     = 0x350;
    constexpr size_t TMP_Text_m_minHeight    = 0x3B4;
    constexpr size_t TMP_TextInfo_pageCount  = 0x30;

    // GameManager & GraphicsManager
    constexpr size_t GameManager_CurrentTickInfo         = 0x84;
    constexpr size_t GameManager_CurrentWeatherCard      = 0x160;
    constexpr size_t GameManager_AllStats                = 0x1A8;
    constexpr size_t GameManager_InGamePlayerWeight      = 0x1B8;
    constexpr size_t GameManager_CurrentActionModifiers  = 0x228;
    constexpr size_t GameManager_WeatherCardPrefab       = 0x2F0;
    constexpr size_t GameManager_GameGraphics            = 0x338;
    constexpr size_t GameManager_NotInBase               = 0x3A8;
    constexpr size_t GraphicsManager_CharacterWindow     = 0x280;

    // CardData
    constexpr size_t CardData_CardName                   = 0x20;
    constexpr size_t CardData_CardDescription            = 0x40;
    constexpr size_t CardData_CardType                   = 0x78;
    constexpr size_t CardData_ObjectWeight               = 0x7C;
    constexpr size_t CardData_WeightReductionWhenEquipped= 0x80;
    constexpr size_t CardData_CardTags                   = 0x88;
    constexpr size_t CardData_UniqueOnBoard              = 0xA2;
    constexpr size_t CardData_SpoilageTime               = 0x130;
    constexpr size_t CardData_UsageDurability            = 0x138;
    constexpr size_t CardData_FuelCapacity               = 0x140;
    constexpr size_t CardData_Progress                   = 0x148;
    constexpr size_t CardData_LiquidEvaporationRate      = 0x150;
    constexpr size_t CardData_SpecialDurability1         = 0x158;
    constexpr size_t CardData_SpecialDurability2         = 0x160;
    constexpr size_t CardData_SpecialDurability3         = 0x168;
    constexpr size_t CardData_SpecialDurability4         = 0x170;
    constexpr size_t CardData_DismantleActions           = 0x188;
    constexpr size_t CardData_PassiveStatEffects         = 0x198;
    constexpr size_t CardData_LocalCounterEffects        = 0x1B8;
    constexpr size_t CardData_MaxLiquidCapacity          = 0x1CC;
    constexpr size_t CardData_CannotEmpty                = 0x1D0;
    constexpr size_t CardData_MaxWeightCapacity          = 0x21C;
    constexpr size_t CardData_ContentWeightReduction     = 0x220;
    constexpr size_t CardData_CookingConditions          = 0x298;
    constexpr size_t CardData_ExplicitBlueprintNeeded    = 0x358;
    constexpr size_t CardData_BlueprintCardConditions    = 0x360;
    constexpr size_t CardData_BlueprintTagConditions     = 0x368;
    constexpr size_t CardData_BlueprintStatConditions    = 0x370;
    constexpr size_t CardData_BlueprintStages            = 0x390;
    constexpr size_t CardData_BuildingDaytimeCost        = 0x3A8;
    constexpr size_t CardData_BlueprintResult            = 0x3C0;
    constexpr size_t CardData_BlueprintUnlockSunsCost    = 0x3E0;
    constexpr size_t CardData_ExplorationResults         = 0x3E8;
    constexpr size_t CardData_IsWeapon                   = 0x408;
    constexpr size_t CardData_BaseClashValue             = 0x424;
    constexpr size_t CardData_WeaponReach                = 0x448;
    constexpr size_t CardData_WeaponDamage               = 0x44C;
    constexpr size_t CardData_IsArmor                    = 0x528;
    constexpr size_t CardData_ArmorValues                = 0x530;

    // BlueprintStage / CardTabGroup / CardTag / ArmorValues (il2cpp.h & ARM64 反汇编实证)
    constexpr size_t BlueprintStage_RequiredElements     = 0x10;
    constexpr size_t CardTabGroup_TabName                = 0x18;
    constexpr size_t CardTag_InGameName                  = 0x18;
    constexpr size_t ArmorValues_HeadArmor               = 0x10;
    constexpr size_t ArmorValues_TorsoArmor              = 0x24;
    constexpr size_t ArmorValues_LArmArmor               = 0x34;
    constexpr size_t ArmorValues_RArmArmor               = 0x44;
    constexpr size_t ArmorValues_LLegArmor               = 0x54;
    constexpr size_t ArmorValues_RLegArmor               = 0x64;

    // OptionalFloatValue / DurabilityStat
    constexpr size_t OptionalFloatValue_Active           = 0x10;
    constexpr size_t OptionalFloatValue_FloatValue       = 0x14;
    constexpr size_t DurabilityStat_Active               = 0x10;
    constexpr size_t DurabilityStat_FloatValue           = 0x14;
    constexpr size_t DurabilityStat_CardStatName         = 0x18;
    constexpr size_t DurabilityStat_MaxValue             = 0x38;
    constexpr size_t DurabilityStat_RatePerDaytimePoint  = 0x3C;
    constexpr size_t DurabilityStat_ExtraRateWhenEquipped= 0x40;
    constexpr size_t DurabilityStat_HasActionOnZero      = 0x58;
    constexpr size_t DurabilityStat_OnZero               = 0x60;
    constexpr size_t DurabilityStat_HasActionOnFull      = 0x68;
    constexpr size_t DurabilityStat_OnFull               = 0x70;

    // InGameCardBase
    constexpr size_t InGameCardBase_CardModel              = 0x28;
    constexpr size_t InGameCardBase_CurrentSpoilage        = 0x40;
    constexpr size_t InGameCardBase_CurrentUsageDurability = 0x44;
    constexpr size_t InGameCardBase_CurrentFuel            = 0x48;
    constexpr size_t InGameCardBase_CurrentProgress        = 0x4C;
    constexpr size_t InGameCardBase_CurrentLiquidQuantity  = 0x50;
    constexpr size_t InGameCardBase_CurrentSpecial1        = 0x54;
    constexpr size_t InGameCardBase_CurrentSpecial2        = 0x58;
    constexpr size_t InGameCardBase_CurrentSpecial3        = 0x5C;
    constexpr size_t InGameCardBase_CurrentSpecial4        = 0x60;
    constexpr size_t InGameCardBase_WeightCapacityBonus    = 0x64;
    constexpr size_t InGameCardBase_ExplorationData        = 0x78;
    constexpr size_t InGameCardBase_ContainedLiquid        = 0xA8;
    constexpr size_t InGameCardBase_DismantleActions       = 0x100;
    constexpr size_t InGameCardBase_CurrentProducedLiquids = 0x130;
    constexpr size_t InGameCardBase_PossibleAction         = 0x188;
    constexpr size_t InGameCardBase_CurrentContainer       = 0x1D0;
    constexpr size_t InGameCardBase_CardsInInventory       = 0x1D8;
    constexpr size_t InGameCardBase_CookingCards           = 0x1E0;
    constexpr size_t InGameCardBase_PassiveEffects         = 0x210;
    constexpr size_t InGameCardBase_IsPinned               = 0x255;
    constexpr size_t InGameCardBase_IsBlueprintInstance    = 0x256;

    // CookingCardStatus & CookingRecipe
    constexpr size_t CookingCardStatus_Card                = 0x10;
    constexpr size_t CookingCardStatus_CookedDuration      = 0x20;
    constexpr size_t CookingCardStatus_TargetDuration      = 0x24;
    constexpr size_t CookingCardStatus_HideCookingProgress = 0x28;
    constexpr size_t CookingCardStatus_SelfPaused          = 0x90;

    constexpr size_t CookingRecipe_ActionName              = 0x10;
    constexpr size_t CookingRecipe_IngredientChanges       = 0x1B0;
    constexpr size_t CookingRecipe_DropsAsCollection       = 0x270;

    // ExplorationSaveData & ExplorationResult
    constexpr size_t ExplorationSaveData_CurrentExploration = 0x10;
    constexpr size_t ExplorationResult_TriggerValue         = 0x10;
    constexpr size_t ExplorationResult_Action               = 0x18;

    // GameStat / InGameStat / StatStatus / StatStatusGraphics / Sources
    constexpr size_t GameStat_GameName               = 0x20;
    constexpr size_t GameStat_BaseValue              = 0x60;
    constexpr size_t GameStat_MinMaxValue            = 0x64;
    constexpr size_t GameStat_BaseRatePerTick        = 0x6C;
    constexpr size_t GameStat_MinMaxRate             = 0x70;
    constexpr size_t GameStat_CannotBeInspected      = 0x95;
    constexpr size_t GameStat_UsesNovelty            = 0x120;
    constexpr size_t GameStat_NoveltyCooldownDuration= 0x124;
    constexpr size_t GameStat_StalenessMultiplier    = 0x128;

    constexpr size_t InGameStat_StatModel       = 0x18;
    constexpr size_t InGameStat_StalenessValues = 0x20;
    constexpr size_t InGameStat_ModifierSources = 0x28;
    constexpr size_t InGameStat_CurrentStatuses = 0x40;
    constexpr size_t InGameStat_CurrentBaseRate = 0x48;
    constexpr size_t InGameStat_CurrentBaseValue= 0x54;

    constexpr size_t StatStatus_GameName        = 0x10;
    constexpr size_t StatStatus_Description     = 0x30;
    constexpr size_t StatStatus_ValueRange      = 0x60;
    constexpr size_t StatStatus_EffectsOnActions= 0x70;
    constexpr size_t StatStatus_ParentStat      = 0xC0;

    constexpr size_t StatStatusGraphics_ModelStatus = 0x128;

    constexpr size_t PlayerCharacter_CharacterName  = 0x20;
    constexpr size_t CharacterPerk_PerkName         = 0x98;
    constexpr size_t TimeOfDayStatModSource_Start   = 0x10;
    constexpr size_t TimeOfDayStatModSource_End     = 0x18;

    constexpr size_t AffectedStatInfo_InteractionButton  = 0x40;
    constexpr size_t StatInfluenceInfo_InteractionButton = 0x48;

    // IndexButton & DismantleActionButton & Popups
    constexpr size_t IndexButton_Index                            = 0x54;
    constexpr size_t DismantleActionButton_DropReport             = 0xE0;
    constexpr size_t DismantleActionButton_GM                     = 0x120;
    constexpr size_t InspectionPopup_DescriptionText              = 0x28;
    constexpr size_t InspectionPopup_CurrentCard                  = 0x178;
    constexpr size_t InspectionPopup_CurrentSet                   = 0x180;
    constexpr size_t SpecialActionSet_Actions                     = 0x58;
    constexpr size_t ExplorationPopup_ExplorationCard             = 0x20;
    constexpr size_t ExplorationPopup_CurrentPhase                = 0x1D4;
    constexpr size_t BlueprintConstructionPopup_CurrentBuildAction= 0x220;
    constexpr size_t BlueprintConstructionPopup_CurrentDeconAction= 0x230;

    // CardAction / DismantleCardAction / CardOnCardAction / ActionModifier / CardsDropCollection
    constexpr size_t CardAction_ActionName           = 0x10;
    constexpr size_t CardAction_DaytimeCost          = 0x8C;
    constexpr size_t CardAction_ProducedCards        = 0x180;
    constexpr size_t CardAction_StatModifications    = 0x188;
    constexpr size_t CardAction_ReceivingCardChanges = 0x1E8;
    constexpr size_t CardAction_AllStatModifiers     = 0x298;
    constexpr size_t CardAction_TotalDaytimeCost     = 0x2B0;

    constexpr size_t DismantleCardAction_MinMaxExplorationDrops = 0x2E0;
    constexpr size_t DismantleCardAction_ExplorationValue       = 0x2E8;

    constexpr size_t CardOnCardAction_RequiredGivenLiquidContent = 0x360;
    constexpr size_t CardOnCardAction_GivenCardChanges           = 0x380;
    constexpr size_t CardOnCardAction_CreatedLiquidInGivenCard   = 0x3F0;

    constexpr size_t ActionModifier_AppliesTo        = 0xC0;
    constexpr size_t ActionModifier_DurationModifier = 0xF0;
    constexpr size_t ActionModifier_Source           = 0x110;

    constexpr size_t CardsDropCollection_CurrentLiquidDrop = 0x140;
} // namespace off

// ============================================================================
// 引擎可调用方法 RVA 表 (iOS 1.05.30 UnityFramework 实证)
// ============================================================================
namespace rva {
    // 14 个 il2cpp_* 导出函数精确 RVA（作为 RTLD_LOCAL dlsym 的零失败兜底）
    constexpr uint32_t il2cpp_assembly_get_image       = 0x0B9A28C;
    constexpr uint32_t il2cpp_class_is_assignable_from = 0x0B9A2A0;
    constexpr uint32_t il2cpp_class_from_name          = 0x0B9A2B4;
    constexpr uint32_t il2cpp_class_get_type           = 0x0B9A31C;
    constexpr uint32_t il2cpp_domain_get               = 0x0B9A7DC;
    constexpr uint32_t il2cpp_domain_get_assemblies    = 0x0B9A7E8;
    constexpr uint32_t il2cpp_gchandle_new             = 0x0B9A9A4;
    constexpr uint32_t il2cpp_gchandle_get_target      = 0x0B9A9AC;
    constexpr uint32_t il2cpp_gc_wbarrier_set_field    = 0x0B9A9DC;
    constexpr uint32_t il2cpp_gchandle_free            = 0x0B9A9F4;
    constexpr uint32_t il2cpp_object_new               = 0x0B9AAD8;
    constexpr uint32_t il2cpp_string_new_len           = 0x0B9AB74;
    constexpr uint32_t il2cpp_type_get_object          = 0x0B9ABE4;
    constexpr uint32_t il2cpp_image_get_name           = 0x0B9AD74;

    constexpr uint32_t CardVisualsManager_GetPrefab       = 0x0CA2B78;
    constexpr uint32_t InGameCardBase_set_BlocksRaycasts  = 0x0D36AA4;
    constexpr uint32_t LocalizationManager_GetText        = 0x0C53B3C;

    // Tooltip & UI
    constexpr uint32_t Tooltip_AddTooltip                 = 0x0C89554;
    constexpr uint32_t Tooltip_RemoveTooltip              = 0x0C89768;
    constexpr uint32_t TooltipProvider_SetTooltip         = 0x0C8ACF0;
    constexpr uint32_t TooltipProvider_CancelTooltip      = 0x0C8AC98;
    constexpr uint32_t Selectable_set_interactable        = 0x1169A04;
    constexpr uint32_t TMP_Text_get_text                  = 0x108A3A4;
    constexpr uint32_t TMP_Text_set_text                  = 0x108A4A4;
    constexpr uint32_t TMP_Text_set_overflowMode          = 0x108B9CC;
    constexpr uint32_t TMP_Text_get_pageToDisplay         = 0x108C318;
    constexpr uint32_t TMP_Text_set_pageToDisplay         = 0x108C320;
    constexpr uint32_t TMP_Text_get_textInfo              = 0x108C484;
    constexpr uint32_t TMP_Text_get_preferredHeight       = 0x108D0FC;
    constexpr uint32_t ContentSizeFitter_set_verticalFit  = 0x1138C64;
    constexpr uint32_t LayoutGroup_get_preferredHeight    = 0x1158534;
    constexpr uint32_t RectTransform_get_rect_Injected    = 0x10EB758;
    constexpr uint32_t RectTransform_get_sizeDelta_Injected = 0x10EBBE4;
    constexpr uint32_t RectTransform_set_sizeDelta_Injected = 0x10EBC88;
    constexpr uint32_t RectTransformUtility_RectContains  = 0x1173C70;

    // Unity Core & Input
    constexpr uint32_t Component_GetComponent             = 0x10D3F94;
    constexpr uint32_t Component_GetComponentInParent     = 0x10D41A4;
    constexpr uint32_t Object_get_name                    = 0x10E5DB8;
    constexpr uint32_t Input_get_touchCount               = 0x111EB8C;
    constexpr uint32_t Input_GetTouch                     = 0x111E6A4;
    constexpr uint32_t Time_get_unscaledTime              = 0x10F663C;

    // GameManager & Card & Inventory & Cooking & Stat & Action
    constexpr uint32_t GameManager_get_DraggedCard          = 0x0CEDF14;
    constexpr uint32_t GameManager_GetCollectionDropsReport = 0x0CFA684;

    constexpr uint32_t CharacterScreen_HasCardEquipped      = 0x0CA5B88;

    constexpr uint32_t InGameCardBase_CardName                  = 0x0D36674;
    constexpr uint32_t InGameCardBase_get_CurrentWeight         = 0x0D35F40;
    constexpr uint32_t InGameCardBase_InventoryWeight           = 0x0D3617C;
    constexpr uint32_t InGameCardBase_get_DontCountInventoryWeight = 0x0D36368;
    constexpr uint32_t InGameCardBase_get_MaxWeightCapacity     = 0x0D36E38;
    constexpr uint32_t InGameCardBase_IsCooking                 = 0x0D34AD4;
    constexpr uint32_t InGameCardBase_get_IsLiquidContainer     = 0x0D345F8;
    constexpr uint32_t InGameCardBase_get_ContainedLiquidModel  = 0x0D34558;
    constexpr uint32_t InGameCardBase_get_CurrentSpoilageRate   = 0x0D3495C;
    constexpr uint32_t InGameCardBase_get_CurrentUsageRate      = 0x0D34B60;
    constexpr uint32_t InGameCardBase_get_CurrentFuelRate       = 0x0D34CD8;
    constexpr uint32_t InGameCardBase_get_CurrentConsumableRate = 0x0D34E50;
    constexpr uint32_t InGameCardBase_get_CurrentEvaporationRate= 0x0D34FC8;
    constexpr uint32_t InGameCardBase_get_CurrentSpecial1Rate   = 0x0D35240;
    constexpr uint32_t InGameCardBase_get_CurrentSpecial2Rate   = 0x0D353B8;
    constexpr uint32_t InGameCardBase_get_CurrentSpecial3Rate   = 0x0D35530;
    constexpr uint32_t InGameCardBase_get_CurrentSpecial4Rate   = 0x0D356A8;
    constexpr uint32_t InGameCardBase_get_CurrentMaxLiquidQty   = 0x0D347D4;

    constexpr uint32_t InGameDraggableCard_get_CanBeDragged     = 0x0C43FB8;

    constexpr uint32_t InventorySlot_get_MainCard               = 0x0C50488;
    constexpr uint32_t InventorySlot_get_CardAmt                = 0x0C505C0;
    constexpr uint32_t InventorySlot_get_CurrentWeight          = 0x0C50960;
    constexpr uint32_t InventorySlot_get_IsFree                 = 0x0C50D54;

    constexpr uint32_t CardData_get_CanContainLiquid            = 0x0C2FD98;
    constexpr uint32_t CardData_get_BlueprintResultWeight       = 0x0C30714;
    constexpr uint32_t CardData_GetWeightCapacity               = 0x0C30A5C;
    constexpr uint32_t CardData_GetRecipeForCard                = 0x0C3314C;

    constexpr uint32_t DurabilityStat_Show                      = 0x0CC492C;
    constexpr uint32_t CookingRecipe_get_MinDuration            = 0x0CB3448;
    constexpr uint32_t CookingRecipe_get_MaxDuration            = 0x0CB34C8;
    constexpr uint32_t CookingRecipe_GetResult                  = 0x0CB3784;
    constexpr uint32_t LocalCounterEffect_IsActive              = 0x0C5294C;
    constexpr uint32_t LiquidDrop_get_IsEmpty                   = 0x0C520E0;

    constexpr uint32_t CollectionDropReport_GetDropPercent      = 0x0CACC60;
    constexpr uint32_t CollectionDropInfo_get_FinalWeight       = 0x0CAC17C;
    constexpr uint32_t CardsDropCollection_get_DropsLiquid      = 0x0CA3F90;

    constexpr uint32_t CardAction_get_UnmodifiedDaytimeCost     = 0x0C2AE44;
    constexpr uint32_t CardAction_get_HasSuccessfulDrop         = 0x0C2E720;
    constexpr uint32_t CardOnCardAction_CanGiveLiquid           = 0x0C9B2A8;
    constexpr uint32_t LiquidContentCondition_IsValid           = 0x0C51B30;
    constexpr uint32_t ActionModifier_AppliesToAction           = 0x0C10DD4;

    constexpr uint32_t InGameStat_get_SimpleCurrentValue        = 0x0C46000;
    constexpr uint32_t InGameStat_get_SimpleRatePerTick         = 0x0C461E8;
} // namespace rva

} // namespace csti
