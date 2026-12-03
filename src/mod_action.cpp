// 扩展 B-5：拆解 / 建造 / 探索 / 特殊动作集按钮详情（1:1 全量对齐 PC Action.cs）
// 严格遵循师父红线 2：独立 ActionTooltip + 固定哨兵剥离双保险，彻底消灭重复悬停叠写与 dsfse
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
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

void remove_action_tooltip_if_active() noexcept {
    void* tt = g_action_tooltip.get();
    if (tt) {
        using fn_rem_tt = void (*)(void*, const void*);
        fn_at<fn_rem_tt>(rva::Tooltip_RemoveTooltip)(tt, nullptr);
    }
}

} // namespace

void reset_action_mod_cache() noexcept {
    remove_action_tooltip_if_active();
    g_action_tooltip.reset();
}

void hook_dismantle_onhoverenter(void* self, const void* method) noexcept {
    if (g_orig_dismantle_enter) {
        g_orig_dismantle_enter(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        ensure_popup_types();

        // 优先从按钮自身 GM 字段取 GameManager，若空则回退全局缓存
        void* gm = read_field<void*>(self, off::DismantleActionButton_GM);
        if (!is_unity_alive(gm)) gm = g_cached_game_manager.get();

        std::vector<std::string> texts;
        CollectionDropReport rep = read_field<CollectionDropReport>(self, off::DismantleActionButton_DropReport);

        // 1. 若按钮已携带 DropReport 且包含成功掉落，先展开掉落表
        if (is_unity_alive(rep.FromCard) && rep.FromAction != nullptr) {
            using fn_has_drop = bool (*)(void*, const void*);
            bool has_drop = fn_at<fn_has_drop>(rva::CardAction_get_HasSuccessfulDrop)(rep.FromAction, nullptr);
            if (has_drop && rep.DropsInfo && rep.DropsInfo->max_length > 0) {
                std::string dl = fmt_card_drop_list(rep, rep.FromCard, true, true, true, rep.FromAction, 0);
                if (!is_whitespace_only(dl)) texts.push_back(dl);
            }
        }

        // 2. 定位当前按钮所属弹窗及目标卡牌/动作
        void* inspect_popup = get_component_in_parent_by_type(self, s_type_inspect_popup);
        void* explore_popup = get_component_in_parent_by_type(self, s_type_explore_popup);
        void* bp_popup = get_component_in_parent_by_type(self, s_type_bp_popup);

        void* current_card = nullptr;
        void* action = nullptr;
        const int32_t btn_idx = read_field<int32_t>(self, off::IndexButton_Index);

        if (is_unity_alive(inspect_popup) &&
            is_unity_alive(read_field<void*>(inspect_popup, off::InspectionPopup_CurrentCard))) {
            void* pcard = read_field<void*>(inspect_popup, off::InspectionPopup_CurrentCard);
            void* liq = read_field<void*>(pcard, off::InGameCardBase_ContainedLiquid);
            current_card = is_unity_alive(liq) ? liq : pcard;

            uint8_t is_bp = read_field<uint8_t>(current_card, off::InGameCardBase_IsBlueprintInstance);
            if (is_bp && is_unity_alive(bp_popup)) {
                if (btn_idx == -2) {
                    action = read_field<void*>(bp_popup, off::BlueprintConstructionPopup_CurrentBuildAction);
                } else if (btn_idx == -1) {
                    action = read_field<void*>(bp_popup, off::BlueprintConstructionPopup_CurrentDeconAction);
                }
            } else {
                auto* c_actions = read_field<Il2CppArrayHeader*>(current_card, off::InGameCardBase_DismantleActions);
                void* pmodel = read_field<void*>(pcard, off::InGameCardBase_CardModel);
                int32_t cannot_empty = (is_unity_alive(pmodel) &&
                                        read_field<uint8_t>(pmodel, off::CardData_CannotEmpty)) ? -1 : 0;
                int32_t base_len = (c_actions ? static_cast<int32_t>(c_actions->max_length) : 0) + cannot_empty;

                if (c_actions && btn_idx >= 0 && btn_idx < base_len) {
                    auto* arr = reinterpret_cast<void* const*>(
                        reinterpret_cast<const uint8_t*>(c_actions) + 0x20);
                    action = arr[btn_idx];
                } else if (is_unity_alive(liq)) {
                    auto* p_actions = read_field<Il2CppArrayHeader*>(pcard, off::InGameCardBase_DismantleActions);
                    int32_t rel = btn_idx - base_len;
                    if (p_actions && rel >= 0 && rel < static_cast<int32_t>(p_actions->max_length)) {
                        auto* arr = reinterpret_cast<void* const*>(
                            reinterpret_cast<const uint8_t*>(p_actions) + 0x20);
                        action = arr[rel];
                        current_card = pcard;
                    }
                }
            }
        } else if (is_unity_alive(explore_popup) &&
                   is_unity_alive(read_field<void*>(explore_popup, off::ExplorationPopup_ExplorationCard))) {
            int32_t phase = read_field<int32_t>(explore_popup, off::ExplorationPopup_CurrentPhase);
            if (get_unity_object_name(self) == "Button" || phase != 0) return;

            current_card = read_field<void*>(explore_popup, off::ExplorationPopup_ExplorationCard);
            void* emodel = read_field<void*>(current_card, off::InGameCardBase_CardModel);
            if (is_unity_alive(emodel)) {
                auto* dlist = read_field<Il2CppListHeader*>(emodel, off::CardData_DismantleActions);
                if (dlist && dlist->items && dlist->size > 0) {
                    auto* arr = reinterpret_cast<void* const*>(
                        reinterpret_cast<const uint8_t*>(dlist->items) + 0x20);
                    action = arr[0];
                }
                if (action) {
                    void* edata = read_field<void*>(current_card, off::InGameCardBase_ExplorationData);
                    float cur_exp = edata ? read_field<float>(edata, off::ExplorationSaveData_CurrentExploration) : 0.0f;
                    float add_exp = read_field<float>(action, off::DismantleCardAction_ExplorationValue);
                    if (edata) {
                        texts.push_back(fmt_basic_entry(fmt_percent(cur_exp, 2), zh::kCurrentExploration));
                    }
                    texts.push_back(fmt_basic_entry(color_float(add_exp, true), zh::kExplorationValue));

                    // 展开本次探索跨越阈值的 ExplorationResult.Action 完整掉落与动作变更
                    auto* eres = read_field<Il2CppArrayHeader*>(emodel, off::CardData_ExplorationResults);
                    if (edata && eres && eres->max_length > 0 && eres->max_length <= 32) {
                        auto* earr = reinterpret_cast<void* const*>(
                            reinterpret_cast<const uint8_t*>(eres) + 0x20);
                        for (uintptr_t i = 0; i < eres->max_length; ++i) {
                            void* er = earr[i];
                            if (!er) continue;
                            float trig = read_field<float>(er, off::ExplorationResult_TriggerValue);
                            if (cur_exp < trig && (cur_exp + add_exp) >= trig) {
                                void* eact = read_field<void*>(er, off::ExplorationResult_Action);
                                if (!eact) continue;
                                std::string en = read_localized_string(eact, off::CardAction_ActionName);
                                texts.push_back(fmt_basic_entry(en, ""));
                                CollectionDropReport erep{};
                                if (safe_get_drop_report(gm, eact, current_card, false, erep)) {
                                    std::string edl = fmt_card_drop_list(erep, current_card, true, true, true, action, 2);
                                    if (!is_whitespace_only(edl)) texts.push_back(edl);
                                }
                                std::string eact_txt = fmt_card_action(eact, current_card, 2);
                                if (!is_whitespace_only(eact_txt)) texts.push_back(eact_txt);
                            }
                        }
                    }

                    Vector2Int mm_drops = read_field<Vector2Int>(action, off::DismantleCardAction_MinMaxExplorationDrops);
                    texts.push_back(fmt_basic_entry(fmt_min_max_int(mm_drops), zh::kExplorationDropsCount));
                }
            }
        } else if (is_unity_alive(inspect_popup) &&
                   is_unity_alive(read_field<void*>(inspect_popup, off::InspectionPopup_CurrentSet))) {
            // 特殊动作集合（例如跳过时间 TimeSkipOptions）
            void* action_set = read_field<void*>(inspect_popup, off::InspectionPopup_CurrentSet);
            if (get_unity_object_name(action_set) == "TimeSkipOptions") {
                auto* s_actions = read_field<Il2CppArrayHeader*>(action_set, off::SpecialActionSet_Actions);
                if (s_actions && btn_idx >= 0 && btn_idx < static_cast<int32_t>(s_actions->max_length)) {
                    auto* arr = reinterpret_cast<void* const*>(
                        reinterpret_cast<const uint8_t*>(s_actions) + 0x20);
                    action = arr[btn_idx];
                }
            }
        }

        if (!action && rep.FromAction) {
            action = rep.FromAction;
            if (!current_card && is_unity_alive(rep.FromCard)) {
                current_card = rep.FromCard;
            }
        }

        // 3. 空 DropReport 按需补算 + 完整动作详情（耗时来源、AllStatModifiers、ReceivingCardChanges）
        if (action) {
            auto* prod = read_field<Il2CppArrayHeader*>(action, off::CardAction_ProducedCards);
            if ((!rep.DropsInfo || rep.DropsInfo->max_length == 0) && prod && prod->max_length > 0) {
                CollectionDropReport computed{};
                if (safe_get_drop_report(gm, action, current_card, true, computed)) {
                    std::string dl = fmt_card_drop_list(computed, current_card, true, true, true, action, 0);
                    if (!is_whitespace_only(dl)) texts.push_back(dl);
                }
            }
            std::string act_desc = fmt_card_action(action, current_card, 0);
            if (!is_whitespace_only(act_desc)) texts.push_back(act_desc);
        }

        std::string new_content = join_lines(texts);
        if (is_whitespace_only(new_content)) return;

        // 4. 师父红线 2：只读 self->MyTooltip 原始文本并经哨兵剥离，写入独立 g_action_tooltip(Priority=0)，
        //    彻底杜绝连续悬停重复叠写与 dsfse 占位！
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
        if (org_title.empty() && action) {
            org_title = read_localized_string(action, off::CardAction_ActionName);
        }

        std::string final_content = org_content.empty()
            ? ("<size=70%>" + new_content + "</size>")
            : (org_content + kActionInjectSentinel + "\n<size=70%>" + new_content + "</size>");

        // 先 Remove 再 Add，确保 g_action_tooltip 始终处于 CurrentTooltips 末尾（size - 1）覆盖渲染
        remove_action_tooltip_if_active();
        void* tt = g_action_tooltip.get();
        if (!tt) {
            tt = create_tooltip_text(org_title, final_content, 0, org_hold);
            if (tt) g_action_tooltip.set(tt);
        } else {
            write_value_field<int32_t>(tt, off::TooltipText_Priority, 0);
            write_value_field<float>(tt, off::TooltipText_NormalizedHoldTime, 0.0f);
            update_tooltip_text(tt, org_title, final_content, org_hold);
        }
        if (tt) {
            using fn_add_tt = void (*)(void*, const void*);
            fn_at<fn_add_tt>(rva::Tooltip_AddTooltip)(tt, nullptr);
        }
    } catch (...) {}
}

void hook_dismantle_onhoverexit(void* self, const void* method) noexcept {
    try {
        remove_action_tooltip_if_active();
        reset_tooltip_page();
    } catch (...) {}

    if (g_orig_dismantle_exit) {
        g_orig_dismantle_exit(self, method);
    }
}

void hook_dismantle_ondisable(void* self, const void* method) noexcept {
    try {
        remove_action_tooltip_if_active();
        reset_tooltip_page();
    } catch (...) {}

    if (g_orig_dismantle_disable) {
        g_orig_dismantle_disable(self, method);
    }
}

} // namespace csti
