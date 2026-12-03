// 《卡牌生存：热带岛屿》iOS 1.05.30 (Unity 2019.4.38f1 IL2CPP ARM64)
// 全部偏移与 RVA 均经 Il2CppDumper dump.cs / il2cpp.h / script.json 逐项实证锁定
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

// StatModifierSource 48 字节值结构体
struct StatModifierSource {
    float Value;     // +0x00
    float Rate;      // +0x04
    void* Stat;      // +0x08 (InGameStat*)
    void* Card;      // +0x10 (InGameCardBase*)
    void* Character; // +0x18
    void* Perk;      // +0x20
    void* TimeOfDay; // +0x28
};
static_assert(sizeof(StatModifierSource) == 48, "StatModifierSource 必须为 48 字节");

// StalenessData 16 字节值结构体
struct StalenessData {
    Il2CppString* ModifierSource; // +0x00
    int32_t Quantity;             // +0x08
    int32_t LastTick;             // +0x0C
};
static_assert(sizeof(StalenessData) == 16, "StalenessData 必须为 16 字节");

// StatModifier 48 字节值结构体 (dump.cs / il2cpp.h 实证)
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
    Vector3Int TickInfo;       // +0x00 (12B)
    int32_t _pad0;             // +0x0C
    void* FromCard;            // +0x10 (InGameCardBase*)
    void* FromData;            // +0x18 (CardData*)
    void* FromAction;          // +0x20 (CardAction*)
    Il2CppArrayHeader* DropsInfo; // +0x28 (CollectionDropInfo[])
    int32_t TotalValue;        // +0x30
    int32_t BaseValue;         // +0x34
    float RandomValue;         // +0x38
    int32_t SelectedDrop;      // +0x3C
};
static_assert(sizeof(CollectionDropReport) == 64, "CollectionDropReport 必须为 64 字节");

struct CardStateChange {
    int32_t ModType;           // +0x00 (0=None,1=Durability,2=Transform,3=Destroy)
    int32_t _pad0;
    void* TransformInto;       // +0x08 (CardData*)
    uint8_t TransferSpoilage;  // +0x10
    uint8_t TransferUsage;     // +0x11
    uint8_t TransferFuel;      // +0x12
    uint8_t TransferCharges;   // +0x13
    uint8_t TransferSpecial1;  // +0x14
    uint8_t TransferSpecial2;  // +0x15
    uint8_t TransferSpecial3;  // +0x16
    uint8_t TransferSpecial4;  // +0x17
    uint8_t TransferInventory; // +0x18
    uint8_t TransferLiquid;    // +0x19
    uint8_t ModifyDurability;  // +0x1A
    uint8_t ModifyLiquid;      // +0x1B
    uint8_t DropOnDestroyList; // +0x1C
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

    // CardTypes / TextOverflowModes / CardModifications
    constexpr int32_t kCardTypes_Weather       = 5;
    constexpr int32_t kCardTypes_Blueprint     = 7;
    constexpr int32_t kTextOverflowModes_Page  = 5;
    constexpr int32_t kFitMode_Unconstrained   = 0;

    // CardGraphics
    constexpr size_t CardGraphics_DontBlockRaycasts = 0x18;

    // TooltipText
    constexpr size_t TooltipText_TooltipTitle       = 0x10;
    constexpr size_t TooltipText_TooltipContent     = 0x18;
    constexpr size_t TooltipText_Priority           = 0x20;
    constexpr size_t TooltipText_NormalizedHoldTime = 0x24;
    constexpr size_t TooltipText_HoldText           = 0x28;

    // TooltipProvider
    constexpr size_t TooltipProvider_MyTooltip = 0x18;
    constexpr size_t TooltipProvider_IsHovered = 0x20;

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

    // GameManager
    constexpr size_t GameManager_CurrentWeatherCard      = 0x160;
    constexpr size_t GameManager_AllStats                = 0x1A8;
    constexpr size_t GameManager_InGamePlayerWeight      = 0x1B8;
    constexpr size_t GameManager_CurrentActionModifiers  = 0x228;
    constexpr size_t GameManager_WeatherCardPrefab       = 0x2F0;

    // CardData
    constexpr size_t CardData_CardName                   = 0x20;
    constexpr size_t CardData_CardType                   = 0x78;
    constexpr size_t CardData_ObjectWeight               = 0x7C;
    constexpr size_t CardData_WeightReductionWhenEquipped= 0x80;
    constexpr size_t CardData_CardTags                   = 0x88;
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
    constexpr size_t CardData_MaxLiquidCapacity          = 0x1CC;
    constexpr size_t CardData_CannotEmpty                = 0x1D0;
    constexpr size_t CardData_MaxWeightCapacity          = 0x21C;
    constexpr size_t CardData_ContentWeightReduction     = 0x220;
    constexpr size_t CardData_ExplorationResults         = 0x3E8;
    constexpr size_t CardData_IsWeapon                   = 0x408;
    constexpr size_t CardData_BaseClashValue             = 0x424;
    constexpr size_t CardData_WeaponReach                = 0x448;
    constexpr size_t CardData_WeaponDamage               = 0x44C;

    // DurabilityStat (inherits OptionalFloatValue : OptionalValue)
    constexpr size_t DurabilityStat_Active             = 0x10;
    constexpr size_t DurabilityStat_FloatValue         = 0x14;
    constexpr size_t DurabilityStat_CardStatName       = 0x18;
    constexpr size_t DurabilityStat_MaxValue           = 0x38;
    constexpr size_t DurabilityStat_RatePerDaytimePoint= 0x3C;
    constexpr size_t DurabilityStat_HasActionOnZero    = 0x58;
    constexpr size_t DurabilityStat_OnZero             = 0x60;
    constexpr size_t DurabilityStat_HasActionOnFull    = 0x68;
    constexpr size_t DurabilityStat_OnFull             = 0x70;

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
    constexpr size_t InGameCardBase_CardsInInventory       = 0x1D8;
    constexpr size_t InGameCardBase_CookingCards           = 0x1E0;
    constexpr size_t InGameCardBase_IsBlueprintInstance    = 0x256;

    // CookingCardStatus
    constexpr size_t CookingCardStatus_Card                = 0x10;
    constexpr size_t CookingCardStatus_CookedDuration      = 0x20;
    constexpr size_t CookingCardStatus_TargetDuration      = 0x24;
    constexpr size_t CookingCardStatus_HideCookingProgress = 0x28;
    constexpr size_t CookingCardStatus_SelfPaused          = 0x90;

    // ExplorationSaveData & ExplorationResult
    constexpr size_t ExplorationSaveData_CurrentExploration = 0x10;
    constexpr size_t ExplorationResult_TriggerValue         = 0x10;
    constexpr size_t ExplorationResult_Action               = 0x18;

    // GameStat & InGameStat & StatStatus & StatStatusGraphics
    constexpr size_t GameStat_GameName          = 0x20;
    constexpr size_t GameStat_BaseValue         = 0x60;
    constexpr size_t GameStat_MinMaxValue       = 0x64;
    constexpr size_t GameStat_BaseRatePerTick   = 0x6C;
    constexpr size_t GameStat_MinMaxRate        = 0x70;
    constexpr size_t GameStat_CannotBeInspected = 0x95;

    constexpr size_t InGameStat_StatModel       = 0x18;
    constexpr size_t InGameStat_StalenessValues = 0x20;
    constexpr size_t InGameStat_ModifierSources = 0x28;
    constexpr size_t InGameStat_CurrentStatuses = 0x40;
    constexpr size_t InGameStat_CurrentBaseRate = 0x48;
    constexpr size_t InGameStat_CurrentBaseValue= 0x54;

    constexpr size_t StatStatus_GameName        = 0x10;
    constexpr size_t StatStatus_Description     = 0x30;
    constexpr size_t StatStatus_ValueRange      = 0x60;
    constexpr size_t StatStatus_ParentStat      = 0xC0;

    constexpr size_t StatStatusGraphics_ModelStatus = 0x128;

    // IndexButton & DismantleActionButton & Popups
    constexpr size_t IndexButton_Index                            = 0x54;
    constexpr size_t DismantleActionButton_DropReport             = 0xE0;
    constexpr size_t DismantleActionButton_GM                     = 0x120;
    constexpr size_t InspectionPopup_DescriptionText              = 0x28;
    constexpr size_t InspectionPopup_CurrentCard                  = 0x178;
    constexpr size_t ExplorationPopup_ExplorationCard             = 0x20;
    constexpr size_t ExplorationPopup_CurrentPhase                = 0x1D4;
    constexpr size_t BlueprintConstructionPopup_CurrentBuildAction= 0x220;
    constexpr size_t BlueprintConstructionPopup_CurrentDeconAction= 0x230;

    // CardAction & DismantleCardAction
    constexpr size_t CardAction_ActionName           = 0x10;
    constexpr size_t CardAction_DaytimeCost          = 0x8C;
    constexpr size_t CardAction_ProducedCards        = 0x180;
    constexpr size_t CardAction_StatModifications    = 0x188;
    constexpr size_t CardAction_ReceivingCardChanges = 0x1E8;
    constexpr size_t CardAction_TotalDaytimeCost     = 0x2B0;
    constexpr size_t DismantleCardAction_MinMaxExplorationDrops = 0x2E0;
    constexpr size_t DismantleCardAction_ExplorationValue       = 0x2E8;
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

    constexpr uint32_t CardVisualsManager_GetPrefab = 0x0CA2B78;
    constexpr uint32_t InGameCardBase_set_BlocksRaycasts = 0x0D36AA4;
    constexpr uint32_t LocalizationManager_GetText  = 0x0C53B3C;

    // Tooltip & UI
    constexpr uint32_t Tooltip_AddTooltip            = 0x0C89554;
    constexpr uint32_t Tooltip_RemoveTooltip         = 0x0C89768;
    constexpr uint32_t TooltipProvider_SetTooltip    = 0x0C8ACF0;
    constexpr uint32_t TooltipProvider_CancelTooltip = 0x0C8AC98;
    constexpr uint32_t TMP_Text_get_text             = 0x108A3A4;
    constexpr uint32_t TMP_Text_set_text             = 0x108A4A4;
    constexpr uint32_t TMP_Text_set_overflowMode     = 0x108B9CC;
    constexpr uint32_t TMP_Text_get_pageToDisplay    = 0x108C318;
    constexpr uint32_t TMP_Text_set_pageToDisplay    = 0x108C320;
    constexpr uint32_t TMP_Text_get_textInfo         = 0x108C484;
    constexpr uint32_t TMP_Text_get_preferredHeight  = 0x108D0FC;
    constexpr uint32_t ContentSizeFitter_set_verticalFit = 0x1138C64;
    constexpr uint32_t LayoutGroup_get_preferredHeight   = 0x1158534;
    constexpr uint32_t RectTransform_get_rect_Injected      = 0x10EB758;
    constexpr uint32_t RectTransform_get_sizeDelta_Injected = 0x10EBBE4;
    constexpr uint32_t RectTransform_set_sizeDelta_Injected = 0x10EBC88;
    constexpr uint32_t RectTransformUtility_RectContains    = 0x1173C70; // (rect, Vector2, Camera)

    // Unity Core & Input
    constexpr uint32_t Component_GetComponent         = 0x10D3F94;
    constexpr uint32_t Component_GetComponentInParent = 0x10D41A4;
    constexpr uint32_t Object_get_name                = 0x10E5DB8;
    constexpr uint32_t Input_get_touchCount           = 0x111EB8C;
    constexpr uint32_t Input_GetTouch                 = 0x111E6A4;
    constexpr uint32_t Time_get_unscaledTime          = 0x10F663C;

    // GameManager & Card & Stat
    constexpr uint32_t GameManager_get_DraggedCard          = 0x0CEDF14;
    constexpr uint32_t GameManager_GetCollectionDropsReport = 0x0CFA684;
    constexpr uint32_t InGameCardBase_CardName              = 0x0D36674;
    constexpr uint32_t InGameCardBase_get_CurrentWeight     = 0x0D35F40;
    constexpr uint32_t InGameCardBase_InventoryWeight       = 0x0D3617C;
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
    constexpr uint32_t CardData_get_BlueprintResultWeight       = 0x0C30714;
    constexpr uint32_t CardData_GetWeightCapacity               = 0x0C30A5C;
    constexpr uint32_t InGameStat_get_SimpleCurrentValue        = 0x0C46000;
    constexpr uint32_t InGameStat_get_SimpleRatePerTick         = 0x0C461E8;
    constexpr uint32_t CardAction_get_HasSuccessfulDrop         = 0x0C2E720;
} // namespace rva

} // namespace csti
