// 编译期内置简体中文词典（零文件 IO，100% 对齐 CstiDetailedCardProgress locale/简体中文.csv）
#pragma once
#include <cstdint>

namespace csti::zh {

constexpr const char* kBlueprintResultWeight = "蓝图结果重量";
constexpr const char* kEquippedReduction     = "装备减重";
constexpr const char* kInventoryWeight       = "内容物重量";
constexpr const char* kCapacity              = "容量";
constexpr const char* kWeightReduction       = "减重";
constexpr const char* kReduction             = "减成";
constexpr const char* kBase                  = "基础值";
constexpr const char* kSpoilage              = "变质";
constexpr const char* kUsage                 = "用量";
constexpr const char* kFuel                  = "燃料";
constexpr const char* kProgress              = "进度";
constexpr const char* kLiquid                = "液体";
constexpr const char* kSpecial1              = "特殊1";
constexpr const char* kSpecial2              = "特殊2";
constexpr const char* kSpecial3              = "特殊3";
constexpr const char* kSpecial4              = "特殊4";
constexpr const char* kCooking               = "烹饪";
constexpr const char* kEquipped              = "已装备";
constexpr const char* kActionStaleness       = "重复动作减益";
constexpr const char* kTime                  = "时间";
constexpr const char* kActionWeight          = "权重";
constexpr const char* kWeight                = "重量";
constexpr const char* kEst                   = "剩余";
constexpr const char* kRate                  = "速率";
constexpr const char* kRecipe                = "菜谱";
constexpr const char* kProducing             = "产生";
constexpr const char* kDay                   = "天";
constexpr const char* kHour                  = "时";
constexpr const char* kTick                  = "刻";
constexpr const char* kLiquidQuantityChange  = "液体量";
constexpr const char* kStatModifier          = "状态修正";
constexpr const char* kTimeCostModifiers     = "时间消耗影响";
constexpr const char* kCardStateChange       = "卡牌状态变更";
constexpr const char* kGivenCardStateChange  = "发起方卡牌状态变更";
constexpr const char* kCardDrops             = "卡牌掉落";
constexpr const char* kTransformInto         = "转变为";
constexpr const char* kDestroy               = "销毁";
constexpr const char* kModifyLiquid          = "修改液体";
constexpr const char* kLiquidDrops           = "液体掉落";
constexpr const char* kExplorationDropsCount = "探索掉落数量";
constexpr const char* kCurrentExploration    = "当前探索";
constexpr const char* kExplorationValue      = "探索值";
constexpr const char* kOnFullTitle           = "在为满时";
constexpr const char* kOnZeroTitle           = "在为空时";
constexpr const char* kWeaponStats           = "武器属性";
constexpr const char* kWeaponClash           = "攻击力";
constexpr const char* kWeaponDamage          = "伤害";
constexpr const char* kWeaponReach           = "距离";
constexpr const char* kPaused                = "已暂停";
constexpr const char* kUnknownCard           = "未知卡牌(可能为环境)";

// v5 蓝图配方与成品用途透视词条
constexpr const char* kUnlockConditions      = "解锁条件";
constexpr const char* kPrereqBlueprint       = "前置蓝图";
constexpr const char* kNeedCard              = "需要卡牌";
constexpr const char* kExcludeCard           = "不可持有";
constexpr const char* kNeedTag               = "需要标签";
constexpr const char* kExcludeTag            = "不可拥有标签";
constexpr const char* kSunsCost              = "太阳解锁";
constexpr const char* kCraftRecipe           = "制作配方";
constexpr const char* kStagePrefix           = "阶段";
constexpr const char* kDontSpend             = "(不消耗)";
constexpr const char* kBuildTime             = "建造耗时";
constexpr const char* kProductAndUsage       = "成品与用途";
constexpr const char* kCardUsage             = "用途与属性";
constexpr const char* kContentWeightRed      = "容器减重";
constexpr const char* kArmorStats            = "护甲防护";
constexpr const char* kArmorHead             = "头";
constexpr const char* kArmorTorso            = "躯干";
constexpr const char* kArmorLArm             = "左臂";
constexpr const char* kArmorRArm             = "右臂";
constexpr const char* kArmorLLeg             = "左腿";
constexpr const char* kArmorRLeg             = "右腿";
constexpr const char* kPassiveStatEffects    = "被动状态加成";
constexpr const char* kMainActions           = "主要动作";
constexpr const char* kBlueprintSubTag       = "(蓝图)";

// CardTypes 枚举紧凑中文标签（对齐 PC 原版 (CardType)CardName 语义）
inline const char* card_type_name(int32_t card_type) noexcept {
    switch (card_type) {
        case 0:  return "物品";
        case 1:  return "基地";
        case 2:  return "地点";
        case 3:  return "事件";
        case 4:  return "环境";
        case 5:  return "天气";
        case 6:  return "手牌";
        case 7:  return "蓝图";
        case 8:  return "探索";
        case 9:  return "液体";
        case 10: return "设施";
        case 11: return "灾害";
        default: return "卡牌";
    }
}

} // namespace csti::zh
