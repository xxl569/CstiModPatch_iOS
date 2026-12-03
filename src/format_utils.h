// 富文本格式化与数值/时间/卡牌状态变更工具函数
#pragma once
#include "il2cpp_types.h"
#include <string>

namespace csti {

// 紧凑浮点格式化（去多余尾零，保留最多 2 位小数）
std::string fmt_float(float v, bool show_plus = false, int max_dec = 2) noexcept;
std::string fmt_percent(float ratio_0_to_1, int dec = 1) noexcept;

// 颜色富文本：正绿负红（或反转）
std::string color_float(float v, bool show_plus = true, bool invert_color = false) noexcept;
std::string color_range(Vector2 rng, bool show_plus = true, bool invert_color = false) noexcept;
std::string color_range_int(Vector2Int rng) noexcept;

// 游标时间刻度转换（1 天 = 96 刻，1 小时 = 4 刻，1 刻 = 15 分钟）
std::string fmt_ticks(float ticks) noexcept;

// 基础条目与带缩进条目
std::string fmt_entry(const std::string& label, const std::string& value, int indent = 0) noexcept;

// 格式化 CardAction 摘要（状态修正 + 卡牌变更）
std::string fmt_card_action(void* card_action, int indent = 0) noexcept;
std::string fmt_card_state_change(const CardStateChange& chg, int indent = 0) noexcept;

// 字符串转小写 ASCII 辅助
std::string to_lower_ascii(const std::string& s) noexcept;

} // namespace csti
