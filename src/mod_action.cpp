// 扩展 B-5：拆解 / 建造 / 探索行动按钮详情（掉落概率与权重拆解、探索度与里程碑、耗时与状态/卡牌变更）
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
#include <cmath>
#include <string>
#include <vector>

namespace csti {

void reset_tooltip_page() noexcept;

using fn_void_1 = void (*)(void*, const void*);
fn_void_1 g_orig_dismantle_enter = nullptr;
fn_void_1 g_orig_dismantle_exit = nullptr;
fn_void_1 g_orig_dismantle_disable = nullptr;

namespace {

ManagedHandle g_action_tooltip;

void* s_type_inspect_popup = nullptr;
void* s_type_explore_popup = nullptr;
void* s_type_bp_popup = nullptr;

void ensure_popup_types() noexcept {
    if (!s_type_inspect_popup) s_type_inspect_popup = get_system_type("Assembly-CSharp.dll", "", "InspectionPopup");
    if (!s_type_explore_popup) s_type_explore_popup = get_system_type("Assembly-CSharp.dll", "", "ExplorationPopup");
    if (!s_type_bp_popup)      s_type_bp_popup      = get_system_type("Assembly-CSharp.dll", "", "BlueprintConstructionPopup");
}

std::string format_drop_report(const CollectionDropReport& rep, int indent = 0) noexcept {
    if (!rep.DropsInfo || rep.DropsInfo->max_length == 0 || rep.DropsInfo->max_length > 64) return {};
    if (rep.TotalValue <= 0) return {};

    const auto* arr = reinterpret_cast<const CollectionDropInfo*>(
        reinterpret_cast<const uint8_t*>(rep.DropsInfo) + 0x20);

    std::vector<std::string> lines;
    lines.push_back(fmt_entry(zh::kCardDrops, "", indent));

    int32_t prev_up_to = 0;
    for (uintptr_t i = 0; i < rep.DropsInfo->max_length; ++i) {
        const auto& info = arr[i];
        int32_t weight = info.RangeUpTo - prev_up_to;
        prev_up_to = info.RangeUpTo;
        if (weight <= 0) continue;

        float prob = static_cast<float>(weight) / static_cast<float>(rep.TotalValue);
        std::string cname = il2cpp_string_to_utf8(info.CollectionName);

        // 拼接该集合内的具体掉落卡牌名
        std::string drop_names;
        if (info.Drops && info.Drops->max_length > 0 && info.Drops->max_length <= 32) {
            auto* cards = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(info.Drops) + 0x20);
            for (uintptr_t j = 0; j < info.Drops->max_length; ++j) {
                if (!is_unity_alive(cards[j])) continue;
                std::string dn = read_localized_string(cards[j], off::CardData_CardName);
                if (dn.empty()) continue;
                if (!drop_names.empty()) drop_names += ", ";
                drop_names += dn;
            }
        }

        std::string label = drop_names.empty() ? (cname.empty() ? "-" : cname) : drop_names;
        std::string pct = "<color=#FFD966>" + fmt_percent(prob, 1) + "</color> (" +
                          std::to_string(weight) + "/" + std::to_string(rep.TotalValue) + ")";
        lines.push_back(fmt_entry(label, pct, indent + 2));

        // 权重来源拆解（Base / Stat / Card）
        std::string breakdown;
        if (info.BaseWeight != 0) {
            breakdown += std::string(zh::kBase) + ":" + std::to_string(info.BaseWeight);
        }
        if (info.StatWeightMods && info.StatWeightMods->items && info.StatWeightMods->size > 0 && info.StatWeightMods->size <= 16) {
            const auto* smods = reinterpret_cast<const StatDropWeightModReport*>(
                reinterpret_cast<const uint8_t*>(info.StatWeightMods->items) + 0x20);
            for (int32_t k = 0; k < info.StatWeightMods->size; ++k) {
                if (smods[k].BonusWeight == 0 || !is_unity_alive(smods[k].Stat)) continue;
                std::string sn = read_localized_string(smods[k].Stat, off::GameStat_GameName);
                if (!breakdown.empty()) breakdown += " ";
                breakdown += sn + color_float(static_cast<float>(smods[k].BonusWeight), true);
            }
        }
        if (info.CardWeightMods && info.CardWeightMods->items && info.CardWeightMods->size > 0 && info.CardWeightMods->size <= 16) {
            const auto* cmods = reinterpret_cast<const CardDropWeightModReport*>(
                reinterpret_cast<const uint8_t*>(info.CardWeightMods->items) + 0x20);
            for (int32_t k = 0; k < info.CardWeightMods->size; ++k) {
                if (std::fabs(cmods[k].BonusWeight) < 0.01f || !is_unity_alive(cmods[k].Card)) continue;
                void* cm = read_field<void*>(cmods[k].Card, off::InGameCardBase_CardModel);
                std::string cn = is_unity_alive(cm) ? read_localized_string(cm, off::CardData_CardName) : "";
                if (!breakdown.empty()) breakdown += " ";
                breakdown += cn + color_float(cmods[k].BonusWeight, true);
            }
        }
        if (!breakdown.empty() && breakdown != (std::string(zh::kBase) + ":" + std::to_string(weight))) {
            lines.push_back(fmt_entry("", "<size=85%>" + breakdown + "</size>", indent + 4));
        }
    }

    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i > 0) out += "\n";
        out += lines[i];
    }
    return out;
}

} // namespace

void reset_action_mod_cache() noexcept {
    g_action_tooltip.reset();
}

void hook_dismantle_onhoverenter(void* self, const void* method) noexcept {
    if (g_orig_dismantle_enter) {
        g_orig_dismantle_enter(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        ensure_popup_types();

        std::vector<std::string> sections;
        CollectionDropReport rep = read_field<CollectionDropReport>(self, off::DismantleActionButton_DropReport);

        // 1. 掉落集合概率表
        if (is_unity_alive(rep.FromCard) && rep.FromAction != nullptr) {
            using fn_has_drop = bool (*)(void*, const void*);
            bool has_drop = fn_at<fn_has_drop>(rva::CardAction_get_HasSuccessfulDrop)(rep.FromAction, nullptr);
            if (has_drop && rep.DropsInfo && rep.DropsInfo->max_length > 0) {
                std::string dl = format_drop_report(rep, 0);
                if (!dl.empty()) sections.push_back(dl);
            }
        }

        // 2. 定位当前按钮关联的 DismantleCardAction
        void* inspect_popup = get_component_in_parent_by_type(self, s_type_inspect_popup);
        void* explore_popup = get_component_in_parent_by_type(self, s_type_explore_popup);
        void* bp_popup = get_component_in_parent_by_type(self, s_type_bp_popup);

        void* action = nullptr;
        int32_t btn_idx = read_field<int32_t>(self, off::IndexButton_Index);

        if (is_unity_alive(inspect_popup)) {
            void* pcard = read_field<void*>(inspect_popup, off::InspectionPopup_CurrentCard);
            if (is_unity_alive(pcard)) {
                void* liq = read_field<void*>(pcard, off::InGameCardBase_ContainedLiquid);
                void* cur_card = is_unity_alive(liq) ? liq : pcard;
                uint8_t is_bp = read_field<uint8_t>(cur_card, off::InGameCardBase_IsBlueprintInstance);
                if (is_bp && is_unity_alive(bp_popup)) {
                    if (btn_idx == -2) action = read_field<void*>(bp_popup, off::BlueprintConstructionPopup_CurrentBuildAction);
                    else if (btn_idx == -1) action = read_field<void*>(bp_popup, off::BlueprintConstructionPopup_CurrentDeconAction);
                } else {
                    auto* actions = read_field<Il2CppArrayHeader*>(cur_card, off::InGameCardBase_DismantleActions);
                    void* pmodel = read_field<void*>(pcard, off::InGameCardBase_CardModel);
                    int32_t cannot_empty = (is_unity_alive(pmodel) && read_field<uint8_t>(pmodel, off::CardData_CannotEmpty)) ? -1 : 0;
                    int32_t base_len = (actions ? static_cast<int32_t>(actions->max_length) : 0) + cannot_empty;
                    if (actions && btn_idx >= 0 && btn_idx < base_len) {
                        auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(actions) + 0x20);
                        action = arr[btn_idx];
                    } else if (is_unity_alive(liq)) {
                        auto* p_actions = read_field<Il2CppArrayHeader*>(pcard, off::InGameCardBase_DismantleActions);
                        int32_t rel = btn_idx - base_len;
                        if (p_actions && rel >= 0 && rel < static_cast<int32_t>(p_actions->max_length)) {
                            auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(p_actions) + 0x20);
                            action = arr[rel];
                        }
                    }
                }
            }
        } else if (is_unity_alive(explore_popup)) {
            void* ecard = read_field<void*>(explore_popup, off::ExplorationPopup_ExplorationCard);
            int32_t phase = read_field<int32_t>(explore_popup, off::ExplorationPopup_CurrentPhase);
            if (is_unity_alive(ecard) && phase == 0 && get_unity_object_name(self) != "Button") {
                void* emodel = read_field<void*>(ecard, off::InGameCardBase_CardModel);
                if (is_unity_alive(emodel)) {
                    auto* dlist = read_field<Il2CppListHeader*>(emodel, off::CardData_DismantleActions);
                    if (dlist && dlist->items && dlist->size > 0) {
                        auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(dlist->items) + 0x20);
                        action = arr[0];
                    }
                    if (action) {
                        void* edata = read_field<void*>(ecard, off::InGameCardBase_ExplorationData);
                        float cur_exp = edata ? read_field<float>(edata, off::ExplorationSaveData_CurrentExploration) : 0.0f;
                        float add_exp = read_field<float>(action, off::DismantleCardAction_ExplorationValue);
                        sections.push_back(fmt_entry(zh::kCurrentExploration, fmt_percent(cur_exp, 1)));
                        if (add_exp > 0.0f) {
                            sections.push_back(fmt_entry(zh::kExplorationValue, color_float(add_exp * 100.0f, true) + "%"));
                        }
                        Vector2Int mm_drops = read_field<Vector2Int>(action, off::DismantleCardAction_MinMaxExplorationDrops);
                        if (mm_drops.y > 0) {
                            sections.push_back(fmt_entry(zh::kExplorationDropsCount, color_range_int(mm_drops)));
                        }
                        // 检查本次探索将触发的探索里程碑事件
                        auto* eres = read_field<Il2CppArrayHeader*>(emodel, off::CardData_ExplorationResults);
                        if (eres && eres->max_length > 0 && eres->max_length <= 32) {
                            auto* earr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(eres) + 0x20);
                            for (uintptr_t i = 0; i < eres->max_length; ++i) {
                                void* er = earr[i];
                                if (!er) continue;
                                float trig = read_field<float>(er, off::ExplorationResult_TriggerValue);
                                if (cur_exp < trig && (cur_exp + add_exp) >= trig) {
                                    void* eact = read_field<void*>(er, off::ExplorationResult_Action);
                                    if (eact) {
                                        std::string en = read_localized_string(eact, off::CardAction_ActionName);
                                        if (!en.empty()) sections.push_back("<color=#7CFF7C>★ " + en + "</color>");
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        if (!action && rep.FromAction) {
            action = rep.FromAction;
        }

        // 3. 动作耗时与状态/卡牌变更详情
        if (action) {
            int32_t base_cost = read_field<int32_t>(action, off::CardAction_DaytimeCost);
            int32_t total_cost = read_field<int32_t>(action, off::CardAction_TotalDaytimeCost);
            int32_t show_cost = (total_cost > 0) ? total_cost : base_cost;
            if (show_cost > 0) {
                std::string tstr = std::to_string(show_cost) + zh::kTick + " (" + fmt_ticks(static_cast<float>(show_cost)) + ")";
                if (total_cost > 0 && total_cost != base_cost) {
                    tstr += " [" + std::string(zh::kBase) + ":" + std::to_string(base_cost) + "]";
                }
                sections.push_back(fmt_entry(zh::kTimeCostModifiers, tstr));
            }

            std::string act_desc = fmt_card_action(action, 0);
            if (!act_desc.empty()) {
                sections.push_back(act_desc);
            }
        }

        if (sections.empty()) return;

        std::string title = action ? read_localized_string(action, off::CardAction_ActionName) : "";
        std::string body = "<size=78%>";
        for (size_t i = 0; i < sections.size(); ++i) {
            if (i > 0) body += "\n";
            body += sections[i];
        }
        body += "</size>";

        // 直接写入按钮自身的 TooltipProvider.MyTooltip（若原版已有描述则保留并追加，避免双 Tooltip 竞争）
        void* my_tt = read_field<void*>(self, off::TooltipProvider_MyTooltip);
        if (my_tt) {
            std::string old_t = il2cpp_string_to_utf8(read_field<Il2CppString*>(my_tt, off::TooltipText_TooltipTitle));
            std::string old_c = il2cpp_string_to_utf8(read_field<Il2CppString*>(my_tt, off::TooltipText_TooltipContent));
            if (old_c == "dsfse") old_c.clear();
            std::string final_t = old_t.empty() ? title : old_t;
            std::string final_c = old_c.empty() ? body : (old_c + "\n" + body);
            update_tooltip_text(my_tt, final_t, final_c);
        } else {
            using fn_set_tt = void (*)(void*, Il2CppString*, Il2CppString*, Il2CppString*, int32_t, const void*);
            fn_at<fn_set_tt>(rva::TooltipProvider_SetTooltip)(
                self, new_il2cpp_string(title), new_il2cpp_string(body), new_il2cpp_string(""), 0, nullptr);
            void* created = read_field<void*>(self, off::TooltipProvider_MyTooltip);
            if (created) {
                using fn_add_tt = void (*)(void*, const void*);
                fn_at<fn_add_tt>(rva::Tooltip_AddTooltip)(created, nullptr);
            }
        }
    } catch (...) {}
}

void hook_dismantle_onhoverexit(void* self, const void* method) noexcept {
    try {
        void* tt = g_action_tooltip.get();
        if (tt) {
            using fn_rem_tt = void (*)(void*, const void*);
            fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
        }
        reset_tooltip_page();
    } catch (...) {}

    if (g_orig_dismantle_exit) {
        g_orig_dismantle_exit(self, method);
    }
}

void hook_dismantle_ondisable(void* self, const void* method) noexcept {
    try {
        void* tt = g_action_tooltip.get();
        if (tt) {
            using fn_rem_tt = void (*)(void*, const void*);
            fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
        }
        reset_tooltip_page();
    } catch (...) {}

    if (g_orig_dismantle_disable) {
        g_orig_dismantle_disable(self, method);
    }
}

} // namespace csti
