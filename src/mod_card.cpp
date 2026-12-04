// 扩展 B-3：卡牌详细进度（1:1 全量对齐 PC CstiDetailedCardProgress）
// 覆盖：重量明细拆解、8 类耐久 + 液体 + 内置液体独立变质、Dictionary 原生安全遍历、
// 烹饪详情与成品掉落、拖拽 Card-on-Card 悬停、独立 TooltipText(Priority=-1) 防 dsfse、
// InspectionPopup 双入口防叠写、EquipmentButton 100 帧原生脏比对节流
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace csti {

void reset_tooltip_page() noexcept;
std::string build_blueprint_insight_text(void* card_model) noexcept;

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

// 拖拽 Card-on-Card 悬停原文本恢复缓存（GCHandle 保活，离开/结束拖拽/切场景严格清理）
ManagedHandle g_last_drag_hover_card;
std::string g_last_drag_orig_content;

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

inline bool is_opt_active(void* opt) noexcept {
    return opt != nullptr && read_field<uint8_t>(opt, off::OptionalFloatValue_Active) != 0;
}

inline float opt_float_val(void* opt) noexcept {
    return opt ? read_field<float>(opt, off::OptionalFloatValue_FloatValue) : 0.0f;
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

// 恢复上一张拖拽悬停卡的原始 TooltipContent，防止污染后续常规悬停
void restore_last_drag_hover_tooltip() noexcept {
    void* last_card = g_last_drag_hover_card.get();
    if (is_unity_alive(last_card)) {
        void* org_tt = read_field<void*>(last_card, off::TooltipProvider_MyTooltip);
        if (org_tt) {
            Il2CppString* orig_s = new_il2cpp_string(g_last_drag_orig_content);
            if (orig_s) {
                set_managed_field(org_tt, off::TooltipText_TooltipContent, orig_s);
            }
        }
    }
    g_last_drag_hover_card.reset();
    g_last_drag_orig_content.clear();
}

void remove_card_tooltip_if_active() noexcept {
    void* tt = g_card_tooltip.get();
    if (tt) {
        using fn_rem_tt = void (*)(void*, const void*);
        fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
    }
}

struct PassiveRateLists {
    std::vector<std::string> spoilage;
    std::vector<std::string> usage;
    std::vector<std::string> fuel;
    std::vector<std::string> consumable;
    std::vector<std::string> evaporation;
    std::vector<std::string> special1;
    std::vector<std::string> special2;
    std::vector<std::string> special3;
    std::vector<std::string> special4;
};

// 师父红线 1：原生零 GC 遍历 Dictionary<string, PassiveEffect>
// 严格判空 _entries、截断上限 min(_count, max_length)、跳过 hashCode < 0 墓碑槽位
void collect_passive_effects(
    void* dict_ptr,
    void* card_model,
    bool is_liquid_container,
    bool has_liquid,
    PassiveRateLists& out,
    bool liquid_only
) noexcept {
    if (!dict_ptr) return;
    const auto* dict = reinterpret_cast<const Il2CppDictHeader*>(dict_ptr);
    if (!dict->entries || dict->count <= 0) return;

    const int32_t max_len = static_cast<int32_t>(
        std::min<uintptr_t>(dict->entries->max_length, 1024u));
    const int32_t limit = std::min(dict->count, max_len);
    if (limit <= 0) return;

    const auto* entries = reinterpret_cast<const DictEntryPassiveEffect*>(
        reinterpret_cast<const uint8_t*>(dict->entries) + 0x20);

    void* d_spoil = card_model ? read_field<void*>(card_model, off::CardData_SpoilageTime) : nullptr;
    void* d_usage = card_model ? read_field<void*>(card_model, off::CardData_UsageDurability) : nullptr;
    void* d_fuel  = card_model ? read_field<void*>(card_model, off::CardData_FuelCapacity) : nullptr;
    void* d_prog  = card_model ? read_field<void*>(card_model, off::CardData_Progress) : nullptr;
    void* d_sp1   = card_model ? read_field<void*>(card_model, off::CardData_SpecialDurability1) : nullptr;
    void* d_sp2   = card_model ? read_field<void*>(card_model, off::CardData_SpecialDurability2) : nullptr;
    void* d_sp3   = card_model ? read_field<void*>(card_model, off::CardData_SpecialDurability3) : nullptr;
    void* d_sp4   = card_model ? read_field<void*>(card_model, off::CardData_SpecialDurability4) : nullptr;

    for (int32_t i = 0; i < limit; ++i) {
        if (entries[i].hashCode < 0) continue; // 跳过墓碑/空闲槽
        const PassiveEffect& eff = entries[i].value;
        std::string ename = il2cpp_string_to_utf8(eff.EffectName);
        if (is_whitespace_only(ename)) continue;

        if (liquid_only) {
            if (std::fabs(eff.LiquidRateModifier) > 1e-6f) {
                out.evaporation.push_back(fmt_rate_entry(eff.LiquidRateModifier, ename));
            }
            continue;
        }

        const int32_t mult = eff.EffectStacksWithRequiredCards ? eff.CurrentStack : 1;
        const std::string entry_val = eff.EffectStacksWithRequiredCards
            ? (std::to_string(eff.CurrentStack) + "x " + ename)
            : ename;

        auto check_mod = [&](void* dur_stat, void* mod_opt, std::vector<std::string>& dst) {
            if (is_opt_active(dur_stat) && is_opt_active(mod_opt)) {
                float v = static_cast<float>(mult) * opt_float_val(mod_opt);
                if (std::fabs(v) > 1e-6f) {
                    dst.push_back(fmt_rate_entry(v, entry_val));
                }
            }
        };

        check_mod(d_spoil, eff.SpoilageRateModifier, out.spoilage);
        check_mod(d_usage, eff.UsageRateModifier, out.usage);
        check_mod(d_fuel,  eff.FuelRateModifier, out.fuel);
        check_mod(d_prog,  eff.ConsumableChargesModifier, out.consumable);
        if (is_liquid_container && has_liquid && std::fabs(eff.LiquidRateModifier) > 1e-6f) {
            out.evaporation.push_back(fmt_rate_entry(static_cast<float>(mult) * eff.LiquidRateModifier, entry_val));
        }
        check_mod(d_sp1, eff.Special1RateModifier, out.special1);
        check_mod(d_sp2, eff.Special2RateModifier, out.special2);
        check_mod(d_sp3, eff.Special3RateModifier, out.special3);
        check_mod(d_sp4, eff.Special4RateModifier, out.special4);
    }
}

// 查询卡牌在当前容器中的持续烹饪菜谱（对齐 PC Plugin.GetRecipeForCard）
void* get_recipe_for_card(void* card_base) noexcept {
    if (!is_unity_alive(card_base)) return nullptr;
    void* container = read_field<void*>(card_base, off::InGameCardBase_CurrentContainer);
    if (!is_unity_alive(container)) return nullptr;
    void* cont_model = read_field<void*>(container, off::InGameCardBase_CardModel);
    if (!is_unity_alive(cont_model)) return nullptr;

    void* liq = read_field<void*>(card_base, off::InGameCardBase_ContainedLiquid);
    using fn_get_recipe = void* (*)(void*, void*, void*, void*, const void*);
    void* recipe = nullptr;
    if (is_unity_alive(liq)) {
        void* liq_model = read_field<void*>(liq, off::InGameCardBase_CardModel);
        if (is_unity_alive(liq_model)) {
            recipe = fn_at<fn_get_recipe>(rva::CardData_GetRecipeForCard)(cont_model, liq_model, liq, container, nullptr);
        }
    } else {
        void* card_model = read_field<void*>(card_base, off::InGameCardBase_CardModel);
        if (is_unity_alive(card_model)) {
            recipe = fn_at<fn_get_recipe>(rva::CardData_GetRecipeForCard)(cont_model, card_model, card_base, container, nullptr);
        }
    }
    if (!recipe) return nullptr;
    CardStateChange ing = read_field<CardStateChange>(recipe, off::CookingRecipe_IngredientChanges);
    if (ing.ModType == 1 || (is_unity_alive(liq) && ing.ModifyLiquid)) {
        return recipe;
    }
    return nullptr;
}

std::string build_card_detail_text(void* card_base) noexcept {
    if (!is_unity_alive(card_base)) return {};
    void* model = read_field<void*>(card_base, off::InGameCardBase_CardModel);
    if (!is_unity_alive(model)) return {};

    void* gm = g_cached_game_manager.get();
    using fn_f0 = float (*)(void*, const void*);
    using fn_b0 = bool (*)(void*, const void*);
    using fn_i0 = int32_t (*)(void*, const void*);
    using fn_f_bool = float (*)(void*, bool, const void*);
    using fn_show = bool (*)(void*, bool, float, const void*);
    using fn_lce_active = bool (*)(const LocalCounterEffect*, void*, const void*);

    std::vector<std::string> texts;
    const int32_t card_type = read_field<int32_t>(model, off::CardData_CardType);
    const bool card_is_cooking = fn_at<fn_b0>(rva::InGameCardBase_IsCooking)(card_base, nullptr);
    const bool card_is_equipped = has_card_equipped(card_base);
    void* contained_liq = read_field<void*>(card_base, off::InGameCardBase_ContainedLiquid);
    const bool has_liq = is_unity_alive(contained_liq);
    const bool is_liq_container = fn_at<fn_b0>(rva::InGameCardBase_get_IsLiquidContainer)(card_base, nullptr);

    // ------------------------------------------------------------------------
    // 1. 烹饪详情与成品掉落表（地点/灶具类正在烹饪的卡牌）
    // ------------------------------------------------------------------------
    if (card_type == off::kCardTypes_Location && card_is_cooking) {
        auto* cooking = read_field<Il2CppListHeader*>(card_base, off::InGameCardBase_CookingCards);
        if (cooking && cooking->items && cooking->size > 0 && cooking->size <= 32) {
            auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(cooking->items) + 0x20);
            using fn_get_recipe = void* (*)(void*, void*, void*, void*, const void*);
            using fn_get_result = void* (*)(void*, void*, const void*);
            for (int32_t i = 0; i < cooking->size; ++i) {
                void* st = arr[i];
                if (!st) continue;
                void* sub_card = read_field<void*>(st, off::CookingCardStatus_Card);
                if (!is_unity_alive(sub_card)) continue;
                void* sub_model = read_field<void*>(sub_card, off::InGameCardBase_CardModel);
                if (!is_unity_alive(sub_model)) continue;

                void* recipe = fn_at<fn_get_recipe>(rva::CardData_GetRecipeForCard)(
                    model, sub_model, sub_card, card_base, nullptr);
                if (!recipe) continue;

                int32_t cooked = read_field<int32_t>(st, off::CookingCardStatus_CookedDuration);
                int32_t target = read_field<int32_t>(st, off::CookingCardStatus_TargetDuration);
                int32_t min_d = fn_at<fn_i0>(rva::CookingRecipe_get_MinDuration)(recipe, nullptr);
                int32_t max_d = fn_at<fn_i0>(rva::CookingRecipe_get_MaxDuration)(recipe, nullptr);
                std::string rname = read_localized_string(recipe, off::CookingRecipe_ActionName);
                if (rname.empty()) rname = get_card_display_name(sub_card, sub_model);

                if (min_d != max_d && max_d > 0) {
                    texts.push_back(fmt_basic_entry(
                        std::to_string(cooked) + "/[" + std::to_string(min_d) + ", " + std::to_string(max_d) + "]",
                        rname));
                    texts.push_back(fmt_rate(1.0f, static_cast<float>(cooked), static_cast<float>(max_d)));
                } else {
                    int32_t show_t = (target > 0) ? target : max_d;
                    texts.push_back(fmt_basic_entry(
                        std::to_string(cooked) + "/" + std::to_string(show_t), rname));
                    texts.push_back(fmt_rate(1.0f, static_cast<float>(cooked), static_cast<float>(show_t)));
                }

                auto* drop_cols = read_field<Il2CppArrayHeader*>(recipe, off::CookingRecipe_DropsAsCollection);
                if (drop_cols && drop_cols->max_length > 0) {
                    void* res_act = fn_at<fn_get_result>(rva::CookingRecipe_GetResult)(recipe, sub_card, nullptr);
                    CollectionDropReport rep{};
                    if (res_act && safe_get_drop_report(gm, res_act, card_base, false, rep)) {
                        std::string dl = fmt_card_drop_list(rep, card_base, true, true, true, nullptr, 2);
                        if (!is_whitespace_only(dl)) {
                            texts.push_back("<size=70%>" + dl + "</size>");
                        }
                    }
                }
            }
        }
    }

    // ------------------------------------------------------------------------
    // 2. 重量明细拆解（含蓝图、装备减重门控、容器内容物、内置液体、容量与减重）
    // ------------------------------------------------------------------------
    auto* inv_list = read_field<Il2CppListHeader*>(card_base, off::InGameCardBase_CardsInInventory);
    const bool has_inv_cards = (inv_list && inv_list->items && inv_list->size > 0 && inv_list->size <= 128);
    const bool is_show_weight_type =
        (card_type == off::kCardTypes_Hand || card_type == off::kCardTypes_Item ||
         card_type == off::kCardTypes_Location || card_type == off::kCardTypes_Blueprint);
    const float cur_w = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentWeight)(card_base, nullptr);
    const float eq_red = read_field<float>(model, off::CardData_WeightReductionWhenEquipped);

    if (is_show_weight_type &&
        (std::fabs(cur_w) > 0.0005f || std::fabs(eq_red) > 0.0005f || has_inv_cards)) {
        texts.push_back(fmt_weight(cur_w));

        std::string model_name = read_localized_string(model, off::CardData_CardName);
        if (card_type == off::kCardTypes_Blueprint) {
            float bp_w = fn_at<fn_f0>(rva::CardData_get_BlueprintResultWeight)(model, nullptr);
            texts.push_back(fmt_tooltip_entry(bp_w, zh::kBlueprintResultWeight, 2));
        } else {
            float obj_w = read_field<float>(model, off::CardData_ObjectWeight);
            texts.push_back(fmt_tooltip_entry(obj_w, model_name, 2));
            if (card_is_equipped && std::fabs(eq_red) > 0.0005f) {
                texts.push_back(fmt_tooltip_entry(eq_red, zh::kEquippedReduction, 2));
            }
        }

        const bool dont_count_inv = fn_at<fn_b0>(rva::InGameCardBase_get_DontCountInventoryWeight)(card_base, nullptr);
        const bool can_contain_liq = fn_at<fn_b0>(rva::CardData_get_CanContainLiquid)(model, nullptr);
        if (!dont_count_inv && (has_inv_cards || (can_contain_liq && has_liq))) {
            float inv_w = fn_at<fn_f_bool>(rva::InGameCardBase_InventoryWeight)(card_base, false, nullptr);
            texts.push_back(fmt_tooltip_entry(inv_w, zh::kInventoryWeight, 2));

            if (has_liq) {
                float liq_w = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentWeight)(contained_liq, nullptr);
                void* lmodel = read_field<void*>(contained_liq, off::InGameCardBase_CardModel);
                std::string lname = is_unity_alive(lmodel)
                    ? read_localized_string(lmodel, off::CardData_CardName)
                    : std::string(zh::kLiquid);
                texts.push_back(fmt_tooltip_entry(liq_w, lname, 4));
            }

            if (inv_list && inv_list->items) {
                float max_cap = fn_at<fn_f0>(rva::InGameCardBase_get_MaxWeightCapacity)(card_base, nullptr);
                if (max_cap > 0.0005f) {
                    float raw_inv_w = fn_at<fn_f_bool>(rva::InGameCardBase_InventoryWeight)(card_base, true, nullptr);
                    texts.push_back(fmt_basic_entry(
                        fmt_float(raw_inv_w, false, 2) + "/" + fmt_float(max_cap, false, 2),
                        zh::kCapacity, "yellow", 4));
                }
                if (has_inv_cards) {
                    auto* slots = reinterpret_cast<void* const*>(
                        reinterpret_cast<const uint8_t*>(inv_list->items) + 0x20);
                    using fn_slot_main = void* (*)(void*, const void*);
                    for (int32_t i = 0; i < inv_list->size; ++i) {
                        void* slot = slots[i];
                        if (!slot) continue;
                        if (fn_at<fn_b0>(rva::InventorySlot_get_IsFree)(slot, nullptr)) continue;
                        float sw = fn_at<fn_f0>(rva::InventorySlot_get_CurrentWeight)(slot, nullptr);
                        int32_t amt = fn_at<fn_i0>(rva::InventorySlot_get_CardAmt)(slot, nullptr);
                        void* mcard = fn_at<fn_slot_main>(rva::InventorySlot_get_MainCard)(slot, nullptr);
                        std::string mname = get_card_display_name(mcard, nullptr);
                        texts.push_back(fmt_tooltip_entry(sw, std::to_string(amt) + "x " + mname, 4));
                    }
                }
            }

            if (card_type == off::kCardTypes_Blueprint) {
                float bp_w = fn_at<fn_f0>(rva::CardData_get_BlueprintResultWeight)(model, nullptr);
                texts.push_back(fmt_tooltip_entry(-bp_w, zh::kWeightReduction, 4));
            } else {
                float c_red = read_field<float>(model, off::CardData_ContentWeightReduction);
                if (std::fabs(c_red) > 0.0005f) {
                    texts.push_back(fmt_tooltip_entry(c_red, model_name + " " + zh::kReduction, 4));
                }
            }
        }
    }

    // ------------------------------------------------------------------------
    // 3. 原生零 GC 遍历 PassiveEffects 字典（含内置液体被动）
    // ------------------------------------------------------------------------
    PassiveRateLists prates{};
    collect_passive_effects(
        read_field<void*>(card_base, off::InGameCardBase_PassiveEffects),
        model, is_liq_container, has_liq, prates, false);
    if (is_liq_container && has_liq) {
        collect_passive_effects(
            read_field<void*>(contained_liq, off::InGameCardBase_PassiveEffects),
            nullptr, true, true, prates, true);
    }

    // ------------------------------------------------------------------------
    // 4. 当前所在灶具的菜谱持续修正
    // ------------------------------------------------------------------------
    void* change_recipe = get_recipe_for_card(card_base);
    bool has_recipe_chg = (change_recipe != nullptr);
    CardStateChange recipe_chg{};
    std::string recipe_name;
    if (has_recipe_chg) {
        recipe_chg = read_field<CardStateChange>(change_recipe, off::CookingRecipe_IngredientChanges);
        recipe_name = read_localized_string(change_recipe, off::CookingRecipe_ActionName);
    }

    CookingConditions cook_cond = read_field<CookingConditions>(model, off::CardData_CookingConditions);
    auto* lce_arr = read_field<Il2CppArrayHeader*>(model, off::CardData_LocalCounterEffects);

    // 通用单类耐久展开辅助（对齐 PC Plugin.cs 8 类耐久统一逻辑）
    auto append_durability = [&](
        void* dur_stat,
        float cur_val,
        bool fallback_float_max,
        const char* default_label,
        uint32_t rate_rva,
        const std::vector<std::string>& passive_lines,
        float cooking_extra,
        size_t lce_mod_offset,
        float recipe_delta
    ) {
        if (!is_opt_active(dur_stat)) return;
        if (!fn_at<fn_show>(rva::DurabilityStat_Show)(dur_stat, has_liq, cur_val, nullptr)) return;

        float max_val = read_field<float>(dur_stat, off::DurabilityStat_MaxValue);
        if (fallback_float_max && std::fabs(max_val) < 1e-6f) {
            max_val = read_field<float>(dur_stat, off::DurabilityStat_FloatValue);
        }
        std::string label = get_durability_stat_label(dur_stat, default_label);
        float total_rate = fn_at<fn_f0>(rate_rva)(card_base, nullptr) + recipe_delta;

        texts.push_back(fmt_progress_and_rate(cur_val, max_val, label, total_rate, card_base, dur_stat));

        float base_rate = read_field<float>(dur_stat, off::DurabilityStat_RatePerDaytimePoint);
        if (std::fabs(base_rate) > 1e-6f) {
            texts.push_back(fmt_rate_entry(base_rate, zh::kBase));
        }
        if (!passive_lines.empty()) {
            texts.push_back(join_lines(passive_lines));
        }
        if (card_is_cooking && std::fabs(cooking_extra) > 1e-6f) {
            texts.push_back(fmt_rate_entry(cooking_extra, zh::kCooking));
        }
        if (lce_arr && lce_arr->max_length > 0 && lce_arr->max_length <= 32) {
            const auto* lces = reinterpret_cast<const LocalCounterEffect*>(
                reinterpret_cast<const uint8_t*>(lce_arr) + 0x20);
            for (uintptr_t i = 0; i < lce_arr->max_length; ++i) {
                if (!fn_at<fn_lce_active>(rva::LocalCounterEffect_IsActive)(&lces[i], card_base, nullptr)) continue;
                void* mod_opt = *reinterpret_cast<void* const*>(
                    reinterpret_cast<const uint8_t*>(&lces[i]) + lce_mod_offset);
                if (!is_opt_active(mod_opt)) continue;
                float mv = opt_float_val(mod_opt);
                if (std::fabs(mv) > 1e-6f) {
                    std::string cname = get_unity_object_name(lces[i].Counter);
                    texts.push_back(fmt_rate_entry(mv, cname));
                }
            }
        }
        float eq_rate = read_field<float>(dur_stat, off::DurabilityStat_ExtraRateWhenEquipped);
        if (std::fabs(eq_rate) > 1e-6f && card_is_equipped) {
            texts.push_back(fmt_rate_entry(eq_rate, zh::kEquipped));
        }
        if (std::fabs(recipe_delta) > 1e-6f) {
            texts.push_back(fmt_rate_entry(recipe_delta, std::string(zh::kRecipe) + " " + recipe_name));
        }
    };

    // ------------------------------------------------------------------------
    // 5. 变质 + 内置液体独立变质 + 用量 + 燃料 + 进度 + 液体量 + 特殊耐久 1~4
    // ------------------------------------------------------------------------
    append_durability(
        read_field<void*>(model, off::CardData_SpoilageTime),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpoilage),
        true, zh::kSpoilage,
        rva::InGameCardBase_get_CurrentSpoilageRate,
        prates.spoilage, cook_cond.ExtraSpoilageRate,
        offsetof(LocalCounterEffect, SpoilageRateModifier),
        has_recipe_chg ? recipe_chg.SpoilageChange.x : 0.0f);

    // 内置液体独立变质（对齐 PC Plugin.cs 第 396-433 行）
    if (has_liq) {
        void* liq_model = read_field<void*>(contained_liq, off::InGameCardBase_CardModel);
        void* liq_spoil = is_unity_alive(liq_model)
            ? read_field<void*>(liq_model, off::CardData_SpoilageTime)
            : nullptr;
        if (is_opt_active(liq_spoil)) {
            float l_cur = read_field<float>(contained_liq, off::InGameCardBase_CurrentSpoilage);
            float l_max = read_field<float>(liq_spoil, off::DurabilityStat_MaxValue);
            if (std::fabs(l_max) < 1e-6f) {
                l_max = read_field<float>(liq_spoil, off::DurabilityStat_FloatValue);
            }
            std::string l_label = get_durability_stat_label(liq_spoil, zh::kSpoilage);
            float r_delta = has_recipe_chg ? recipe_chg.SpoilageChange.x : 0.0f;
            float l_rate = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentSpoilageRate)(contained_liq, nullptr) + r_delta;
            texts.push_back(fmt_progress_and_rate(l_cur, l_max, l_label, l_rate, contained_liq, liq_spoil));

            float lb_rate = read_field<float>(liq_spoil, off::DurabilityStat_RatePerDaytimePoint);
            if (std::fabs(lb_rate) > 1e-6f) {
                texts.push_back(fmt_rate_entry(lb_rate, zh::kBase));
            }
            if (!prates.spoilage.empty()) {
                texts.push_back(join_lines(prates.spoilage));
            }
            if (fn_at<fn_b0>(rva::InGameCardBase_IsCooking)(contained_liq, nullptr)) {
                CookingConditions l_cook = read_field<CookingConditions>(liq_model, off::CardData_CookingConditions);
                if (std::fabs(l_cook.ExtraSpoilageRate) > 1e-6f) {
                    texts.push_back(fmt_rate_entry(l_cook.ExtraSpoilageRate, zh::kCooking));
                }
            }
            auto* l_lces = read_field<Il2CppArrayHeader*>(liq_model, off::CardData_LocalCounterEffects);
            if (l_lces && l_lces->max_length > 0 && l_lces->max_length <= 32) {
                const auto* arr = reinterpret_cast<const LocalCounterEffect*>(
                    reinterpret_cast<const uint8_t*>(l_lces) + 0x20);
                for (uintptr_t i = 0; i < l_lces->max_length; ++i) {
                    if (!fn_at<fn_lce_active>(rva::LocalCounterEffect_IsActive)(&arr[i], contained_liq, nullptr)) continue;
                    if (!is_opt_active(arr[i].SpoilageRateModifier)) continue;
                    float mv = opt_float_val(arr[i].SpoilageRateModifier);
                    if (std::fabs(mv) > 1e-6f) {
                        texts.push_back(fmt_rate_entry(mv, get_unity_object_name(arr[i].Counter)));
                    }
                }
            }
            float l_eq = read_field<float>(liq_spoil, off::DurabilityStat_ExtraRateWhenEquipped);
            if (std::fabs(l_eq) > 1e-6f && has_card_equipped(contained_liq)) {
                texts.push_back(fmt_rate_entry(l_eq, zh::kEquipped));
            }
            if (std::fabs(r_delta) > 1e-6f) {
                texts.push_back(fmt_rate_entry(r_delta, std::string(zh::kRecipe) + " " + recipe_name));
            }
        }
    }

    append_durability(
        read_field<void*>(model, off::CardData_UsageDurability),
        read_field<float>(card_base, off::InGameCardBase_CurrentUsageDurability),
        true, zh::kUsage,
        rva::InGameCardBase_get_CurrentUsageRate,
        prates.usage, cook_cond.ExtraUsageRate,
        offsetof(LocalCounterEffect, UsageRateModifier),
        has_recipe_chg ? recipe_chg.UsageChange.x : 0.0f);

    append_durability(
        read_field<void*>(model, off::CardData_FuelCapacity),
        read_field<float>(card_base, off::InGameCardBase_CurrentFuel),
        false, zh::kFuel,
        rva::InGameCardBase_get_CurrentFuelRate,
        prates.fuel, cook_cond.ExtraFuelRate,
        offsetof(LocalCounterEffect, FuelRateModifier),
        has_recipe_chg ? recipe_chg.FuelChange.x : 0.0f);

    append_durability(
        read_field<void*>(model, off::CardData_Progress),
        read_field<float>(card_base, off::InGameCardBase_CurrentProgress),
        false, zh::kProgress,
        rva::InGameCardBase_get_CurrentConsumableRate,
        prates.consumable, cook_cond.ExtraProgressRate,
        offsetof(LocalCounterEffect, ConsumableChargesModifier),
        has_recipe_chg ? recipe_chg.ChargesChange.x : 0.0f);

    // 液体量、蒸发与产液（对齐 PC Plugin.cs 第 543-565 行）
    if (is_liq_container && has_liq) {
        using fn_liq_model = void* (*)(void*, const void*);
        void* liq_model = fn_at<fn_liq_model>(rva::InGameCardBase_get_ContainedLiquidModel)(card_base, nullptr);
        if (!is_unity_alive(liq_model)) {
            liq_model = read_field<void*>(contained_liq, off::InGameCardBase_CardModel);
        }
        std::string lname = is_unity_alive(liq_model)
            ? read_localized_string(liq_model, off::CardData_CardName)
            : std::string(zh::kLiquid);
        float cur_liq = read_field<float>(contained_liq, off::InGameCardBase_CurrentLiquidQuantity);
        float max_liq = read_field<float>(model, off::CardData_MaxLiquidCapacity);
        if (max_liq <= 0.0f) {
            max_liq = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentMaxLiquidQty)(card_base, nullptr);
        }
        float evap_rate = fn_at<fn_f0>(rva::InGameCardBase_get_CurrentEvaporationRate)(contained_liq, nullptr);
        float r_liq_delta = (has_recipe_chg && recipe_chg.ModifyLiquid) ? recipe_chg.LiquidQuantityChange.x : 0.0f;

        texts.push_back(fmt_progress_and_rate(cur_liq, max_liq, lname, evap_rate + r_liq_delta));

        float base_evap = read_field<float>(model, off::CardData_LiquidEvaporationRate);
        if (std::fabs(base_evap) > 1e-6f) {
            texts.push_back(fmt_rate_entry(base_evap, zh::kBase));
        }
        if (!prates.evaporation.empty()) {
            texts.push_back(join_lines(prates.evaporation));
        }

        auto* prod_liqs = read_field<Il2CppListHeader*>(card_base, off::InGameCardBase_CurrentProducedLiquids);
        if (prod_liqs && prod_liqs->items && prod_liqs->size > 0 && prod_liqs->size <= 32) {
            const auto* larr = reinterpret_cast<const LiquidDrop*>(
                reinterpret_cast<const uint8_t*>(prod_liqs->items) + 0x20);
            using fn_is_empty = bool (*)(const LiquidDrop*, const void*);
            for (int32_t i = 0; i < prod_liqs->size; ++i) {
                if (fn_at<fn_is_empty>(rva::LiquidDrop_get_IsEmpty)(&larr[i], nullptr)) continue;
                if (larr[i].LiquidCard != liq_model) continue;
                std::string pn = is_unity_alive(larr[i].LiquidCard)
                    ? read_localized_string(larr[i].LiquidCard, off::CardData_CardName)
                    : lname;
                texts.push_back(fmt_rate_entry(larr[i].Quantity.x, std::string(zh::kProducing) + " " + pn));
            }
        }
        if (std::fabs(r_liq_delta) > 1e-6f) {
            texts.push_back(fmt_rate_entry(r_liq_delta, std::string(zh::kRecipe) + " " + recipe_name));
        }
    }

    append_durability(
        read_field<void*>(model, off::CardData_SpecialDurability1),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial1),
        false, zh::kSpecial1,
        rva::InGameCardBase_get_CurrentSpecial1Rate,
        prates.special1, cook_cond.ExtraSpecial1Rate,
        offsetof(LocalCounterEffect, Special1RateModifier),
        has_recipe_chg ? recipe_chg.Special1Change.x : 0.0f);

    append_durability(
        read_field<void*>(model, off::CardData_SpecialDurability2),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial2),
        false, zh::kSpecial2,
        rva::InGameCardBase_get_CurrentSpecial2Rate,
        prates.special2, cook_cond.ExtraSpecial2Rate,
        offsetof(LocalCounterEffect, Special2RateModifier),
        has_recipe_chg ? recipe_chg.Special2Change.x : 0.0f);

    append_durability(
        read_field<void*>(model, off::CardData_SpecialDurability3),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial3),
        false, zh::kSpecial3,
        rva::InGameCardBase_get_CurrentSpecial3Rate,
        prates.special3, cook_cond.ExtraSpecial3Rate,
        offsetof(LocalCounterEffect, Special3RateModifier),
        has_recipe_chg ? recipe_chg.Special3Change.x : 0.0f);

    append_durability(
        read_field<void*>(model, off::CardData_SpecialDurability4),
        read_field<float>(card_base, off::InGameCardBase_CurrentSpecial4),
        false, zh::kSpecial4,
        rva::InGameCardBase_get_CurrentSpecial4Rate,
        prates.special4, cook_cond.ExtraSpecial4Rate,
        offsetof(LocalCounterEffect, Special4RateModifier),
        has_recipe_chg ? recipe_chg.Special4Change.x : 0.0f);

    // ------------------------------------------------------------------------
    // 6. 武器属性
    // ------------------------------------------------------------------------
    if (read_field<uint8_t>(model, off::CardData_IsWeapon) != 0) {
        Vector2 clash = read_field<Vector2>(model, off::CardData_BaseClashValue);
        Vector2 dmg = read_field<Vector2>(model, off::CardData_WeaponDamage);
        float reach = read_field<float>(model, off::CardData_WeaponReach);
        texts.push_back(fmt_weapon_stats(clash, dmg, reach));
    }

    // ------------------------------------------------------------------------
    // 7. 蓝图配方与成品用途透视（v5：覆盖蓝图栏、场上施工蓝图长按与施工/检视弹窗）
    // ------------------------------------------------------------------------
    if (card_type == off::kCardTypes_Blueprint) {
        std::string bp_insight = build_blueprint_insight_text(model);
        if (!is_whitespace_only(bp_insight)) {
            texts.push_back(bp_insight);
        }
    }

    return join_lines(texts);
}

// 拖拽 Card-on-Card 悬停分支（对齐 PC Plugin.cs 第 173-211 行）
void handle_drag_hover(void* self, void* dropped_card) noexcept {
    using fn_b0 = bool (*)(void*, const void*);
    if (!is_unity_alive(dropped_card)) return;
    if (!fn_at<fn_b0>(rva::InGameDraggableCard_get_CanBeDragged)(dropped_card, nullptr)) return;
    if (g_last_drag_hover_card.get() == self) return;

    restore_last_drag_hover_tooltip();

    void* coc_action = read_field<void*>(self, off::InGameCardBase_PossibleAction);
    if (!coc_action) return;

    using fn_can_give = bool (*)(void*, void*, const void*);
    using fn_liq_valid = bool (*)(const LiquidContentCondition*, void*, bool, const void*);
    const auto* req_liq = reinterpret_cast<const LiquidContentCondition*>(
        reinterpret_cast<const uint8_t*>(coc_action) + off::CardOnCardAction_RequiredGivenLiquidContent);

    void* cont_liq = read_field<void*>(self, off::InGameCardBase_ContainedLiquid);
    bool use_liq = is_unity_alive(cont_liq) &&
        fn_at<fn_can_give>(rva::CardOnCardAction_CanGiveLiquid)(coc_action, dropped_card, nullptr) &&
        fn_at<fn_liq_valid>(rva::LiquidContentCondition_IsValid)(req_liq, dropped_card, false, nullptr);
    void* current_card = use_liq ? cont_liq : self;

    std::vector<std::string> texts;
    auto* prod = read_field<Il2CppArrayHeader*>(coc_action, off::CardAction_ProducedCards);
    if (prod && prod->max_length > 0) {
        CollectionDropReport rep{};
        if (safe_get_drop_report(g_cached_game_manager.get(), coc_action, current_card, true, rep)) {
            std::string dl = fmt_card_drop_list(rep, current_card, true, true, true, coc_action, 0);
            if (!is_whitespace_only(dl)) texts.push_back(dl);
        }
    }

    std::string coc_text = fmt_card_on_card_action(coc_action, current_card, dropped_card, 0);
    if (!is_whitespace_only(coc_text)) texts.push_back(coc_text);

    if (texts.empty()) return;

    void* org_tt = read_field<void*>(self, off::TooltipProvider_MyTooltip);
    if (!org_tt) return;

    std::string cur_content = il2cpp_string_to_utf8(
        read_field<Il2CppString*>(org_tt, off::TooltipText_TooltipContent));
    if (cur_content == "dsfse") cur_content.clear();
    cur_content = strip_sentinel_suffix(cur_content, kActionInjectSentinel);

    g_last_drag_orig_content = cur_content;
    g_last_drag_hover_card.set(self);

    std::string merged = cur_content + kActionInjectSentinel +
                         (cur_content.empty() ? "" : "\n") +
                         "<size=75%>" + join_lines(texts) + "</size>";
    Il2CppString* new_s = new_il2cpp_string(merged);
    if (new_s) {
        set_managed_field(org_tt, off::TooltipText_TooltipContent, new_s);
    }
}

} // namespace

void reset_card_mod_cache() noexcept {
    restore_last_drag_hover_tooltip();
    remove_card_tooltip_if_active();
    g_card_tooltip.reset();
    g_equip_tooltip.reset();
    g_equip_sig = EquipDirtySig{};
}

void hook_card_onhoverenter(void* self, const void* method) noexcept {
    // Prefix 模式：
    // 1. 拖拽态叠加 Card-on-Card 掉落与双卡变更到目标卡原 MyTooltip（离开/松手自动还原）
    // 2. 常规态使用独立 TooltipText(Priority=-1) + 显式初始化三字符串防 dsfse，不污染原卡 MyTooltip
    try {
        if (is_unity_alive(self) && read_field<uint8_t>(self, off::InGameCardBase_IsPinned) == 0) {
            using fn_dragged = void* (*)(const void*);
            void* dragged = fn_at<fn_dragged>(rva::GameManager_get_DraggedCard)(nullptr);
            if (is_unity_alive(dragged)) {
                remove_card_tooltip_if_active();
                handle_drag_hover(self, dragged);
            } else {
                restore_last_drag_hover_tooltip();
                remove_card_tooltip_if_active();

                std::string detail = build_card_detail_text(self);
                if (!is_whitespace_only(detail)) {
                    std::string rich_body = "<size=75%>" + detail + "</size>";
                    void* tt = g_card_tooltip.get();
                    if (!tt) {
                        tt = create_tooltip_text("", rich_body, -1, "");
                        if (tt) g_card_tooltip.set(tt);
                    } else {
                        write_value_field<int32_t>(tt, off::TooltipText_Priority, -1);
                        write_value_field<float>(tt, off::TooltipText_NormalizedHoldTime, 0.0f);
                        update_tooltip_text(tt, "", rich_body, "");
                    }
                    if (tt) {
                        using fn_add_tt = void (*)(void*, const void*);
                        fn_at<fn_add_tt>(rva::Tooltip_AddTooltip)(tt, nullptr);
                    }
                }
            }
        }
    } catch (...) {}

    if (g_orig_card_onhoverenter) {
        g_orig_card_onhoverenter(self, method);
    }
}

void hook_card_onhoverexit(void* self, const void* method) noexcept {
    try {
        remove_card_tooltip_if_active();
        if (g_last_drag_hover_card.get() == self) {
            restore_last_drag_hover_tooltip();
        }
        reset_tooltip_page();
    } catch (...) {}

    if (g_orig_card_onhoverexit) {
        g_orig_card_onhoverexit(self, method);
    }
}

void hook_dragcard_onenddrag(void* self, void* pointer, const void* method) noexcept {
    try {
        remove_card_tooltip_if_active();
        restore_last_drag_hover_tooltip();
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
        if (is_whitespace_only(detail)) return;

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
        std::string merged = base + kDetailSep + "<size=80%>" + detail + "</size>";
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

        using fn_dragged = void* (*)(const void*);
        if (is_unity_alive(fn_at<fn_dragged>(rva::GameManager_get_DraggedCard)(nullptr))) {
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

        std::string content = fmt_basic_entry(
            fmt_float(cur_w, false, 1) + "/" + fmt_float(minmax.y, false, 1), zh::kWeight);
        void* tt = g_equip_tooltip.get();
        if (!tt) {
            tt = create_tooltip_text(zh::kEquipped, content, 0, "");
            if (!tt) return;
            g_equip_tooltip.set(tt);
        } else {
            update_tooltip_text(tt, zh::kEquipped, content, "");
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
