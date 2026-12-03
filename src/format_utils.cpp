#include "format_utils.h"
#include "il2cpp_api.h"
#include "locale_zh.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace csti {

namespace {

// 全局开关：默认隐藏不可能掉落集合（与 PC 原版 HideImpossibleDropSet = true 保持一致）
constexpr bool kHideImpossibleDropSet = true;

inline float vec2_mag_sq(Vector2 v) noexcept {
    return v.x * v.x + v.y * v.y;
}

inline bool approx_eq(float a, float b) noexcept {
    return std::fabs(a - b) < 0.0001f;
}

std::string get_card_model_name(void* card_data) noexcept {
    if (!is_unity_alive(card_data)) return {};
    std::string n = read_localized_string(card_data, off::CardData_CardName);
    if (n.empty()) n = get_unity_object_name(card_data);
    return n;
}

std::string get_card_base_model_name(void* card_base) noexcept {
    if (!is_unity_alive(card_base)) return {};
    void* model = read_field<void*>(card_base, off::InGameCardBase_CardModel);
    return get_card_model_name(model);
}

} // namespace

std::string to_lower_ascii(const std::string& s) noexcept {
    std::string out = s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

bool is_whitespace_only(const std::string& s) noexcept {
    for (unsigned char c : s) {
        if (!std::isspace(c)) return false;
    }
    return true;
}

std::string join_lines(const std::vector<std::string>& lines, const char* delim) noexcept {
    std::string out;
    const char* sep = delim ? delim : "\n";
    bool first = true;
    for (const auto& line : lines) {
        if (line.empty()) continue;
        if (!first) out += sep;
        out += line;
        first = false;
    }
    return out;
}

std::string fmt_float(float v, bool show_plus, int max_dec) noexcept {
    if (!std::isfinite(v)) return "0";
    if (std::fabs(v) < 0.0005f) v = 0.0f;
    char buf[64];
    if (max_dec <= 0) {
        std::snprintf(buf, sizeof(buf), show_plus ? "%+.0f" : "%.0f", v);
        std::string s(buf);
        if (s == "-0") s = show_plus ? "+0" : "0";
        return s;
    }
    std::snprintf(buf, sizeof(buf),
                  max_dec == 1 ? (show_plus ? "%+.1f" : "%.1f")
                               : (show_plus ? "%+.2f" : "%.2f"),
                  v);
    std::string s(buf);
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s == "-0") s = show_plus ? "+0" : "0";
    if (!show_plus && s == "+0") s = "0";
    return s;
}

std::string fmt_float_g3(float v) noexcept {
    if (!std::isfinite(v)) return "0";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.3g", v);
    return buf;
}

std::string fmt_percent(float ratio_0_to_1, int dec) noexcept {
    if (!std::isfinite(ratio_0_to_1)) return "0%";
    return fmt_float(ratio_0_to_1 * 100.0f, false, dec) + "%";
}

const char* color_tag_from_float(float num) noexcept {
    if (num > 0.00001f) return "<color=\"green\">";
    if (num < -0.00001f) return "<color=\"red\">";
    return "<color=\"yellow\">";
}

std::string color_float(float num, bool as_percent, bool reverse_color) noexcept {
    if (!std::isfinite(num)) num = 0.0f;
    if (std::fabs(num) < 0.00001f) num = 0.0f;
    float color_val = reverse_color ? -num : num;
    const char* tag = color_tag_from_float(color_val);
    std::string body;
    if (as_percent) {
        body = fmt_float(num * 100.0f, true, 2) + "%";
    } else {
        body = fmt_float(num, true, 2);
    }
    if (body == "0" || body == "-0") body = "+0";
    return std::string(tag) + body + "</color>";
}

std::string fmt_min_max(Vector2 mm) noexcept {
    if (approx_eq(mm.x, mm.y)) {
        return color_float(mm.x);
    }
    return "[" + color_float(mm.x) + ", " + color_float(mm.y) + "]";
}

std::string fmt_min_max_int(Vector2Int mm) noexcept {
    if (mm.x == mm.y) {
        return color_float(static_cast<float>(mm.x));
    }
    return "[" + color_float(static_cast<float>(mm.x)) + ", " + color_float(static_cast<float>(mm.y)) + "]";
}

std::string fmt_indent_open(int indent) noexcept {
    float em = static_cast<float>(std::max(0, indent)) / 2.2f;
    return "<indent=" + fmt_float(em, false, 2) + "em>";
}

std::string fmt_basic_entry(
    const std::string& s1,
    const std::string& s2,
    const char* s1_color,
    int indent
) noexcept {
    const char* col = (s1_color && s1_color[0] != '\0') ? s1_color : "yellow";
    std::string out = fmt_indent_open(indent) + "<color=\"" + col + "\">" + s1 + "</color>";
    if (!s2.empty()) {
        out += " " + s2;
    }
    out += "</indent>";
    return out;
}

std::string fmt_tooltip_entry(float value, const std::string& name, int indent) noexcept {
    return fmt_indent_open(indent) + color_float(value) + " " + name + "</indent>";
}

std::string fmt_rate_entry(float value, const std::string& name) noexcept {
    return fmt_tooltip_entry(value, name, 4);
}

std::string fmt_weight(float weight) noexcept {
    return "<color=\"yellow\">" + fmt_float(weight, false, 1) + "</color> " + zh::kWeight;
}

std::string fmt_progress(float current, float max, const std::string& name, int indent) noexcept {
    std::string spaces(static_cast<size_t>(std::max(0, indent)), ' ');
    return spaces + "<color=\"yellow\">" + fmt_float(current, false, 2) + "/" +
           fmt_float(max, false, 2) + "</color> " + name;
}

std::string translate_durability_label(const std::string& raw, const char* fallback_zh) noexcept {
    if (is_whitespace_only(raw)) return fallback_zh ? fallback_zh : "";
    std::string lo = to_lower_ascii(raw);
    if (lo == "spoilage" || lo == "freshness" || lo == "decay") return zh::kSpoilage;
    if (lo == "usage" || lo == "durability" || lo == "uses" || lo == "wear") return zh::kUsage;
    if (lo == "fuel" || lo == "fire" || lo == "burn") return zh::kFuel;
    if (lo == "progress" || lo == "charges" || lo == "growth") return zh::kProgress;
    if (lo == "liquid" || lo == "water") return zh::kLiquid;
    return raw;
}

std::string get_durability_stat_label(void* dur_stat, const char* fallback_zh) noexcept {
    if (!dur_stat) return fallback_zh ? fallback_zh : "";
    std::string raw = read_localized_string(dur_stat, off::DurabilityStat_CardStatName);
    return translate_durability_label(raw, fallback_zh);
}

std::string fmt_timespan_from_ticks(float ticks) noexcept {
    if (!std::isfinite(ticks) || ticks <= 0.0f) {
        return std::string("0") + zh::kHour;
    }
    int total_ticks = static_cast<int>(std::ceil(ticks));
    int total_minutes = total_ticks * 15;
    int days = total_minutes / (24 * 60);
    int hours = (total_minutes % (24 * 60)) / 60;
    if (days >= 1) {
        return std::to_string(days) + zh::kDay + std::to_string(hours) + zh::kHour;
    }
    return std::to_string(hours) + zh::kHour;
}

std::string fmt_ticks(float ticks) noexcept {
    if (!std::isfinite(ticks) || ticks <= 0.0f) return "0";
    int total_ticks = static_cast<int>(std::ceil(ticks));
    int days = total_ticks / 96;
    int rem = total_ticks % 96;
    float hours = static_cast<float>(rem) / 4.0f;
    std::string out;
    if (days > 0) {
        out += std::to_string(days) + zh::kDay;
    }
    if (rem > 0 || days == 0) {
        out += fmt_float(hours, false, 2) + zh::kHour;
    }
    return out;
}

std::string fmt_rate(
    float value,
    float current,
    float max,
    float min,
    void* current_card,
    void* dur_stat
) noexcept {
    std::string est;
    std::string title_line;
    std::string drop_list;
    std::string action_text;

    void* gm = g_cached_game_manager.get();

    if (value > 0.00001f && current < max) {
        float t = std::fabs((max - current) / value);
        int ceil_t = static_cast<int>(std::ceil(t));
        est = " (" + std::string(zh::kEst) + " " + std::to_string(ceil_t) + "t/" + fmt_timespan_from_ticks(t) + ")";
        if (dur_stat && is_unity_alive(current_card)) {
            uint8_t has_full = read_field<uint8_t>(dur_stat, off::DurabilityStat_HasActionOnFull);
            void* on_full = read_field<void*>(dur_stat, off::DurabilityStat_OnFull);
            if (has_full && on_full) {
                title_line = fmt_basic_entry(zh::kOnFullTitle, "", "yellow", 4);
                CollectionDropReport rep{};
                if (safe_get_drop_report(gm, on_full, current_card, false, rep)) {
                    drop_list = fmt_card_drop_list(rep, current_card, true, true, true, on_full, 6);
                }
                action_text = fmt_card_action(on_full, current_card, 6);
            }
        }
    } else if (value < -0.00001f && current > min) {
        float t = std::fabs((current - min) / value);
        int ceil_t = static_cast<int>(std::ceil(t));
        est = " (" + std::string(zh::kEst) + " " + std::to_string(ceil_t) + "t/" + fmt_timespan_from_ticks(t) + ")";
        if (dur_stat && is_unity_alive(current_card)) {
            uint8_t has_zero = read_field<uint8_t>(dur_stat, off::DurabilityStat_HasActionOnZero);
            void* on_zero = read_field<void*>(dur_stat, off::DurabilityStat_OnZero);
            if (has_zero && on_zero) {
                title_line = fmt_basic_entry(zh::kOnZeroTitle, "", "yellow", 4);
                void* model = read_field<void*>(current_card, off::InGameCardBase_CardModel);
                // 师父红线 3：查天气/唯一卡 OnZero 掉落前临时清零 UniqueOnBoard，RAII 守卫确保 100% 还原
                CollectionDropReport rep{};
                bool has_rep = false;
                {
                    UniqueOnBoardGuard guard(model);
                    has_rep = safe_get_drop_report(gm, on_zero, current_card, false, rep);
                }
                if (has_rep) {
                    drop_list = fmt_card_drop_list(rep, current_card, true, true, true, on_zero, 6);
                }
                action_text = fmt_card_action(on_zero, current_card, 6);
            }
        }
    }

    std::vector<std::string> lines;
    lines.push_back(fmt_tooltip_entry(value, std::string(zh::kRate) + "<size=70%>" + est + "</size>", 2));
    if (!is_whitespace_only(title_line)) lines.push_back(title_line);
    if (!is_whitespace_only(drop_list)) lines.push_back(drop_list);
    if (!is_whitespace_only(action_text)) lines.push_back(action_text);
    return join_lines(lines);
}

std::string fmt_progress_and_rate(
    float current,
    float max,
    const std::string& name,
    float rate,
    void* current_card,
    void* dur_stat,
    int indent
) noexcept {
    return fmt_progress(current, max, name, indent) + "\n" +
           fmt_rate(rate, current, max, 0.0f, current_card, dur_stat);
}

std::string fmt_weapon_stats(Vector2 clash, Vector2 damage, float reach, int indent) noexcept {
    std::string out = fmt_basic_entry(zh::kWeaponStats, "", "yellow", indent) + "\n<size=75%>";
    out += fmt_basic_entry(fmt_min_max(clash), zh::kWeaponClash, "yellow", indent + 2) + "\n";
    out += fmt_basic_entry(fmt_min_max(damage), zh::kWeaponDamage, "yellow", indent + 2) + "\n";
    out += fmt_basic_entry(color_float(reach), zh::kWeaponReach, "yellow", indent + 2) + "</size>";
    return out;
}

std::string fmt_card_drop_list(
    const CollectionDropReport& report,
    void* from_card,
    bool with_stat,
    bool with_card,
    bool with_durability,
    void* action,
    int indent
) noexcept {
    if (!report.DropsInfo || report.DropsInfo->max_length == 0 || report.DropsInfo->max_length > 64) {
        return {};
    }

    const auto* arr = reinterpret_cast<const CollectionDropInfo*>(
        reinterpret_cast<const uint8_t*>(report.DropsInfo) + 0x20);
    const uintptr_t len = report.DropsInfo->max_length;

    using fn_get_pct = float (*)(const CollectionDropReport*, int32_t, bool, bool, bool, const void*);
    using fn_final_w = int32_t (*)(const CollectionDropInfo*, const void*);
    using fn_drops_liq = bool (*)(void*, const void*);

    void* from_model = is_unity_alive(from_card)
        ? read_field<void*>(from_card, off::InGameCardBase_CardModel)
        : nullptr;

    std::vector<std::string> texts;
    for (uintptr_t i = 0; i < len; ++i) {
        const auto& info = arr[i];
        float drop_rate = fn_at<fn_get_pct>(rva::CollectionDropReport_GetDropPercent)(
            &report, static_cast<int32_t>(i), with_stat, with_card, with_durability, nullptr);
        int32_t final_weight = fn_at<fn_final_w>(rva::CollectionDropInfo_get_FinalWeight)(&info, nullptr);

        if (kHideImpossibleDropSet && len != 1 && drop_rate < 0.00001f &&
            (!info.IsSuccess || final_weight < -10000)) {
            continue;
        }

        // 按 (CardType, CardName) 归并重复掉落计数，对齐 PC 原版 GroupBy 效果
        struct DropGroup {
            int32_t type;
            std::string name;
            int count;
        };
        std::vector<DropGroup> groups;
        uintptr_t drops_len = 0;
        if (info.Drops && info.Drops->max_length > 0 && info.Drops->max_length <= 64) {
            drops_len = info.Drops->max_length;
            auto* cards = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(info.Drops) + 0x20);
            for (uintptr_t j = 0; j < drops_len; ++j) {
                if (!is_unity_alive(cards[j])) continue;
                int32_t ctype = read_field<int32_t>(cards[j], off::CardData_CardType);
                std::string cname = get_card_model_name(cards[j]);
                if (cname.empty()) continue;
                bool merged = false;
                for (auto& g : groups) {
                    if (g.type == ctype && g.name == cname) {
                        ++g.count;
                        merged = true;
                        break;
                    }
                }
                if (!merged) {
                    groups.push_back({ctype, cname, 1});
                }
            }
        }

        std::string drop_card_texts;
        for (size_t g = 0; g < groups.size(); ++g) {
            if (g > 0) drop_card_texts += ", ";
            drop_card_texts += color_float(static_cast<float>(groups[g].count)) + " (" +
                               zh::card_type_name(groups[g].type) + ")" + groups[g].name;
        }

        // 集合内液体掉落（对齐 PC Action.cs 第 158-166 行）
        if (action) {
            auto* prod = read_field<Il2CppArrayHeader*>(action, off::CardAction_ProducedCards);
            if (prod && prod->max_length > 0) {
                auto* cols = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(prod) + 0x20);
                void* col0 = cols[0];
                if (col0 && fn_at<fn_drops_liq>(rva::CardsDropCollection_get_DropsLiquid)(col0, nullptr)) {
                    LiquidDrop ldrop = read_field<LiquidDrop>(col0, off::CardsDropCollection_CurrentLiquidDrop);
                    if (is_unity_alive(ldrop.LiquidCard)) {
                        int32_t ltype = read_field<int32_t>(ldrop.LiquidCard, off::CardData_CardType);
                        std::string lname = get_card_model_name(ldrop.LiquidCard);
                        std::string ltext = fmt_min_max(ldrop.Quantity) + " (" + zh::card_type_name(ltype) + ")" + lname;
                        if (drop_card_texts.empty()) drop_card_texts = ltext;
                        else drop_card_texts += ", " + ltext;
                    }
                }
            }
        }

        // 单集合必掉（dropRate == 0 && len == 1）精简展示
        if (std::fabs(drop_rate) < 0.00001f && len == 1) {
            if (is_whitespace_only(drop_card_texts)) return {};
            return fmt_basic_entry(zh::kCardDrops, drop_card_texts, "yellow", indent);
        }

        std::string col_name = il2cpp_string_to_utf8(info.CollectionName);
        texts.push_back(fmt_basic_entry(fmt_percent(drop_rate, 2), col_name, "yellow", indent));
        if (!is_whitespace_only(drop_card_texts)) {
            texts.push_back(fmt_basic_entry(
                std::string("<size=55%>") + zh::kCardDrops + "</size>",
                "<size=55%>" + drop_card_texts + "</size>",
                "yellow", indent + 2));
        }

        texts.push_back(fmt_basic_entry(
            std::to_string(final_weight) + "/" + std::to_string(report.TotalValue),
            zh::kActionWeight, "yellow", indent + 2));

        if (info.BaseWeight != 0) {
            texts.push_back(fmt_tooltip_entry(static_cast<float>(info.BaseWeight), zh::kBase, indent + 4));
        }

        if (with_stat && info.StatWeightMods && info.StatWeightMods->items &&
            info.StatWeightMods->size > 0 && info.StatWeightMods->size <= 32) {
            const auto* smods = reinterpret_cast<const StatDropWeightModReport*>(
                reinterpret_cast<const uint8_t*>(info.StatWeightMods->items) + 0x20);
            for (int32_t k = 0; k < info.StatWeightMods->size; ++k) {
                if (smods[k].BonusWeight == 0 || !is_unity_alive(smods[k].Stat)) continue;
                std::string sn = read_localized_string(smods[k].Stat, off::GameStat_GameName);
                if (sn.empty()) sn = get_unity_object_name(smods[k].Stat);
                texts.push_back(fmt_tooltip_entry(static_cast<float>(smods[k].BonusWeight), sn, indent + 4));
            }
        }

        if (with_card && info.CardWeightMods && info.CardWeightMods->items &&
            info.CardWeightMods->size > 0 && info.CardWeightMods->size <= 32) {
            const auto* cmods = reinterpret_cast<const CardDropWeightModReport*>(
                reinterpret_cast<const uint8_t*>(info.CardWeightMods->items) + 0x20);
            for (int32_t k = 0; k < info.CardWeightMods->size; ++k) {
                if (approx_eq(cmods[k].BonusWeight, 0.0f)) continue;
                std::string cn = get_card_base_model_name(cmods[k].Card);
                if (cn.empty()) cn = zh::kUnknownCard;
                texts.push_back(fmt_tooltip_entry(cmods[k].BonusWeight, cn, indent + 4));
            }
        }

        if (with_durability && is_unity_alive(from_model)) {
            const auto& dw = info.DurabilitiesWeightMods;
            auto add_dw = [&](float w, size_t dur_off, const char* fallback) {
                if (std::fabs(w) < 0.0001f) return;
                void* ds = read_field<void*>(from_model, dur_off);
                texts.push_back(fmt_tooltip_entry(w, get_durability_stat_label(ds, fallback), indent + 4));
            };
            add_dw(dw.SpoilageWeight, off::CardData_SpoilageTime, zh::kSpoilage);
            add_dw(dw.UsageWeight, off::CardData_UsageDurability, zh::kUsage);
            add_dw(dw.FuelWeight, off::CardData_FuelCapacity, zh::kFuel);
            add_dw(dw.ProgressWeight, off::CardData_Progress, zh::kProgress);
            add_dw(dw.Special1Weight, off::CardData_SpecialDurability1, zh::kSpecial1);
            add_dw(dw.Special2Weight, off::CardData_SpecialDurability2, zh::kSpecial2);
            add_dw(dw.Special3Weight, off::CardData_SpecialDurability3, zh::kSpecial3);
            add_dw(dw.Special4Weight, off::CardData_SpecialDurability4, zh::kSpecial4);
        }

        if (info.StatMods && info.StatMods->max_length > 0 && info.StatMods->max_length <= 64) {
            const auto* sm_arr = reinterpret_cast<const StatModifier*>(
                reinterpret_cast<const uint8_t*>(info.StatMods) + 0x20);
            std::vector<std::string> sm_lines;
            for (uintptr_t k = 0; k < info.StatMods->max_length; ++k) {
                std::string s = fmt_stat_modifier(sm_arr[k], indent + 4);
                if (!s.empty()) sm_lines.push_back(s);
            }
            if (!sm_lines.empty()) {
                texts.push_back(fmt_basic_entry(zh::kStatModifier, "", "yellow", indent + 2));
                texts.push_back(join_lines(sm_lines));
            }
        }
    }

    return join_lines(texts);
}

std::string fmt_stat_modifier(const StatModifier& m, int indent) noexcept {
    if (!is_unity_alive(m.Stat)) return {};
    std::string sname = read_localized_string(m.Stat, off::GameStat_GameName);
    if (sname.empty()) sname = get_unity_object_name(m.Stat);
    std::vector<std::string> lines;
    if (vec2_mag_sq(m.ValueModifier) > 1e-6f) {
        lines.push_back(fmt_basic_entry(fmt_min_max(m.ValueModifier), sname, "yellow", indent));
    }
    if (vec2_mag_sq(m.RateModifier) > 1e-6f) {
        lines.push_back(fmt_basic_entry(
            fmt_min_max(m.RateModifier),
            sname + " " + zh::kRate,
            "yellow", indent));
    }
    return join_lines(lines);
}

std::string fmt_action_duration_modifiers(void* action_modifier, int indent) noexcept {
    if (!action_modifier) return {};
    int32_t dur_mod = read_field<int32_t>(action_modifier, off::ActionModifier_DurationModifier);
    if (dur_mod == 0) return {};
    auto* tags = read_field<Il2CppListHeader*>(action_modifier, off::ActionModifier_AppliesTo);
    if (!tags || !tags->items || tags->size <= 0 || tags->size > 64) return {};

    auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tags->items) + 0x20);
    std::vector<std::string> lines;
    for (int32_t i = 0; i < tags->size; ++i) {
        if (!is_unity_alive(arr[i])) continue;
        std::string tname = get_unity_object_name(arr[i]);
        if (!tname.empty()) {
            lines.push_back(fmt_basic_entry(tname, color_float(static_cast<float>(dur_mod)), "yellow", indent));
        }
    }
    return join_lines(lines);
}

std::string fmt_time_cost_modifiers(void* card_action, void* from_card, int indent) noexcept {
    if (!card_action) return {};
    void* gm = g_cached_game_manager.get();
    if (!is_unity_alive(gm)) return {};
    auto* mods = read_field<Il2CppListHeader*>(gm, off::GameManager_CurrentActionModifiers);
    if (!mods || !mods->items || mods->size <= 0 || mods->size > 128) return {};

    uint8_t not_in_base = read_field<uint8_t>(gm, off::GameManager_NotInBase);
    auto* arr = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(mods->items) + 0x20);
    using fn_applies = bool (*)(void*, void*, bool, void*, const void*);

    std::vector<std::string> lines;
    for (int32_t i = 0; i < mods->size; ++i) {
        void* cur = arr[i];
        if (!cur) continue;
        int32_t dur_mod = read_field<int32_t>(cur, off::ActionModifier_DurationModifier);
        if (dur_mod == 0) continue;
        if (fn_at<fn_applies>(rva::ActionModifier_AppliesToAction)(cur, card_action, not_in_base != 0, from_card, nullptr)) {
            std::string src = il2cpp_string_to_utf8(read_field<Il2CppString*>(cur, off::ActionModifier_Source));
            lines.push_back(fmt_basic_entry(color_float(static_cast<float>(dur_mod)), src, "yellow", indent + 2));
        }
    }
    return join_lines(lines);
}

std::string fmt_state_change(const CardStateChange& chg, void* from_card, int indent) noexcept {
    void* from_model = is_unity_alive(from_card)
        ? read_field<void*>(from_card, off::InGameCardBase_CardModel)
        : nullptr;

    std::vector<std::string> lines;
    if (chg.ModType == 1) { // CardModifications.DurabilityChanges
        auto add_dur = [&](Vector2 v, size_t dur_off, const char* fallback) {
            if (vec2_mag_sq(v) <= 1e-6f) return;
            void* ds = is_unity_alive(from_model) ? read_field<void*>(from_model, dur_off) : nullptr;
            lines.push_back(fmt_basic_entry(fmt_min_max(v), get_durability_stat_label(ds, fallback), "yellow", indent + 2));
        };
        add_dur(chg.SpoilageChange, off::CardData_SpoilageTime, zh::kSpoilage);
        add_dur(chg.UsageChange, off::CardData_UsageDurability, zh::kUsage);
        add_dur(chg.FuelChange, off::CardData_FuelCapacity, zh::kFuel);
        add_dur(chg.ChargesChange, off::CardData_Progress, zh::kProgress);
        if (vec2_mag_sq(chg.LiquidQuantityChange) > 1e-6f) {
            lines.push_back(fmt_basic_entry(fmt_min_max(chg.LiquidQuantityChange), zh::kLiquidQuantityChange, "yellow", indent + 2));
        }
        add_dur(chg.Special1Change, off::CardData_SpecialDurability1, zh::kSpecial1);
        add_dur(chg.Special2Change, off::CardData_SpecialDurability2, zh::kSpecial2);
        add_dur(chg.Special3Change, off::CardData_SpecialDurability3, zh::kSpecial3);
        add_dur(chg.Special4Change, off::CardData_SpecialDurability4, zh::kSpecial4);
    } else if (chg.ModType == 2 && is_unity_alive(chg.TransformInto)) { // Transform
        std::string target = get_card_model_name(chg.TransformInto);
        if (!target.empty()) {
            lines.push_back(fmt_basic_entry(zh::kTransformInto, target, "yellow", indent + 2));
        }
    } else if (chg.ModType == 3) { // Destroy
        std::string fname = get_card_model_name(from_model);
        lines.push_back(fmt_basic_entry(zh::kDestroy, fname, "red", indent + 2));
    }

    if (is_unity_alive(from_card) && chg.ModifyLiquid) {
        void* liq = read_field<void*>(from_card, off::InGameCardBase_ContainedLiquid);
        if (is_unity_alive(liq)) {
            lines.push_back(fmt_basic_entry(zh::kModifyLiquid, "", "yellow", indent + 2));
            std::string lname = get_card_base_model_name(liq);
            if (lname.empty()) lname = zh::kLiquid;
            lines.push_back(fmt_basic_entry(fmt_min_max(chg.LiquidQuantityChange), lname, "yellow", indent + 4));
        }
    }
    return join_lines(lines);
}

std::string fmt_card_action(void* card_action, void* from_card, int indent) noexcept {
    if (!card_action) return {};
    std::vector<std::string> texts;

    // 1. 动作耗时来源拆解（UnmodifiedDaytimeCost != TotalDaytimeCost）
    using fn_i0 = int32_t (*)(void*, const void*);
    int32_t unmod_cost = fn_at<fn_i0>(rva::CardAction_get_UnmodifiedDaytimeCost)(card_action, nullptr);
    int32_t total_cost = read_field<int32_t>(card_action, off::CardAction_TotalDaytimeCost);
    if (unmod_cost != total_cost) {
        std::string time_mod = fmt_time_cost_modifiers(card_action, from_card, indent);
        if (!is_whitespace_only(time_mod)) {
            texts.push_back(fmt_basic_entry(zh::kTimeCostModifiers, "", "yellow", indent));
            texts.push_back(time_mod);
        }
    }

    // 2. 状态修正（优先 AllStatModifiers，回退 StatModifications）
    std::vector<std::string> sm_lines;
    auto* all_mods = read_field<Il2CppListHeader*>(card_action, off::CardAction_AllStatModifiers);
    auto* raw_mods = read_field<Il2CppArrayHeader*>(card_action, off::CardAction_StatModifications);
    if (all_mods && all_mods->items && all_mods->size > 0 && all_mods->size <= 64) {
        const auto* arr = reinterpret_cast<const StatModifier*>(
            reinterpret_cast<const uint8_t*>(all_mods->items) + 0x20);
        for (int32_t i = 0; i < all_mods->size; ++i) {
            std::string s = fmt_stat_modifier(arr[i], indent + 2);
            if (!s.empty()) sm_lines.push_back(s);
        }
    } else if (raw_mods && raw_mods->max_length > 0 && raw_mods->max_length <= 64) {
        const auto* arr = reinterpret_cast<const StatModifier*>(
            reinterpret_cast<const uint8_t*>(raw_mods) + 0x20);
        for (uintptr_t i = 0; i < raw_mods->max_length; ++i) {
            std::string s = fmt_stat_modifier(arr[i], indent + 2);
            if (!s.empty()) sm_lines.push_back(s);
        }
    }
    if (!sm_lines.empty()) {
        texts.push_back(fmt_basic_entry(zh::kStatModifier, "", "yellow", indent));
        texts.push_back(join_lines(sm_lines));
    }

    // 3. 接收方卡牌状态变更
    CardStateChange recv = read_field<CardStateChange>(card_action, off::CardAction_ReceivingCardChanges);
    std::string chg_str = fmt_state_change(recv, from_card, indent);
    if (!is_whitespace_only(chg_str)) {
        texts.push_back(fmt_basic_entry(zh::kCardStateChange, "", "yellow", indent));
        texts.push_back(chg_str);
    }

    return join_lines(texts);
}

std::string fmt_card_on_card_action(
    void* coc_action,
    void* receiving_card,
    void* given_card,
    int indent
) noexcept {
    if (!coc_action) return {};
    std::vector<std::string> texts;

    std::string base_act = fmt_card_action(coc_action, receiving_card, indent);
    if (!is_whitespace_only(base_act)) texts.push_back(base_act);

    // 发起方卡牌状态变更
    CardStateChange given_chg = read_field<CardStateChange>(coc_action, off::CardOnCardAction_GivenCardChanges);
    std::string given_str = fmt_state_change(given_chg, given_card, indent);
    if (!is_whitespace_only(given_str)) {
        texts.push_back(fmt_basic_entry(zh::kGivenCardStateChange, "", "yellow", indent));
        texts.push_back(given_str);
    }

    // 发起方容器生成液体掉落
    LiquidDrop liq_drop = read_field<LiquidDrop>(coc_action, off::CardOnCardAction_CreatedLiquidInGivenCard);
    if (is_unity_alive(liq_drop.LiquidCard)) {
        int32_t ltype = read_field<int32_t>(liq_drop.LiquidCard, off::CardData_CardType);
        std::string lname = get_card_model_name(liq_drop.LiquidCard);
        std::string ltext = fmt_min_max(liq_drop.Quantity) + " (" + zh::card_type_name(ltype) + ")" + lname;
        texts.push_back(fmt_basic_entry(
            std::string("<size=55%>") + zh::kLiquidDrops + "</size>",
            "<size=55%>" + ltext + "</size>",
            "yellow", indent));
    }

    return join_lines(texts);
}

std::string strip_sentinel_suffix(const std::string& text, const char* sentinel) noexcept {
    if (!sentinel || sentinel[0] == '\0') return text;
    auto pos = text.find(sentinel);
    if (pos == std::string::npos) return text;
    return text.substr(0, pos);
}

} // namespace csti
