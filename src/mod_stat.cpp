// 扩展 B-4：状态精确数值 / 上下限 / 速率来源拆解 / 触顶底预估 / 重复动作减益 / 强启隐藏状态检视
// 严格遵循师父红线：纯原生值类型脏比对节流 + il2cpp_gc_wbarrier_set_field 写屏障
#include "il2cpp_api.h"
#include "format_utils.h"
#include "locale_zh.h"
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

// 小型固定槽位原生脏比对表（零堆分配，支持同屏 32 个状态图标同时独立节流）
struct StatDirtySlot {
    void* gfx = nullptr;
    void* status = nullptr;
    uint32_t val_bits = 0;
    uint32_t rate_bits = 0;
    int32_t mod_count = -1;
    int32_t stale_count = -1;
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

std::string get_mod_source_name(const StatModifierSource& src) noexcept {
    if (is_unity_alive(src.Card)) {
        void* model = read_field<void*>(src.Card, off::InGameCardBase_CardModel);
        if (is_unity_alive(model)) {
            std::string n = read_localized_string(model, off::CardData_CardName);
            if (!n.empty()) return n;
        }
    }
    if (src.Stat) {
        void* sm = read_field<void*>(src.Stat, off::InGameStat_StatModel);
        if (is_unity_alive(sm)) {
            std::string n = read_localized_string(sm, off::GameStat_GameName);
            if (!n.empty()) return n;
        }
    }
    if (src.TimeOfDay) return zh::kTime;
    return zh::kBase;
}

std::string format_ingame_stat(void* in_stat, void* model_status) noexcept {
    if (!in_stat) return {};
    void* sm = read_field<void*>(in_stat, off::InGameStat_StatModel);
    if (!is_unity_alive(sm)) return {};

    using fn_f0 = float (*)(void*, const void*);
    float cur_val = fn_at<fn_f0>(rva::InGameStat_get_SimpleCurrentValue)(in_stat, nullptr);
    float cur_rate = fn_at<fn_f0>(rva::InGameStat_get_SimpleRatePerTick)(in_stat, nullptr);
    Vector2 mm_val = read_field<Vector2>(sm, off::GameStat_MinMaxValue);
    Vector2 mm_rate = read_field<Vector2>(sm, off::GameStat_MinMaxRate);

    std::vector<std::string> lines;

    // 保留原状态说明
    if (model_status) {
        std::string desc = read_localized_string(model_status, off::StatStatus_Description);
        if (!desc.empty()) lines.push_back(desc);
    }

    // 1. 精确数值与 [Min, Max] + 速率 + 触顶/触底预估
    std::string header = fmt_float(cur_val, false, 2) + " [" + fmt_float(mm_val.x, false, 0) + ", " + fmt_float(mm_val.y, false, 0) + "]";
    if (std::fabs(cur_rate) > 0.0005f) {
        header += "  " + color_float(cur_rate, true) + "/" + zh::kTick;
        if (cur_rate > 0.0f && mm_val.y > cur_val) {
            header += " [" + std::string(zh::kEst) + " " + fmt_ticks((mm_val.y - cur_val) / cur_rate) + "]";
        } else if (cur_rate < 0.0f && cur_val > mm_val.x) {
            header += " [" + std::string(zh::kEst) + " " + fmt_ticks((cur_val - mm_val.x) / (-cur_rate)) + "]";
        }
    }
    lines.push_back(header);

    // 若状态有值域区间，标出当前状态阈值
    if (model_status) {
        Vector2Int sr = read_field<Vector2Int>(model_status, off::StatStatus_ValueRange);
        if (sr.x != 0 || sr.y != 0) {
            lines.push_back("  " + color_range_int(sr));
        }
    }

    // 2. 基础值/基础速率
    float base_val = read_field<float>(in_stat, off::InGameStat_CurrentBaseValue);
    float base_rate = read_field<float>(in_stat, off::InGameStat_CurrentBaseRate);
    if (std::fabs(base_rate) > 0.0005f || std::fabs(base_val - cur_val) > 0.001f) {
        std::string bstr = fmt_float(base_val, false, 2);
        if (std::fabs(base_rate) > 0.0005f) {
            bstr += "  " + color_float(base_rate, true) + "/" + zh::kTick;
        }
        if (std::fabs(mm_rate.x) > 0.001f || std::fabs(mm_rate.y) > 0.001f) {
            bstr += " ([" + fmt_float(mm_rate.x, false, 1) + "," + fmt_float(mm_rate.y, false, 1) + "])";
        }
        lines.push_back(fmt_entry(zh::kBase, bstr, 2));
    }

    // 3. 修正来源拆解（上限展示前 10 条避免爆页）
    auto* mods = read_field<Il2CppListHeader*>(in_stat, off::InGameStat_ModifierSources);
    if (mods && mods->items && mods->size > 0 && mods->size <= 128) {
        const auto* arr = reinterpret_cast<const StatModifierSource*>(
            reinterpret_cast<const uint8_t*>(mods->items) + 0x20);
        int shown = 0;
        for (int32_t i = 0; i < mods->size && shown < 10; ++i) {
            const auto& m = arr[i];
            if (std::fabs(m.Value) < 0.001f && std::fabs(m.Rate) < 0.001f) continue;
            std::string mstr;
            if (std::fabs(m.Value) >= 0.001f) mstr += color_float(m.Value, true);
            if (std::fabs(m.Rate) >= 0.001f) {
                if (!mstr.empty()) mstr += " ";
                mstr += color_float(m.Rate, true) + "/" + zh::kTick;
            }
            lines.push_back(fmt_entry(get_mod_source_name(m), mstr, 2));
            ++shown;
        }
    }

    // 4. 重复动作减益（Staleness）
    auto* stales = read_field<Il2CppListHeader*>(in_stat, off::InGameStat_StalenessValues);
    if (stales && stales->items && stales->size > 0 && stales->size <= 64) {
        const auto* arr = reinterpret_cast<const StalenessData*>(
            reinterpret_cast<const uint8_t*>(stales->items) + 0x20);
        int shown = 0;
        for (int32_t i = 0; i < stales->size && shown < 5; ++i) {
            if (arr[i].Quantity <= 0) continue;
            std::string act = il2cpp_string_to_utf8(arr[i].ModifierSource);
            if (act.empty()) continue;
            if (shown == 0) lines.push_back(std::string(zh::kActionStaleness) + ":");
            lines.push_back(fmt_entry(act, "x" + std::to_string(arr[i].Quantity), 2));
            ++shown;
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
        int32_t mc = mods ? mods->size : 0;
        int32_t sc = stales ? stales->size : 0;

        uint32_t vb = f2bits(cur_val);
        uint32_t rb = f2bits(cur_rate);
        StatDirtySlot* slot = find_or_alloc_slot(self);
        if (slot->status == model_status && slot->val_bits == vb && slot->rate_bits == rb &&
            slot->mod_count == mc && slot->stale_count == sc) {
            return; // 纯原生签名未变，零托管分配直接返回
        }
        slot->status = model_status;
        slot->val_bits = vb;
        slot->rate_bits = rb;
        slot->mod_count = mc;
        slot->stale_count = sc;

        std::string title = read_localized_string(model_status, off::StatStatus_GameName);
        if (title.empty()) {
            void* sm = read_field<void*>(parent_stat, off::InGameStat_StatModel);
            if (is_unity_alive(sm)) title = read_localized_string(sm, off::GameStat_GameName);
        }
        std::string content = format_ingame_stat(parent_stat, model_status);
        if (content.empty()) return;

        // 优先直接覆写 TooltipProvider.MyTooltip（走强制写屏障），或通过 SetTooltip 刷新
        void* my_tt = read_field<void*>(self, off::TooltipProvider_MyTooltip);
        if (my_tt) {
            update_tooltip_text(my_tt, title, content);
        } else {
            using fn_set_tt = void (*)(void*, Il2CppString*, Il2CppString*, Il2CppString*, int32_t, const void*);
            fn_at<fn_set_tt>(rva::TooltipProvider_SetTooltip)(
                self, new_il2cpp_string(title), new_il2cpp_string(content), new_il2cpp_string(""), 0, nullptr);
        }
    } catch (...) {}
}

void hook_affected_stat_setup(void* self, void* game_stat, float rate_mod, float val_mod, const void* method) noexcept {
    // Prefix：强制清除 CannotBeInspected，允许玩家点击检视所有隐藏状态
    try {
        if (is_unity_alive(game_stat)) {
            write_value_field<uint8_t>(game_stat, off::GameStat_CannotBeInspected, 0);
        }
    } catch (...) {}

    if (g_orig_affected_setup) {
        g_orig_affected_setup(self, game_stat, rate_mod, val_mod, method);
    }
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
}

} // namespace csti
