#include "format_utils.h"
#include "il2cpp_api.h"
#include "locale_zh.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace csti {

std::string to_lower_ascii(const std::string& s) noexcept {
    std::string out = s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

std::string fmt_float(float v, bool show_plus, int max_dec) noexcept {
    if (!std::isfinite(v)) return "0";
    if (std::fabs(v) < 0.0005f) v = 0.0f;
    char buf[64];
    if (max_dec <= 0) {
        std::snprintf(buf, sizeof(buf), show_plus ? "%+.0f" : "%.0f", v);
        return buf;
    }
    std::snprintf(buf, sizeof(buf), max_dec == 1 ? (show_plus ? "%+.1f" : "%.1f")
                                                 : (show_plus ? "%+.2f" : "%.2f"), v);
    std::string s(buf);
    if (s.find('.') != std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    if (s == "-0" || s == "+0") s = "0";
    return s;
}

std::string fmt_percent(float ratio_0_to_1, int dec) noexcept {
    return fmt_float(ratio_0_to_1 * 100.0f, false, dec) + "%";
}

std::string color_float(float v, bool show_plus, bool invert_color) noexcept {
    std::string num = fmt_float(v, show_plus, 2);
    if (std::fabs(v) < 0.0005f) return num;
    bool positive = invert_color ? (v < 0.0f) : (v > 0.0f);
    return std::string(positive ? "<color=#7CFF7C>" : "<color=#FF7C7C>") + num + "</color>";
}

std::string color_range(Vector2 rng, bool show_plus, bool invert_color) noexcept {
    if (std::fabs(rng.x - rng.y) < 0.001f) {
        return color_float(rng.x, show_plus, invert_color);
    }
    float mid = (rng.x + rng.y) * 0.5f;
    bool positive = invert_color ? (mid < 0.0f) : (mid > 0.0f);
    const char* col = (std::fabs(mid) < 0.0005f) ? "#FFFFFF" : (positive ? "#7CFF7C" : "#FF7C7C");
    return std::string("<color=") + col + ">" + fmt_float(rng.x, show_plus, 2) + "~" +
           fmt_float(rng.y, show_plus, 2) + "</color>";
}

std::string color_range_int(Vector2Int rng) noexcept {
    if (rng.x == rng.y) return std::to_string(rng.x);
    return std::to_string(rng.x) + "~" + std::to_string(rng.y);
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

std::string fmt_entry(const std::string& label, const std::string& value, int indent) noexcept {
    std::string pre(static_cast<size_t>(std::max(0, indent)), ' ');
    if (label.empty()) return pre + value;
    if (value.empty()) return pre + label;
    return pre + label + ": " + value;
}

std::string fmt_card_state_change(const CardStateChange& chg, int indent) noexcept {
    std::string out;
    auto add_line = [&](const std::string& line) {
        if (line.empty()) return;
        if (!out.empty()) out += "\n";
        out += line;
    };

    if (chg.ModType == 2 && is_unity_alive(chg.TransformInto)) {
        std::string target = read_localized_string(chg.TransformInto, off::CardData_CardName);
        if (!target.empty()) {
            add_line(fmt_entry(zh::kTransformInto, "<color=#FFD966>" + target + "</color>", indent));
        }
    } else if (chg.ModType == 3) {
        add_line(fmt_entry("", std::string("<color=#FF7C7C>") + zh::kDestroy + "</color>", indent));
    }

    auto check_rng = [&](const char* name, Vector2 v) {
        if (std::fabs(v.x) > 0.001f || std::fabs(v.y) > 0.001f) {
            add_line(fmt_entry(name, color_range(v, true), indent));
        }
    };

    if (chg.ModifyDurability || chg.ModType == 1) {
        check_rng(zh::kSpoilage, chg.SpoilageChange);
        check_rng(zh::kUsage, chg.UsageChange);
        check_rng(zh::kFuel, chg.FuelChange);
        check_rng(zh::kProgress, chg.ChargesChange);
        check_rng(zh::kSpecial1, chg.Special1Change);
        check_rng(zh::kSpecial2, chg.Special2Change);
        check_rng(zh::kSpecial3, chg.Special3Change);
        check_rng(zh::kSpecial4, chg.Special4Change);
    }
    if (chg.ModifyLiquid) {
        check_rng(zh::kLiquidQuantityChange, chg.LiquidQuantityChange);
    }
    return out;
}

std::string fmt_card_action(void* card_action, int indent) noexcept {
    if (!card_action) return {};
    std::string out;
    auto add_line = [&](const std::string& line) {
        if (line.empty()) return;
        if (!out.empty()) out += "\n";
        out += line;
    };

    // 状态修正
    auto* mods = read_field<Il2CppArrayHeader*>(card_action, off::CardAction_StatModifications);
    if (mods && mods->max_length > 0 && mods->max_length <= 64) {
        const auto* arr = reinterpret_cast<const StatModifier*>(
            reinterpret_cast<const uint8_t*>(mods) + 0x20);
        for (uintptr_t i = 0; i < mods->max_length; ++i) {
            const auto& m = arr[i];
            if (!is_unity_alive(m.Stat)) continue;
            bool has_val = (std::fabs(m.ValueModifier.x) > 0.001f || std::fabs(m.ValueModifier.y) > 0.001f);
            bool has_rate = (std::fabs(m.RateModifier.x) > 0.001f || std::fabs(m.RateModifier.y) > 0.001f);
            if (!has_val && !has_rate) continue;
            std::string sname = read_localized_string(m.Stat, off::GameStat_GameName);
            if (sname.empty()) sname = get_unity_object_name(m.Stat);
            std::string desc;
            if (has_val) desc += color_range(m.ValueModifier, true);
            if (has_rate) {
                if (!desc.empty()) desc += " ";
                desc += std::string(zh::kRate) + color_range(m.RateModifier, true);
            }
            add_line(fmt_entry(sname, desc, indent));
        }
    }

    // 接收卡牌状态变更
    CardStateChange recv = read_field<CardStateChange>(card_action, off::CardAction_ReceivingCardChanges);
    std::string chg_str = fmt_card_state_change(recv, indent);
    if (!chg_str.empty()) {
        add_line(chg_str);
    }

    return out;
}

} // namespace csti
