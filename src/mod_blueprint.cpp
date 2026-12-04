// 扩展 B-6 (v5)：蓝图配方 & 成品用途透视增强 + TooltipProvider 基类统一分发器
// 严格遵循师父红线：
// 1. 纯只读静态数据结构读取，严禁调用 GetCollectionDropsReport；
// 2. 展开深度锁死为 1（成品仍为蓝图时绝不递归），成品上限 <= 3，主要动作上限 <= 6；
// 3. TooltipProvider 入口缓存 MenuCardPreview 的 Il2CppClass* 做 O(1) 快判，非目标子类零分配放行；
// 4. 严禁篡改原 MyTooltip，写入独立 g_preview_tooltip(Priority=0)，三字符串强制非空写屏障初始化；
// 5. Exit / Disable / GameManager.Awake 三处成对 RemoveTooltip + 清空 GCHandle。
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace csti {

void reset_tooltip_page() noexcept;
std::string build_blueprint_insight_text(void* card_model) noexcept;

using fn_void_1 = void (*)(void*, const void*);
fn_void_1 g_orig_tp_enter = nullptr;
fn_void_1 g_orig_tp_exit = nullptr;
fn_void_1 g_orig_tp_disable = nullptr;

namespace {

constexpr size_t kMaxBlueprintProducts = 3;
constexpr size_t kMaxCardActions = 6;
constexpr size_t kMaxDescUtf8Bytes = 240;

ManagedHandle g_preview_tooltip;
void* s_menu_card_preview_klass = nullptr;

void ensure_preview_klass() noexcept {
    if (!s_menu_card_preview_klass) {
        s_menu_card_preview_klass = find_class("Assembly-CSharp.dll", "", "MenuCardPreview");
    }
}

void remove_preview_tooltip_if_active() noexcept {
    void* tt = g_preview_tooltip.get();
    if (tt) {
        using fn_rem_tt = void (*)(void*, const void*);
        fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
    }
}

std::string trim_whitespace(const std::string& s) noexcept {
    size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

// 按 UTF-8 字符边界安全截断，避免截断多字节中文字符导致乱码
std::string truncate_utf8(const std::string& s, size_t max_bytes) noexcept {
    if (s.size() <= max_bytes) return s;
    size_t cut = max_bytes;
    while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0u) == 0x80u) {
        --cut;
    }
    return s.substr(0, cut) + "...";
}

std::string get_card_data_name(void* card_data) noexcept {
    if (!is_unity_alive(card_data)) return {};
    std::string n = trim_whitespace(read_localized_string(card_data, off::CardData_CardName));
    if (n.empty()) n = trim_whitespace(get_unity_object_name(card_data));
    return n;
}

std::string get_tab_group_name(void* tab_group) noexcept {
    if (!is_unity_alive(tab_group)) return {};
    std::string n = trim_whitespace(read_localized_string(tab_group, off::CardTabGroup_TabName));
    if (n.empty()) n = trim_whitespace(get_unity_object_name(tab_group));
    return n;
}

std::string get_card_tag_name(void* card_tag) noexcept {
    if (!is_unity_alive(card_tag)) return {};
    std::string n = trim_whitespace(read_localized_string(card_tag, off::CardTag_InGameName));
    if (n.empty()) n = trim_whitespace(get_unity_object_name(card_tag));
    return n;
}

std::string get_game_stat_name(void* game_stat) noexcept {
    if (!is_unity_alive(game_stat)) return {};
    std::string n = trim_whitespace(read_localized_string(game_stat, off::GameStat_GameName));
    if (n.empty()) n = trim_whitespace(get_unity_object_name(game_stat));
    return n;
}

std::string fmt_range_plain(Vector2 range) noexcept {
    if (std::fabs(range.x - range.y) < 0.0005f) {
        return fmt_float(range.x, false, 2);
    }
    return "[" + fmt_float(range.x, false, 2) + ", " + fmt_float(range.y, false, 2) + "]";
}

std::string fmt_drop_qty_prefix(Vector2Int qty) noexcept {
    int32_t lo = qty.x;
    int32_t hi = qty.y;
    if (lo <= 0 && hi <= 0) return "x1";
    if (lo > hi) std::swap(lo, hi);
    if (lo == hi) return "x" + std::to_string(lo);
    return "x[" + std::to_string(lo) + "~" + std::to_string(hi) + "]";
}

// 格式化单张非蓝图卡牌的用途与属性明细（复用于蓝图成品与 MenuCardPreview 普通卡预览）
void append_card_usage_lines(void* card_model, std::vector<std::string>& out, int indent) noexcept {
    if (!is_unity_alive(card_model)) return;

    // 1. 有效简介（过滤空白、"dsfse" 及与卡名完全重复的占位描述）
    std::string cname = get_card_data_name(card_model);
    std::string desc = trim_whitespace(read_localized_string(card_model, off::CardData_CardDescription));
    if (!desc.empty() && desc != "dsfse" && desc != cname) {
        out.push_back(fmt_indent_open(indent) + truncate_utf8(desc, kMaxDescUtf8Bytes) + "</indent>");
    }

    // 2. 重量 / 容量 / 容器减重 / 装备减重
    float obj_w = read_field<float>(card_model, off::CardData_ObjectWeight);
    float max_cap = read_field<float>(card_model, off::CardData_MaxWeightCapacity);
    float cont_red = read_field<float>(card_model, off::CardData_ContentWeightReduction);
    float eq_red = read_field<float>(card_model, off::CardData_WeightReductionWhenEquipped);

    std::vector<std::string> weight_parts;
    if (std::fabs(obj_w) > 0.0005f) {
        weight_parts.push_back(std::string(zh::kWeight) + " " + fmt_float(obj_w, false, 2));
    }
    if (max_cap > 0.0005f) {
        weight_parts.push_back(std::string(zh::kCapacity) + " " + fmt_float(max_cap, false, 2));
    }
    if (std::fabs(cont_red) > 0.0005f) {
        weight_parts.push_back(std::string(zh::kContentWeightRed) + " " + color_float(cont_red));
    }
    if (std::fabs(eq_red) > 0.0005f) {
        weight_parts.push_back(std::string(zh::kEquippedReduction) + " " + color_float(eq_red));
    }
    if (!weight_parts.empty()) {
        out.push_back(fmt_indent_open(indent) + join_lines(weight_parts, " / ") + "</indent>");
    }

    // 3. 武器属性
    if (read_field<uint8_t>(card_model, off::CardData_IsWeapon) != 0) {
        Vector2 clash = read_field<Vector2>(card_model, off::CardData_BaseClashValue);
        Vector2 dmg = read_field<Vector2>(card_model, off::CardData_WeaponDamage);
        float reach = read_field<float>(card_model, off::CardData_WeaponReach);
        out.push_back(fmt_weapon_stats(clash, dmg, reach, indent));
    }

    // 4. 6 部位非零护甲（ArmorValues 继承 System.Object，非 UnityEngine.Object，仅判非空）
    if (read_field<uint8_t>(card_model, off::CardData_IsArmor) != 0) {
        void* armor = read_field<void*>(card_model, off::CardData_ArmorValues);
        if (armor) {
            struct ArmorPart {
                const char* label;
                size_t offset;
            };
            static constexpr ArmorPart kParts[6] = {
                { zh::kArmorHead,  off::ArmorValues_HeadArmor  },
                { zh::kArmorTorso, off::ArmorValues_TorsoArmor },
                { zh::kArmorLArm,  off::ArmorValues_LArmArmor  },
                { zh::kArmorRArm,  off::ArmorValues_RArmArmor  },
                { zh::kArmorLLeg,  off::ArmorValues_LLegArmor  },
                { zh::kArmorRLeg,  off::ArmorValues_RLegArmor  },
            };
            std::vector<std::string> armor_parts;
            for (const auto& p : kParts) {
                float val = read_field<float>(armor, p.offset);
                if (std::fabs(val) > 0.0005f) {
                    armor_parts.push_back(std::string(p.label) + " " + color_float(val));
                }
            }
            if (!armor_parts.empty()) {
                out.push_back(fmt_basic_entry(zh::kArmorStats, join_lines(armor_parts, " / "), "yellow", indent));
            }
        }
    }

    // 5. 被动状态加成（CardData.PassiveStatEffects: StatModifier[]）
    auto* passive_stats = read_field<Il2CppArrayHeader*>(card_model, off::CardData_PassiveStatEffects);
    if (passive_stats && passive_stats->max_length > 0 && passive_stats->max_length <= 32) {
        const auto* arr = reinterpret_cast<const StatModifier*>(
            reinterpret_cast<const uint8_t*>(passive_stats) + 0x20);
        std::vector<std::string> stat_lines;
        for (uintptr_t i = 0; i < passive_stats->max_length; ++i) {
            std::string line = fmt_stat_modifier(arr[i], indent + 2);
            if (!is_whitespace_only(line)) {
                stat_lines.push_back(line);
            }
        }
        if (!stat_lines.empty()) {
            out.push_back(fmt_basic_entry(zh::kPassiveStatEffects, "", "yellow", indent));
            out.push_back(join_lines(stat_lines));
        }
    }

    // 6. 主要可用动作名（CardData.DismantleActions: List<DismantleCardAction>，去重且上限 <= 6）
    auto* act_list = read_field<Il2CppListHeader*>(card_model, off::CardData_DismantleActions);
    if (act_list && act_list->items && act_list->size > 0 && act_list->items->max_length > 0) {
        const uintptr_t limit = std::min<uintptr_t>(
            static_cast<uintptr_t>(act_list->size),
            std::min<uintptr_t>(act_list->items->max_length, 64u));
        auto* arr = reinterpret_cast<void* const*>(
            reinterpret_cast<const uint8_t*>(act_list->items) + 0x20);

        std::vector<std::string> shown_actions;
        std::vector<std::string> seen_actions;
        bool truncated = false;

        for (uintptr_t i = 0; i < limit; ++i) {
            void* act = arr[i];
            if (!act) continue;
            std::string aname = trim_whitespace(read_localized_string(act, off::CardAction_ActionName));
            if (aname.empty() || aname == "dsfse") continue;

            if (std::find(seen_actions.begin(), seen_actions.end(), aname) != seen_actions.end()) {
                continue;
            }
            seen_actions.push_back(aname);
            if (shown_actions.size() < kMaxCardActions) {
                shown_actions.push_back(aname);
            } else {
                truncated = true;
            }
        }
        if (!shown_actions.empty()) {
            std::string joined = join_lines(shown_actions, " / ");
            if (truncated) {
                joined += " / ...等共" + std::to_string(seen_actions.size()) + "项";
            }
            out.push_back(fmt_basic_entry(zh::kMainActions, joined, "yellow", indent));
        }
    }
}

// 格式化单个蓝图材料条目（支持 RequiredCard / RequiredTabGroup / RequiredLiquidContent / DontSpend）
std::string format_blueprint_element(const BlueprintElement& el) noexcept {
    std::string main_name;
    if (is_unity_alive(el.RequiredCard)) {
        main_name = get_card_data_name(el.RequiredCard);
    } else if (is_unity_alive(el.RequiredTabGroup)) {
        main_name = get_tab_group_name(el.RequiredTabGroup);
    }

    std::string liq_desc;
    if (el.RequiredLiquidContent.IsActive != 0) {
        std::string liq_name;
        if (is_unity_alive(el.RequiredLiquidContent.RequiredLiquid)) {
            liq_name = get_card_data_name(el.RequiredLiquidContent.RequiredLiquid);
        } else if (is_unity_alive(el.RequiredLiquidContent.RequiredGroup)) {
            liq_name = get_tab_group_name(el.RequiredLiquidContent.RequiredGroup);
        } else {
            liq_name = zh::kLiquid;
        }
        Vector2 q = el.RequiredLiquidContent.RequiredQuantity;
        if (std::fabs(q.x) > 0.0005f || std::fabs(q.y) > 0.0005f) {
            liq_desc = liq_name + " x" + fmt_range_plain(q);
        } else {
            liq_desc = liq_name;
        }
    }

    if (main_name.empty() && liq_desc.empty()) {
        return {};
    }

    std::string entry;
    if (!main_name.empty()) {
        int32_t qty = (el.RequiredQuantity > 0) ? el.RequiredQuantity : 1;
        entry = main_name + " x" + std::to_string(qty);
        if (!liq_desc.empty()) {
            entry += " (含" + liq_desc + ")";
        }
    } else {
        entry = liq_desc;
        if (el.RequiredQuantity > 1) {
            entry += " x" + std::to_string(el.RequiredQuantity);
        }
    }

    if (el.DontSpend != 0) {
        entry += " ";
        entry += zh::kDontSpend;
    }
    return entry;
}

// 蓝图解锁条件段落
void append_blueprint_unlock_section(void* card_model, std::vector<std::string>& sections) noexcept {
    std::vector<std::string> lines;

    // 1. 前置蓝图
    void* prereq = read_field<void*>(card_model, off::CardData_ExplicitBlueprintNeeded);
    if (is_unity_alive(prereq)) {
        std::string pn = get_card_data_name(prereq);
        if (!pn.empty()) {
            lines.push_back(fmt_basic_entry(zh::kPrereqBlueprint, pn, "yellow", 2));
        }
    }

    // 2. 所需卡牌条件（区分正常与 Inverted 取反）
    auto* card_conds = read_field<Il2CppArrayHeader*>(card_model, off::CardData_BlueprintCardConditions);
    if (card_conds && card_conds->max_length > 0 && card_conds->max_length <= 32) {
        const auto* arr = reinterpret_cast<const CardOnBoardCondition*>(
            reinterpret_cast<const uint8_t*>(card_conds) + 0x20);
        std::vector<std::string> need_cards;
        std::vector<std::string> excl_cards;
        for (uintptr_t i = 0; i < card_conds->max_length; ++i) {
            if (!is_unity_alive(arr[i].TriggerCard)) continue;
            std::string cn = get_card_data_name(arr[i].TriggerCard);
            if (cn.empty()) continue;
            if (arr[i].Inverted != 0) {
                excl_cards.push_back(cn);
            } else {
                need_cards.push_back(cn);
            }
        }
        if (!need_cards.empty()) {
            lines.push_back(fmt_basic_entry(zh::kNeedCard, join_lines(need_cards, " / "), "yellow", 2));
        }
        if (!excl_cards.empty()) {
            lines.push_back(fmt_basic_entry(zh::kExcludeCard, join_lines(excl_cards, " / "), "red", 2));
        }
    }

    // 3. 所需标签条件（区分正常与 Inverted 取反）
    auto* tag_conds = read_field<Il2CppArrayHeader*>(card_model, off::CardData_BlueprintTagConditions);
    if (tag_conds && tag_conds->max_length > 0 && tag_conds->max_length <= 32) {
        const auto* arr = reinterpret_cast<const TagOnBoardCondition*>(
            reinterpret_cast<const uint8_t*>(tag_conds) + 0x20);
        std::vector<std::string> need_tags;
        std::vector<std::string> excl_tags;
        for (uintptr_t i = 0; i < tag_conds->max_length; ++i) {
            if (!is_unity_alive(arr[i].TriggerTag)) continue;
            std::string tn = get_card_tag_name(arr[i].TriggerTag);
            if (tn.empty()) continue;
            if (arr[i].Inverted != 0) {
                excl_tags.push_back(tn);
            } else {
                need_tags.push_back(tn);
            }
        }
        if (!need_tags.empty()) {
            lines.push_back(fmt_basic_entry(zh::kNeedTag, join_lines(need_tags, " / "), "yellow", 2));
        }
        if (!excl_tags.empty()) {
            lines.push_back(fmt_basic_entry(zh::kExcludeTag, join_lines(excl_tags, " / "), "red", 2));
        }
    }

    // 4. 所需状态精确范围（StatValueTrigger[]）
    auto* stat_conds = read_field<Il2CppArrayHeader*>(card_model, off::CardData_BlueprintStatConditions);
    if (stat_conds && stat_conds->max_length > 0 && stat_conds->max_length <= 32) {
        const auto* arr = reinterpret_cast<const StatValueTrigger*>(
            reinterpret_cast<const uint8_t*>(stat_conds) + 0x20);
        for (uintptr_t i = 0; i < stat_conds->max_length; ++i) {
            if (!is_unity_alive(arr[i].Stat)) continue;
            std::string sn = get_game_stat_name(arr[i].Stat);
            if (sn.empty()) continue;
            lines.push_back(fmt_basic_entry(sn, fmt_range_plain(arr[i].TriggerRange), "yellow", 2));
        }
    }

    // 5. 太阳解锁消耗
    float suns = read_field<float>(card_model, off::CardData_BlueprintUnlockSunsCost);
    if (suns > 0.0005f) {
        lines.push_back(fmt_basic_entry(zh::kSunsCost, fmt_float(suns, false, 2), "yellow", 2));
    }

    if (!lines.empty()) {
        sections.push_back(fmt_basic_entry(zh::kUnlockConditions, "", "yellow", 0));
        sections.push_back(join_lines(lines));
    }
}

// 蓝图制作配方段落（阶段材料 + 建造耗时）
void append_blueprint_recipe_section(void* card_model, std::vector<std::string>& sections) noexcept {
    std::vector<std::vector<std::string>> stage_items;
    auto* stages = read_field<Il2CppArrayHeader*>(card_model, off::CardData_BlueprintStages);
    if (stages && stages->max_length > 0 && stages->max_length <= 32) {
        auto* stage_arr = reinterpret_cast<void* const*>(
            reinterpret_cast<const uint8_t*>(stages) + 0x20);
        for (uintptr_t s = 0; s < stages->max_length; ++s) {
            void* stage = stage_arr[s];
            if (!stage) continue; // BlueprintStage 继承 System.Object，非 UnityEngine.Object
            auto* elems = read_field<Il2CppArrayHeader*>(stage, off::BlueprintStage_RequiredElements);
            if (!elems || elems->max_length == 0 || elems->max_length > 32) continue;

            const auto* el_arr = reinterpret_cast<const BlueprintElement*>(
                reinterpret_cast<const uint8_t*>(elems) + 0x20);
            std::vector<std::string> items;
            for (uintptr_t e = 0; e < elems->max_length; ++e) {
                std::string desc = format_blueprint_element(el_arr[e]);
                if (!desc.empty()) {
                    items.push_back(desc);
                }
            }
            if (!items.empty()) {
                stage_items.push_back(std::move(items));
            }
        }
    }

    int32_t build_cost = read_field<int32_t>(card_model, off::CardData_BuildingDaytimeCost);
    if (stage_items.empty() && build_cost <= 0) return;

    std::vector<std::string> lines;
    if (stage_items.size() == 1) {
        for (const auto& item : stage_items[0]) {
            lines.push_back(fmt_indent_open(2) + "• " + item + "</indent>");
        }
    } else if (stage_items.size() > 1) {
        for (size_t idx = 0; idx < stage_items.size(); ++idx) {
            lines.push_back(fmt_basic_entry(
                std::string(zh::kStagePrefix) + " " + std::to_string(idx + 1), "", "yellow", 2));
            for (const auto& item : stage_items[idx]) {
                lines.push_back(fmt_indent_open(4) + "• " + item + "</indent>");
            }
        }
    }

    if (build_cost > 0) {
        lines.push_back(fmt_basic_entry(zh::kBuildTime, fmt_ticks(static_cast<float>(build_cost)), "yellow", 2));
    }

    if (!lines.empty()) {
        sections.push_back(fmt_basic_entry(zh::kCraftRecipe, "", "yellow", 0));
        sections.push_back(join_lines(lines));
    }
}

// 蓝图成品与用途段落（深度严格锁死为 1，上限 <= 3 个成品）
void append_blueprint_products_section(void* card_model, std::vector<std::string>& sections) noexcept {
    auto* results = read_field<Il2CppArrayHeader*>(card_model, off::CardData_BlueprintResult);
    if (!results || results->max_length == 0 || results->max_length > 64) return;

    const auto* arr = reinterpret_cast<const CardDrop*>(
        reinterpret_cast<const uint8_t*>(results) + 0x20);

    struct ValidDrop {
        void* card;
        Vector2Int qty;
        std::string name;
    };
    std::vector<ValidDrop> valid_drops;
    for (uintptr_t i = 0; i < results->max_length; ++i) {
        if (!is_unity_alive(arr[i].DroppedCard)) continue;
        std::string pname = get_card_data_name(arr[i].DroppedCard);
        if (pname.empty()) continue;
        valid_drops.push_back({arr[i].DroppedCard, arr[i].Quantity, std::move(pname)});
    }
    if (valid_drops.empty()) return;

    std::vector<std::string> lines;
    const size_t show_count = std::min(valid_drops.size(), kMaxBlueprintProducts);
    for (size_t i = 0; i < show_count; ++i) {
        const auto& vd = valid_drops[i];
        int32_t prod_type = read_field<int32_t>(vd.card, off::CardData_CardType);
        std::string header_qty = fmt_drop_qty_prefix(vd.qty);

        if (prod_type == off::kCardTypes_Blueprint) {
            // 红线：展开深度锁死为 1，成品自身仍为蓝图时严禁递归展开其配方/成品
            lines.push_back(fmt_basic_entry(header_qty, vd.name + " " + zh::kBlueprintSubTag, "green", 2));
        } else {
            lines.push_back(fmt_basic_entry(header_qty, vd.name, "green", 2));
            append_card_usage_lines(vd.card, lines, 4);
        }
    }

    if (valid_drops.size() > kMaxBlueprintProducts) {
        lines.push_back(fmt_indent_open(2) + "...等共" + std::to_string(valid_drops.size()) + "项</indent>");
    }

    if (!lines.empty()) {
        sections.push_back(fmt_basic_entry(zh::kProductAndUsage, "", "yellow", 0));
        sections.push_back(join_lines(lines));
    }
}

void handle_menu_card_preview_hover(void* self) noexcept {
    // 1. 遵循原版开关：NoTooltip 为 true 时直接跳过
    if (read_field<uint8_t>(self, off::MenuCardPreview_NoTooltip) != 0) return;

    void* card_data = read_field<void*>(self, off::MenuCardPreview_AssociatedCard);
    if (!is_unity_alive(card_data)) return;

    std::string insight = build_blueprint_insight_text(card_data);
    if (is_whitespace_only(insight)) return;

    // 2. 只读读取原 MyTooltip（严禁篡改原 MyTooltip，过滤 dsfse 与哨兵残留）
    std::string org_title;
    std::string org_content;
    std::string org_hold;
    void* my_tt = read_field<void*>(self, off::TooltipProvider_MyTooltip);
    if (my_tt) {
        org_title = il2cpp_string_to_utf8(read_field<Il2CppString*>(my_tt, off::TooltipText_TooltipTitle));
        org_content = il2cpp_string_to_utf8(read_field<Il2CppString*>(my_tt, off::TooltipText_TooltipContent));
        org_hold = il2cpp_string_to_utf8(read_field<Il2CppString*>(my_tt, off::TooltipText_HoldText));
        if (org_content == "dsfse") org_content.clear();
        org_content = strip_sentinel_suffix(org_content, kActionInjectSentinel);
    }
    if (org_title.empty()) {
        org_title = get_card_data_name(card_data);
    }

    std::string final_content = org_content.empty()
        ? ("<size=75%>" + insight + "</size>")
        : (org_content + kActionInjectSentinel + "\n<size=75%>" + insight + "</size>");

    // 3. 写入独立 g_preview_tooltip(Priority=0)，先 Remove 再 Add 确保处于末尾顶层渲染
    remove_preview_tooltip_if_active();
    void* tt = g_preview_tooltip.get();
    if (!tt) {
        tt = create_tooltip_text(org_title, final_content, 0, org_hold);
        if (tt) g_preview_tooltip.set(tt);
    } else {
        write_value_field<int32_t>(tt, off::TooltipText_Priority, 0);
        write_value_field<float>(tt, off::TooltipText_NormalizedHoldTime, 0.0f);
        update_tooltip_text(tt, org_title, final_content, org_hold);
    }
    if (tt) {
        using fn_add_tt = void (*)(void*, const void*);
        fn_at<fn_add_tt>(rva::Tooltip_AddTooltip)(tt, nullptr);
    }
}

} // namespace

// 对外公开：供 mod_card.cpp（入口 1）及 MenuCardPreview（入口 2）复用
std::string build_blueprint_insight_text(void* card_model) noexcept {
    if (!is_unity_alive(card_model)) return {};

    const int32_t card_type = read_field<int32_t>(card_model, off::CardData_CardType);
    std::vector<std::string> sections;

    if (card_type == off::kCardTypes_Blueprint) {
        append_blueprint_unlock_section(card_model, sections);
        append_blueprint_recipe_section(card_model, sections);
        append_blueprint_products_section(card_model, sections);
    } else {
        std::vector<std::string> usage_lines;
        append_card_usage_lines(card_model, usage_lines, 2);
        if (!usage_lines.empty()) {
            sections.push_back(fmt_basic_entry(zh::kCardUsage, "", "yellow", 0));
            sections.push_back(join_lines(usage_lines));
        }
    }

    return join_lines(sections);
}

void reset_blueprint_mod_cache() noexcept {
    remove_preview_tooltip_if_active();
    g_preview_tooltip.reset();
}

void hook_tp_onhoverenter(void* self, const void* method) noexcept {
    if (g_orig_tp_enter) {
        g_orig_tp_enter(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        ensure_preview_klass();

        // 性能红线：缓存 MenuCardPreview 的 Il2CppClass* 做 O(1) 快判，非目标子类零分配直接放行
        if (s_menu_card_preview_klass && is_instance_of(self, s_menu_card_preview_klass)) {
            handle_menu_card_preview_hover(self);
            return;
        }

        // [Phase 2B 扩展分发点] 后续若需扩展其他 TooltipProvider 子类，可在此按缓存 Il2CppClass* 继续分支分发
    } catch (...) {}
}

void hook_tp_onhoverexit(void* self, const void* method) noexcept {
    try {
        if (self) {
            ensure_preview_klass();
            if (s_menu_card_preview_klass && is_instance_of(self, s_menu_card_preview_klass)) {
                remove_preview_tooltip_if_active();
                reset_tooltip_page();
            }
            // [Phase 2B 扩展分发点] 其他 TooltipProvider 子类退出清理
        }
    } catch (...) {}

    if (g_orig_tp_exit) {
        g_orig_tp_exit(self, method);
    }
}

void hook_tp_ondisable(void* self, const void* method) noexcept {
    try {
        if (self) {
            ensure_preview_klass();
            if (s_menu_card_preview_klass && is_instance_of(self, s_menu_card_preview_klass)) {
                remove_preview_tooltip_if_active();
                reset_tooltip_page();
            }
            // [Phase 2B 扩展分发点] 其他 TooltipProvider 子类禁用清理
        }
    } catch (...) {}

    if (g_orig_tp_disable) {
        g_orig_tp_disable(self, method);
    }
}

} // namespace csti
