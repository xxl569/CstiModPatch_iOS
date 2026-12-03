// 富文本格式化、掉落表拆解、动作/状态变更与时间转换工具（1:1 对齐 PC CstiDetailedCardProgress）
#pragma once
#include "il2cpp_types.h"
#include <string>
#include <vector>

namespace csti {

// 字符串与基础数值格式化
std::string to_lower_ascii(const std::string& s) noexcept;
bool is_whitespace_only(const std::string& s) noexcept;
std::string join_lines(const std::vector<std::string>& lines, const char* delim = "\n") noexcept;

// 紧凑浮点格式化（去多余尾零，保留最多 max_dec 位小数）
std::string fmt_float(float v, bool show_plus = false, int max_dec = 2) noexcept;
std::string fmt_float_g3(float v) noexcept;
std::string fmt_percent(float ratio_0_to_1, int dec = 2) noexcept;

// PC 原版配色与富文本组件（<indent=X.XXem> / <color="yellow|green|red">）
const char* color_tag_from_float(float num) noexcept;
std::string color_float(float num, bool as_percent = false, bool reverse_color = false) noexcept;
std::string fmt_min_max(Vector2 mm) noexcept;
std::string fmt_min_max_int(Vector2Int mm) noexcept;
std::string fmt_indent_open(int indent) noexcept;

std::string fmt_basic_entry(
    const std::string& s1,
    const std::string& s2,
    const char* s1_color = "yellow",
    int indent = 0
) noexcept;
std::string fmt_tooltip_entry(float value, const std::string& name, int indent = 0) noexcept;
std::string fmt_rate_entry(float value, const std::string& name) noexcept;
std::string fmt_weight(float weight) noexcept;
std::string fmt_progress(float current, float max, const std::string& name, int indent = 0) noexcept;

// 常见英文耐久属性名汉化兜底
std::string translate_durability_label(const std::string& raw, const char* fallback_zh) noexcept;
std::string get_durability_stat_label(void* dur_stat, const char* fallback_zh) noexcept;

// 时间刻度格式化（1 刻 = 15 分钟，4 刻 = 1 小时，96 刻 = 1 天）
std::string fmt_timespan_from_ticks(float ticks) noexcept;
std::string fmt_ticks(float ticks) noexcept;

// 速率与触顶/触底预告（含 OnFull / OnZero 完整掉落表 + UniqueOnBoard RAII 守卫 + 动作详情）
std::string fmt_rate(
    float value,
    float current,
    float max,
    float min = 0.0f,
    void* current_card = nullptr,
    void* dur_stat = nullptr
) noexcept;
std::string fmt_progress_and_rate(
    float current,
    float max,
    const std::string& name,
    float rate,
    void* current_card = nullptr,
    void* dur_stat = nullptr,
    int indent = 0
) noexcept;

// 武器属性格式化
std::string fmt_weapon_stats(Vector2 clash, Vector2 damage, float reach, int indent = 0) noexcept;

// 掉落集合概率/权重拆解（1:1 对齐 PC Action.FormatCardDropList）
std::string fmt_card_drop_list(
    const CollectionDropReport& report,
    void* from_card,
    bool with_stat = true,
    bool with_card = true,
    bool with_durability = true,
    void* action = nullptr,
    int indent = 0
) noexcept;

// 动作、状态修正、耗时修正、卡牌状态变更与双卡交互动作格式化
std::string fmt_stat_modifier(const StatModifier& m, int indent = 0) noexcept;
std::string fmt_action_duration_modifiers(void* action_modifier, int indent = 0) noexcept;
std::string fmt_time_cost_modifiers(void* card_action, void* from_card, int indent = 0) noexcept;
std::string fmt_state_change(const CardStateChange& chg, void* from_card, int indent = 0) noexcept;
std::string fmt_card_action(void* card_action, void* from_card, int indent = 0) noexcept;
std::string fmt_card_on_card_action(
    void* coc_action,
    void* receiving_card,
    void* given_card,
    int indent = 0
) noexcept;

// 动作 Tooltip 防叠写固定哨兵标记与剥离辅助
constexpr const char* kActionInjectSentinel = "\n<size=1%></size>";
std::string strip_sentinel_suffix(const std::string& text, const char* sentinel) noexcept;

} // namespace csti
