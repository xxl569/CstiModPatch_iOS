// 扩展 B-3：卡牌详细进度 / 8 类耐久与速率 / 烹饪 / 武器属性 / 装备负重（含纯原生脏比对节流）
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace csti {

void reset_tooltip_page() noexcept;

using fn_void_1 = void (*)(void*, const void*);
using fn_void_2 = void (*)(void*, void*, const void*);

fn_void_1 g_orig_card_onhoverenter = nullptr;
fn_void_1 g_orig_card_onhoverexit = nullptr;
fn_void_2 g_orig_dragcard_onenddrag = nullptr;
fn_void_2 g_orig_inspection_setup = nullptr;
fn_void_1 g_orig_equip_update = nullptr;
fn_void_1 g_orig_equip_ondisable = nullptr;

namespace {

ManagedHandle g_card_tooltip;
ManagedHandle g_equip_tooltip;

struct EquipDirtySig {
    bool valid = false;
    void* equip_btn = nullptr;
    uint32_t cur_bits = 0;
    uint32_t max_bits = 0;
    uint8_t hovered = 0;
};
EquipDirtySig g_equip_sig{};

inline uint32_t f2bits(float f) noexcept {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}

std::string get_card_display_name(void* card_base, void* card_model) noexcept {
    if (is_unity_alive(card_base)) {
        using fn_name = Il2CppString* (*)(void*, bool, const void*);
        Il2CppString* s = fn_at<fn_name>(rva::InGameCardBase_CardName)(card_base, false, nullptr);
        std::string n = il2cpp_string_to_utf8(s);
        if (!n.empty()) return n;
    }
    if (is_unity_alive(card_model)) {
        return read_localized_string(card_model, off::CardData_CardName);
    }
    return {};
}

// 常见英文耐久属性名汉化兜底（防止部分无 LocalizationKey 的卡牌显示生僻英文）
std::string translate_common_en_label(const std::string& raw, const char* fallback_zh) noexcept {
    if (raw.empty()) return fallback_zh;
    std::string lo = to_lower_ascii(raw);
    if (lo == "spoilage" || lo == "freshness" || lo == "decay") return zh::kSpoilage;
    if (lo == "usage" || lo == "durability" || lo == "uses" || lo == "wear") return zh::kUsage;
    if (lo == "fuel" || lo == "fire" || lo == "burn") return zh::kFuel;
    if (lo == "progress" || lo == "charges" || lo == "growth") return zh::kProgress;
    if (lo == "liquid" || lo == "water") return zh::kLiquid;
    return raw;
}

// 格式化单条耐久/属性（当前/上限、总速率、预计满/空耗时、OnZero/OnFull 预告）
void append_durability_line(
    std::vector<std::string>& lines,
    const char* default_label,
    void* dur_stat,
    float cur_val,
    float total_rate,
    bool invert_rate_color = false
) noexcept {
    if (!dur_stat) return;
    uint8_t active = read_field<uint8_t>(dur_stat, off::DurabilityStat_Active);
    if (!active) return;

    float max_val = read_field<float>(dur_stat, off::DurabilityStat_MaxValue);
    if (max_val <= 0.0f) {
        max_val = read_field<float>(dur_stat, off::DurabilityStat_FloatValue);
    }
    std::string label = translate_common_en_label(
        read_localized_string(dur_stat, off::DurabilityStat_CardStatName),
        default_label);

    std::string val_str = fmt_float(cur_val, false, 1);
    if (max_val > 0.0f) {
        val_str += "/" + fmt_float(max_val, false, 1);
        val_str += " (" + fmt_percent(cur_val / max_val, 0) + ")";
    }

    if (std::fabs(total_rate) > 0.0005f) {
        val_str += "  " + color_float(total_rate, true, invert_rate_color) + "/" + zh::kTick;
        if (total_rate < 0.0f && cur_val > 0.0f) {
            float ticks_left = cur_val / (-total_rate);
            val_str += "  [" + std::string(zh::kEst) + " " + fmt_ticks(ticks_left) + "]";
        } else if (total_rate > 0.0f && max_val > cur_val) {
            float ticks_left = (max_val - cur_val) / total_rate;
            val_str += "  [" + std::string(zh::kEst) + " " + fmt_ticks(ticks_left) + "]";
        }
    }
    lines.push_back(fmt_entry(label, val_str));

    // OnZero / OnFull 触发预告（仅展示紧凑摘要）
    uint8_t has_zero = read_field<uint8_t>(dur_stat, off::DurabilityStat_HasActionOnZero);
    if (has_zero) {
        void* on_zero = read_field<void*>(dur_stat, off::DurabilityStat_OnZero);
        if (on_zero) {
            std::string act_name = read_localized_string(on_zero, off::CardAction_ActionName);
            if (!act_name.empty()) {
                lines.push_back(fmt_entry(zh::kOnZeroTitle, "<color=#FFD966>" + act_name + "</color>", 2));
            }
        }
    }
    uint8_t has_full = read_field<uint8_t>(dur_stat, off::DurabilityStat_HasActionOnFull);
    if (has_full) {
        void* on_full = read_field<void*>(dur_stat, off::DurabilityStat_OnFull);
        if (on_full) {
            std::string act_name = read_localized_string(on_full, off::CardAction_ActionName);
            if (!act_name.empty()) {
                lines.push_back(fmt_entry(zh::kOnFullTitle, "<color=#FFD966>" + act_name + "</color>", 2));
            }
        }
    }
}

std::string build_card_detail_text(void* card_base) noexcept {
    if (!is_unity_alive(card_base)) return {};
    void* model = read_field<void*>(card_base, off::InGameCardBase_CardModel);
    if (!is_unity_alive(model)) return {};

    std::vector<std::string> lines;

    // 1. 重量 / 容量 / 装备减重 / 蓝图结果重量
    using fn_f0 = float (*)(void*, const void*);
    using fn_f_bool = float (*)(void*, bool, const void*);
    using fn_f_f = float (*)(void*, float, const void*);

    int32_t card_type = read_field<int32_t>(model, off::CardData_CardType);
    if (card_type == off::kCardTypes_Blueprint) {
        float bp_w = fn_at<fn_f0>(rva::CardData_get_BlueprintResultWeight)(model, nullptr);
        if (std::fabs(bp_w) > 0.001f) {
            lines.push_back(fmt_entry(zh::kBlueprintResultWeight, fmt_float(bp_w)));
        }
    } else {
        float cur_w = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentWeight)(card_base, nullptr);
        if (std::fabs(cur_w) > 0.001f) {
            lines.push_back(fmt_entry(zh::kWeight, fmt_float(cur_w)));
        }
    }

    float eq_red = read_field<float>(model, off::CardData_WeightReductionWhenEquipped);
    if (std::fabs(eq_red) > 0.001f) {
        lines.push_back(fmt_entry(zh::kEquippedReduction, color_float(eq_red, true)));
    }

    float cap_bonus = read_field<float>(card_base, off::InGameCardBase_WeightCapacityBonus);
    float max_cap = fn_at<fn_f_f>(rva::CardData_GetWeightCapacity)(model, cap_bonus, nullptr);
    if (max_cap > 0.001f) {
        float inv_w = fn_at<fn_f_bool>(rva::InGameCardBase_InventoryWeight)(card_base, false, nullptr);
        float c_red = read_field<float>(model, off::CardData_ContentWeightReduction);
        std::string cap_str = fmt_float(inv_w) + "/" + fmt_float(max_cap);
        if (std::fabs(c_red) > 0.001f) {
            cap_str += " (" + std::string(zh::kWeightReduction) + " " + fmt_float(c_red) + ")";
        }
        lines.push_back(fmt_entry(zh::kCapacity, cap_str));
    }

    // 2. 烹饪队列进度
    auto* cooking = read_field<Il2CppListHeader*>(card_base, off::InGameCardBase_CookingCards);
    if (cooking && cooking->items && cooking->size > 0 && cooking->size <= 32) {
        auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cooking->items) + 0x20);
        for (int32_t i = 0; i < cooking->size; ++i) {
            void* st = arr[i];
            if (!st) continue;
            uint8_t hide = read_field<uint8_t>(st, off::CookingCardStatus_HideCookingProgress);
            if (hide) continue;
            int32_t cooked = read_field<int32_t>(st, off::CookingCardStatus_CookedDuration);
            int32_t target = read_field<int32_t>(st, off::CookingCardStatus_TargetDuration);
            if (target <= 0) continue;
            void* sub_card = read_field<void*>(st, off::CookingCardStatus_Card);
            std::string sub_name = get_card_display_name(sub_card, nullptr);
            uint8_t paused = read_field<uint8_t>(st, off::CookingCardStatus_SelfPaused);
            std::string cstr = std::to_string(cooked) + "/" + std::to_string(target) + zh::kTick;
            if (target > cooked) {
                cstr += " [" + std::string(zh::kEst) + " " + fmt_ticks(static_cast<float>(target - cooked)) + "]";
            }
            if (paused) cstr += std::string(" (") + zh::kPaused + ")";
            lines.push_back(fmt_entry(std::string(zh::kCooking) + (sub_name.empty() ? "" : (" " + sub_name)), cstr));
        }
    }

    // 3. 8 类耐久与速率
    auto get_rate = [&](uint32_t getter_rva) -> float {
        return fn_at<fn_f0>(getter_rva)(card_base, nullptr);
    };

    append_durability_line(lines, zh::kSpoilage,
        read_field<void*>(model, off::CardData_SpoilageTime),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpoilage),
        get_rate(rva::InGameCardBase_get_CurrentSpoilageRate));

    append_durability_line(lines, zh::kUsage,
        read_field<void*>(model, off::CardData_UsageDurability),
        read_field<float>(card_base, off::InGameCardBase_CurrentUsageDurability),
        get_rate(rva::InGameCardBase_get_CurrentUsageRate));

    append_durability_line(lines, zh::kFuel,
        read_field<void*>(model, off::CardData_FuelCapacity),
        read_field<float>(card_base, off::InGameCardBase_CurrentFuel),
        get_rate(rva::InGameCardBase_get_CurrentFuelRate));

    append_durability_line(lines, zh::kProgress,
        read_field<void*>(model, off::CardData_Progress),
        read_field<float>(card_base, off::InGameCardBase_CurrentProgress),
        get_rate(rva::InGameCardBase_get_CurrentConsumableRate));

    append_durability_line(lines, zh::kSpecial1,
        read_field<void*>(model, off::CardData_SpecialDurability1),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial1),
        get_rate(rva::InGameCardBase_get_CurrentSpecial1Rate));

    append_durability_line(lines, zh::kSpecial2,
        read_field<void*>(model, off::CardData_SpecialDurability2),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial2),
        get_rate(rva::InGameCardBase_get_CurrentSpecial2Rate));

    append_durability_line(lines, zh::kSpecial3,
        read_field<void*>(model, off::CardData_SpecialDurability3),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial3),
        get_rate(rva::InGameCardBase_get_CurrentSpecial3Rate));

    append_durability_line(lines, zh::kSpecial4,
        read_field<void*>(model, off::CardData_SpecialDurability4),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial4),
        get_rate(rva::InGameCardBase_get_CurrentSpecial4Rate));

    // 4. 液体量与蒸发速率
    void* liq = read_field<void*>(card_base, off::InGameCardBase_ContainedLiquid);
    float max_liq = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentMaxLiquidQty)(card_base, nullptr);
    if (is_unity_alive(liq) || max_liq > 0.001f) {
        float cur_liq = is_unity_alive(liq)
            ? read_field<float>(liq, off::InGameCardBase_CurrentLiquidQuantity)
            : read_field<float>(card_base, off::InGameCardBase_CurrentLiquidQuantity);
        float evap = is_unity_alive(liq)
            ? fn_at<fn_f0>(rva::InGameCardBase_get_CurrentEvaporationRate)(liq, nullptr)
            : get_rate(rva::InGameCardBase_get_CurrentEvaporationRate);
        if (max_liq > 0.001f || cur_liq > 0.001f) {
            std::string llabel = is_unity_alive(liq) ? get_card_display_name(liq, nullptr) : std::string(zh::kLiquid);
            std::string lval = fmt_float(cur_liq, false, 1);
            if (max_liq > 0.001f) lval += "/" + fmt_float(max_liq, false, 1);
            if (std::fabs(evap) > 0.0005f) {
                lval += "  " + color_float(evap, true) + "/" + zh::kTick;
                if (evap < 0.0f && cur_liq > 0.0f) {
                    lval += "  [" + std::string(zh::kEst) + " " + fmt_ticks(cur_liq / (-evap)) + "]";
                }
            }
            lines.push_back(fmt_entry(llabel, lval));
        }
    }

    // 5. 武器属性
    uint8_t is_weapon = read_field<uint8_t>(model, off::CardData_IsWeapon);
    if (is_weapon) {
        Vector2 clash = read_field<Vector2>(model, off::CardData_BaseClashValue);
        Vector2 dmg = read_field<Vector2>(model, off::CardData_WeaponDamage);
        float reach = read_field<float>(model, off::CardData_WeaponReach);
        std::string ws = std::string(zh::kWeaponClash) + " " + fmt_float(clash.x) + "~" + fmt_float(clash.y)
                       + " | " + zh::kWeaponDamage + " " + fmt_float(dmg.x) + "~" + fmt_float(dmg.y)
                       + " | " + zh::kWeaponReach + " " + fmt_float(reach);
        lines.push_back(fmt_entry(zh::kWeaponStats, ws));
    }

    std::string result;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i > 0) result += "\n";
        result += lines[i];
    }
    return result;
}

} // namespace

void reset_card_mod_cache() noexcept {
    g_card_tooltip.reset();
    g_equip_tooltip.reset();
    g_equip_sig = EquipDirtySig{};
}

void hook_card_onhoverenter(void* self, const void* method) noexcept {
    // Prefix 模式：直接通过原生 TooltipProvider.SetTooltip 写入 self->MyTooltip，
    // 再交由原版 OnHoverEnter 优雅送入 Tooltip.AddTooltip（彻底根治 dsfse 占位与 Priority 冲突）
    try {
        if (is_unity_alive(self)) {
            std::string detail = build_card_detail_text(self);
            if (!detail.empty()) {
                void* model = read_field<void*>(self, off::InGameCardBase_CardModel);
                std::string title = get_card_display_name(self, model);
                std::string rich_body = "<size=78%>" + detail + "</size>";

                using fn_set_tt = void (*)(void*, Il2CppString*, Il2CppString*, Il2CppString*, int32_t, const void*);
                fn_at<fn_set_tt>(rva::TooltipProvider_SetTooltip)(
                    self,
                    new_il2cpp_string(title),
                    new_il2cpp_string(rich_body),
                    new_il2cpp_string(""),
                    0,
                    nullptr);
            }
        }
    } catch (...) {}

    if (g_orig_card_onhoverenter) {
        g_orig_card_onhoverenter(self, method);
    }
}

void hook_card_onhoverexit(void* self, const void* method) noexcept {
    try {
        void* tt = g_card_tooltip.get();
        if (tt) {
            using fn_rem_tt = void (*)(void*, const void*);
            fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
        }
        reset_tooltip_page();
    } catch (...) {}

    if (g_orig_card_onhoverexit) {
        g_orig_card_onhoverexit(self, method);
    }
}

void hook_dragcard_onenddrag(void* self, void* pointer, const void* method) noexcept {
    try {
        void* tt = g_card_tooltip.get();
        if (tt) {
            using fn_rem_tt = void (*)(void*, const void*);
            fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
        }
    } catch (...) {}

    if (g_orig_dragcard_onenddrag) {
        g_orig_dragcard_onenddrag(self, pointer, method);
    }
}

void hook_inspection_setup(void* self, void* card_base, const void* method) noexcept {
    if (g_orig_inspection_setup) {
        g_orig_inspection_setup(self, card_base, method);
    }
    try {
        if (!is_unity_alive(self) || !is_unity_alive(card_base)) return;
        std::string detail = build_card_detail_text(card_base);
        if (detail.empty()) return;

        void* desc_tmp = read_field<void*>(self, off::InspectionPopup_DescriptionText);
        if (!is_unity_alive(desc_tmp)) return;

        static constexpr const char* kDetailSep = "\n<color=#88CCFF>--- 详细数值 ---</color>\n";
        auto* cur_str = read_field<Il2CppString*>(desc_tmp, off::TMP_Text_m_text);
        std::string base = il2cpp_string_to_utf8(cur_str);
        // 防重复叠写：若已含分隔符则先剥离旧块再追加
        auto sep_pos = base.find(kDetailSep);
        if (sep_pos != std::string::npos) {
            base.resize(sep_pos);
        }
        std::string merged = base + kDetailSep + "<size=82%>" + detail + "</size>";
        Il2CppString* new_s = new_il2cpp_string(merged);
        if (new_s) {
            using fn_set_text = void (*)(void*, Il2CppString*, const void*);
            fn_at<fn_set_text>(rva::TMP_Text_set_text)(desc_tmp, new_s, nullptr);
        }
    } catch (...) {}
}

void hook_equip_update(void* self, const void* method) noexcept {
    if (g_orig_equip_update) {
        g_orig_equip_update(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        uint8_t hovered = read_field<uint8_t>(self, off::TooltipProvider_IsHovered);
        if (!hovered) {
            if (g_equip_sig.valid && g_equip_sig.hovered) {
                void* tt = g_equip_tooltip.get();
                if (tt) {
                    using fn_rem_tt = void (*)(void*, const void*);
                    fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
                }
                g_equip_sig.hovered = 0;
            }
            return;
        }

        void* gm = g_cached_game_manager.get();
        if (!is_unity_alive(gm)) return;
        void* weight_stat = read_field<void*>(gm, off::GameManager_InGamePlayerWeight);
        if (!weight_stat) return;
        void* stat_model = read_field<void*>(weight_stat, off::InGameStat_StatModel);
        if (!is_unity_alive(stat_model)) return;

        using fn_f0 = float (*)(void*, const void*);
        float cur_w = fn_at<fn_f0>(rva::InGameStat_get_SimpleCurrentValue)(weight_stat, nullptr);
        Vector2 minmax = read_field<Vector2>(stat_model, off::GameStat_MinMaxValue);

        // 纯原生值类型脏比对：无变化则零分配直接返回
        uint32_t cb = f2bits(cur_w);
        uint32_t mb = f2bits(minmax.y);
        if (g_equip_sig.valid && g_equip_sig.equip_btn == self &&
            g_equip_sig.hovered == 1 && g_equip_sig.cur_bits == cb && g_equip_sig.max_bits == mb) {
            return;
        }
        g_equip_sig = {true, self, cb, mb, 1};

        std::string content = fmt_entry(zh::kWeight, fmt_float(cur_w, false, 1) + "/" + fmt_float(minmax.y, false, 1));
        void* tt = g_equip_tooltip.get();
        if (!tt) {
            tt = create_tooltip_text(zh::kEquipped, content, 0);
            if (!tt) return;
            g_equip_tooltip.set(tt);
        } else {
            update_tooltip_text(tt, zh::kEquipped, content);
        }
        using fn_add_tt = void (*)(void*, const void*);
        fn_at<fn_add_tt>(rva::Tooltip_AddTooltip)(tt, nullptr);
    } catch (...) {}
}

void hook_equip_ondisable(void* self, const void* method) noexcept {
    try {
        void* tt = g_equip_tooltip.get();
        if (tt) {
            using fn_rem_tt = void (*)(void*, const void*);
            fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
        }
        g_equip_sig.hovered = 0;
    } catch (...) {}

    if (g_orig_equip_ondisable) {
        g_orig_equip_ondisable(self, method);
    }
}

} // namespace csti
