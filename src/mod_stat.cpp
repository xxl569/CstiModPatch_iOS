// 扩展 B-4：状态精确数值（1:1 全量对齐 PC CstiDetailedCardProgress Stat.cs）
// 覆盖：5 类修正来源（Stat/Card/Character/Perk/TimeOfDay 起止时段）、数值/速率分栏展示、
// CurrentStatuses.EffectsOnActions 动作耗时影响、UsesNovelty + StalenessMultiplier^n + 恢复刻数、
// 强启隐藏状态检视并设 InteractionButton.interactable = true、100 帧纯原生脏比对节流
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace csti {

using fn_void_1 = void (*)(void*, const void*);
using fn_affected_setup = void (*)(void*, void*, float, float, const void*);
using fn_influence_setup = void (*)(void*, void*, const void*);

fn_void_1 g_orig_statgfx_update = nullptr;
fn_affected_setup g_orig_affected_setup = nullptr;
fn_influence_setup g_orig_influence_setup = nullptr;

namespace {

// 小型固定槽位原生脏比对表（零堆分配，支持同屏 32 个状态图标独立节流）
struct StatDirtySlot {
    void* gfx = nullptr;
    void* status = nullptr;
    uint32_t val_bits = 0;
    uint32_t rate_bits = 0;
    int32_t mod_count = -1;
    int32_t stale_count = -1;
    int32_t status_count = -1;
    int32_t tick_z = -1;
};

constexpr int kMaxStatSlots = 32;
StatDirtySlot g_stat_slots[kMaxStatSlots]{};
int g_next_evict = 0;

inline uint32_t f2bits(float f) noexcept {
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}

StatDirtySlot* find_or_alloc_slot(void* gfx) noexcept {
    for (int i = 0; i < kMaxStatSlots; ++i) {
        if (g_stat_slots[i].gfx == gfx) return &g_stat_slots[i];
    }
    for (int i = 0; i < kMaxStatSlots; ++i) {
        if (g_stat_slots[i].gfx == nullptr) {
            g_stat_slots[i].gfx = gfx;
            return &g_stat_slots[i];
        }
    }
    StatDirtySlot* slot = &g_stat_slots[g_next_evict];
    g_next_evict = (g_next_evict + 1) % kMaxStatSlots;
    *slot = StatDirtySlot{};
    slot->gfx = gfx;
    return slot;
}

bool is_valid_mod_source(const StatModifierSource& src) noexcept {
    if (std::fabs(src.Value) < 1e-6f && std::fabs(src.Rate) < 1e-6f) return false;
    return src.Stat != nullptr || is_unity_alive(src.Card) ||
           is_unity_alive(src.Character) || is_unity_alive(src.Perk) ||
           src.TimeOfDay != nullptr;
}

std::string get_mod_source_name(const StatModifierSource& src) noexcept {
    if (src.Stat) {
        void* sm = read_field<void*>(src.Stat, off::InGameStat_StatModel);
        if (is_unity_alive(sm)) {
            std::string n = read_localized_string(sm, off::GameStat_GameName);
            if (!n.empty()) return n;
        }
    }
    if (is_unity_alive(src.Card)) {
        void* model = read_field<void*>(src.Card, off::InGameCardBase_CardModel);
        if (is_unity_alive(model)) {
            std::string n = read_localized_string(model, off::CardData_CardName);
            if (!n.empty()) return n;
        }
    }
    if (is_unity_alive(src.Character)) {
        std::string n = read_localized_string(src.Character, off::PlayerCharacter_CharacterName);
        if (!n.empty()) return n;
    }
    if (is_unity_alive(src.Perk)) {
        std::string n = read_localized_string(src.Perk, off::CharacterPerk_PerkName);
        if (!n.empty()) return n;
    }
    if (src.TimeOfDay) {
        std::string s_start = il2cpp_string_to_utf8(
            read_field<Il2CppString*>(src.TimeOfDay, off::TimeOfDayStatModSource_Start));
        std::string s_end = il2cpp_string_to_utf8(
            read_field<Il2CppString*>(src.TimeOfDay, off::TimeOfDayStatModSource_End));
        if (!s_start.empty() || !s_end.empty()) {
            return std::string(zh::kTime) + " " + s_start + "~" + s_end;
        }
        return zh::kTime;
    }
    return {};
}

std::string format_ingame_stat(void* in_stat) noexcept {
    if (!in_stat) return {};
    void* sm = read_field<void*>(in_stat, off::InGameStat_StatModel);
    if (!is_unity_alive(sm)) return {};

    using fn_f0 = float (*)(void*, const void*);
    const float cur_val = fn_at<fn_f0>(rva::InGameStat_get_SimpleCurrentValue)(in_stat, nullptr);
    const float cur_rate = fn_at<fn_f0>(rva::InGameStat_get_SimpleRatePerTick)(in_stat, nullptr);
    const Vector2 mm_val = read_field<Vector2>(sm, off::GameStat_MinMaxValue);
    const float base_val = read_field<float>(in_stat, off::InGameStat_CurrentBaseValue);
    const float base_rate = read_field<float>(in_stat, off::InGameStat_CurrentBaseRate);

    std::vector<std::string> texts;
    std::vector<std::string> value_mods;
    std::vector<std::string> rate_mods;

    // 1. 收集数值修正与速率修正分栏明细
    if (std::fabs(base_val) > 1e-6f) {
        value_mods.push_back(fmt_basic_entry(fmt_float(base_val, false, 2), zh::kBase, "yellow", 2));
    }
    if (std::fabs(base_rate) > 1e-6f) {
        rate_mods.push_back(fmt_rate_entry(base_rate, zh::kBase));
    }

    auto* mods = read_field<Il2CppListHeader*>(in_stat, off::InGameStat_ModifierSources);
    if (mods && mods->items && mods->size > 0 && mods->size <= 128) {
        const auto* arr = reinterpret_cast<const StatModifierSource*>(
            reinterpret_cast<const uint8_t*>(mods->items) + 0x20);
        for (int32_t i = 0; i < mods->size; ++i) {
            const auto& m = arr[i];
            if (!is_valid_mod_source(m)) continue;
            std::string src_name = get_mod_source_name(m);
            if (std::fabs(m.Rate) > 1e-6f) {
                rate_mods.push_back(fmt_rate_entry(m.Rate, src_name));
            }
            if (std::fabs(m.Value) > 1e-6f) {
                value_mods.push_back(fmt_tooltip_entry(m.Value, src_name, 2));
            }
        }
    }

    // 2. 顶部精确数值与 [Min, Max] + 数值修正分栏
    std::string stat_name = read_localized_string(sm, off::GameStat_GameName);
    if (stat_name.empty()) stat_name = get_unity_object_name(sm);
    texts.push_back(fmt_basic_entry(
        fmt_float(cur_val, false, 2) + ": [" + fmt_float(mm_val.x, false, 2) + ", " + fmt_float(mm_val.y, false, 2) + "]",
        stat_name));
    if (!value_mods.empty()) {
        texts.push_back(join_lines(value_mods));
    }

    // 3. 总速率与触顶/触底预估 + 速率修正分栏
    texts.push_back(fmt_rate(cur_rate, cur_val, mm_val.y, mm_val.x));
    if (!rate_mods.empty()) {
        texts.push_back(join_lines(rate_mods));
    }

    // 4. CurrentStatuses.EffectsOnActions 动作耗时影响
    auto* statuses = read_field<Il2CppListHeader*>(in_stat, off::InGameStat_CurrentStatuses);
    if (statuses && statuses->items && statuses->size > 0 && statuses->size <= 32) {
        auto* sarr = reinterpret_cast<void* const*>(
            reinterpret_cast<const uint8_t*>(statuses->items) + 0x20);
        for (int32_t i = 0; i < statuses->size; ++i) {
            void* st = sarr[i];
            if (!st) continue;
            auto* effs = read_field<Il2CppArrayHeader*>(st, off::StatStatus_EffectsOnActions);
            if (!effs || effs->max_length == 0 || effs->max_length > 32) continue;
            auto* earr = reinterpret_cast<void* const*>(
                reinterpret_cast<const uint8_t*>(effs) + 0x20);

            std::vector<std::string> eff_lines;
            for (uintptr_t j = 0; j < effs->max_length; ++j) {
                std::string el = fmt_action_duration_modifiers(earr[j], 2);
                if (!is_whitespace_only(el)) eff_lines.push_back(el);
            }
            if (!eff_lines.empty()) {
                texts.push_back(fmt_basic_entry(zh::kTimeCostModifiers, ""));
                texts.push_back(join_lines(eff_lines));
            }
        }
    }

    // 5. 新颖度与重复动作减益（UsesNovelty + StalenessMultiplier^n + 恢复刻数与周期）
    uint8_t uses_novelty = read_field<uint8_t>(sm, off::GameStat_UsesNovelty);
    auto* stales = read_field<Il2CppListHeader*>(in_stat, off::InGameStat_StalenessValues);
    if (uses_novelty && stales && stales->items && stales->size > 0 && stales->size <= 64) {
        float stale_mult = read_field<float>(sm, off::GameStat_StalenessMultiplier);
        int32_t cooldown = read_field<int32_t>(sm, off::GameStat_NoveltyCooldownDuration);
        int32_t cur_tick_z = 0;
        void* gm = g_cached_game_manager.get();
        if (is_unity_alive(gm)) {
            cur_tick_z = read_field<Vector3Int>(gm, off::GameManager_CurrentTickInfo).z;
        }

        const auto* sarr = reinterpret_cast<const StalenessData*>(
            reinterpret_cast<const uint8_t*>(stales->items) + 0x20);
        std::vector<std::string> stale_lines;
        if (std::fabs(stale_mult) > 1e-6f) {
            for (int32_t i = 0; i < stales->size; ++i) {
                if (sarr[i].Quantity <= -1) continue;
                std::string act = il2cpp_string_to_utf8(sarr[i].ModifierSource);
                float mult_val = std::pow(stale_mult, static_cast<float>(sarr[i].Quantity + 1));
                int32_t rem_ticks = cooldown - cur_tick_z + sarr[i].LastTick +
                                    std::max(0, sarr[i].Quantity) * cooldown;
                stale_lines.push_back(fmt_basic_entry(
                    fmt_float_g3(mult_val) + "x",
                    "(" + std::string(zh::kEst) + " " + std::to_string(rem_ticks) + "t) " + act,
                    "yellow", 2));
            }
        }
        if (!stale_lines.empty()) {
            std::string rate_hint = "(×" + fmt_float(1.0f / stale_mult, false, 2) + "/" +
                                    std::to_string(cooldown) + "t)";
            texts.push_back(fmt_basic_entry(zh::kActionStaleness, rate_hint));
            texts.push_back(join_lines(stale_lines));
        }
    }

    return "<size=75%>" + join_lines(texts) + "</size>";
}

void enable_interaction_button(void* host, size_t btn_offset) noexcept {
    if (!is_unity_alive(host)) return;
    void* btn = read_field<void*>(host, btn_offset);
    if (!is_unity_alive(btn)) return;
    using fn_set_inter = void (*)(void*, bool, const void*);
    fn_at<fn_set_inter>(rva::Selectable_set_interactable)(btn, true, nullptr);
}

} // namespace

void reset_stat_mod_cache() noexcept {
    for (int i = 0; i < kMaxStatSlots; ++i) {
        g_stat_slots[i] = StatDirtySlot{};
    }
    g_next_evict = 0;
}

void hook_statgfx_update(void* self, const void* method) noexcept {
    if (g_orig_statgfx_update) {
        g_orig_statgfx_update(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        // 仅在悬停/按住查看该状态图标时更新，彻底消除非悬停态开销
        uint8_t hovered = read_field<uint8_t>(self, off::TooltipProvider_IsHovered);
        if (!hovered) return;

        void* model_status = read_field<void*>(self, off::StatStatusGraphics_ModelStatus);
        if (!model_status) return;
        void* parent_stat = read_field<void*>(model_status, off::StatStatus_ParentStat);
        if (!parent_stat) return;

        using fn_f0 = float (*)(void*, const void*);
        float cur_val = fn_at<fn_f0>(rva::InGameStat_get_SimpleCurrentValue)(parent_stat, nullptr);
        float cur_rate = fn_at<fn_f0>(rva::InGameStat_get_SimpleRatePerTick)(parent_stat, nullptr);
        auto* mods = read_field<Il2CppListHeader*>(parent_stat, off::InGameStat_ModifierSources);
        auto* stales = read_field<Il2CppListHeader*>(parent_stat, off::InGameStat_StalenessValues);
        auto* statuses = read_field<Il2CppListHeader*>(parent_stat, off::InGameStat_CurrentStatuses);
        int32_t mc = mods ? mods->size : 0;
        int32_t sc = stales ? stales->size : 0;
        int32_t stc = statuses ? statuses->size : 0;
        int32_t tz = 0;
        void* gm = g_cached_game_manager.get();
        if (is_unity_alive(gm)) {
            tz = read_field<Vector3Int>(gm, off::GameManager_CurrentTickInfo).z;
        }

        uint32_t vb = f2bits(cur_val);
        uint32_t rb = f2bits(cur_rate);
        StatDirtySlot* slot = find_or_alloc_slot(self);
        if (slot->status == model_status && slot->val_bits == vb && slot->rate_bits == rb &&
            slot->mod_count == mc && slot->stale_count == sc &&
            slot->status_count == stc && slot->tick_z == tz) {
            return; // 纯原生签名未变，零托管分配直接返回
        }
        slot->status = model_status;
        slot->val_bits = vb;
        slot->rate_bits = rb;
        slot->mod_count = mc;
        slot->stale_count = sc;
        slot->status_count = stc;
        slot->tick_z = tz;

        std::string title = read_localized_string(model_status, off::StatStatus_GameName);
        if (title.empty()) {
            void* sm = read_field<void*>(parent_stat, off::InGameStat_StatModel);
            if (is_unity_alive(sm)) title = read_localized_string(sm, off::GameStat_GameName);
        }
        std::string desc = read_localized_string(model_status, off::StatStatus_Description);
        std::string detail = format_ingame_stat(parent_stat);
        if (detail.empty()) return;

        std::string content = is_whitespace_only(desc) ? detail : (desc + "\n" + detail);

        // 优先直接覆写 TooltipProvider.MyTooltip（走强制写屏障且显式写 HoldText=""）
        void* my_tt = read_field<void*>(self, off::TooltipProvider_MyTooltip);
        if (my_tt) {
            update_tooltip_text(my_tt, title, content, "");
        } else {
            using fn_set_tt = void (*)(void*, Il2CppString*, Il2CppString*, Il2CppString*, int32_t, const void*);
            fn_at<fn_set_tt>(rva::TooltipProvider_SetTooltip)(
                self, new_il2cpp_string(title), new_il2cpp_string(content), new_il2cpp_string(""), 0, nullptr);
        }
    } catch (...) {}
}

void hook_affected_stat_setup(void* self, void* game_stat, float rate_mod, float val_mod, const void* method) noexcept {
    // Prefix：强制清除 CannotBeInspected 并开启 InteractionButton.interactable
    try {
        if (is_unity_alive(game_stat)) {
            write_value_field<uint8_t>(game_stat, off::GameStat_CannotBeInspected, 0);
        }
        enable_interaction_button(self, off::AffectedStatInfo_InteractionButton);
    } catch (...) {}

    if (g_orig_affected_setup) {
        g_orig_affected_setup(self, game_stat, rate_mod, val_mod, method);
    }

    // Postfix 兜底：防止原 Setup 内部再将按钮置灰
    try {
        enable_interaction_button(self, off::AffectedStatInfo_InteractionButton);
    } catch (...) {}
}

void hook_stat_influence_setup(void* self, void* in_stat, const void* method) noexcept {
    try {
        if (in_stat) {
            void* sm = read_field<void*>(in_stat, off::InGameStat_StatModel);
            if (is_unity_alive(sm)) {
                write_value_field<uint8_t>(sm, off::GameStat_CannotBeInspected, 0);
            }
        }
    } catch (...) {}

    if (g_orig_influence_setup) {
        g_orig_influence_setup(self, in_stat, method);
    }

    // Postfix：强制开启 InteractionButton.interactable
    try {
        enable_interaction_button(self, off::StatInfluenceInfo_InteractionButton);
    } catch (...) {}
}

} // namespace csti
