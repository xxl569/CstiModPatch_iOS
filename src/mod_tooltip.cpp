// 扩展 B-2：TooltipMod（TMP 分页限高 + 师父红线双触发防误触触屏翻页）
// 1. 第二指轻触：按下到抬起 < 250ms 且位移 < 15pt 才翻页；
// 2. 面板轻点：仅非拖牌态、短按抬起且落点在 TooltipRect 内翻页（点外部保持原生关闭）；
// 3. 全局 150ms 翻页冷却，防止 Unity Touch 与 EventSystem 双重响应连跳。
#include "il2cpp_api.h"
#include <cmath>
#include <string>

namespace csti {

using fn_tooltip_void = void (*)(void*, const void*);
fn_tooltip_void g_orig_tooltip_awake = nullptr;
fn_tooltip_void g_orig_tooltip_lateupdate = nullptr;

namespace {

struct TouchTrack {
    bool active = false;
    int32_t finger_id = -1;
    float start_time = 0.0f;
    Vector2 start_pos{0.0f, 0.0f};
};

TouchTrack g_second_finger{};
TouchTrack g_panel_tap{};
float g_last_flip_time = -10.0f;
int32_t g_last_badge_page = -1;
int32_t g_last_badge_total = -1;
const void* g_last_title_str_ptr = nullptr;

// 缓存 System.Type*（仅初始化一次，Type 为永恒全局对象无需切场景清空）
void* s_type_fitter = nullptr;
void* s_type_vlg = nullptr;
void* s_type_rect = nullptr;

void ensure_ui_types() noexcept {
    if (!s_type_fitter) s_type_fitter = get_system_type("UnityEngine.UI.dll", "UnityEngine.UI", "ContentSizeFitter");
    if (!s_type_vlg)    s_type_vlg    = get_system_type("UnityEngine.UI.dll", "UnityEngine.UI", "VerticalLayoutGroup");
    if (!s_type_rect)   s_type_rect   = get_system_type("UnityEngine.CoreModule.dll", "UnityEngine", "RectTransform");
}

inline float dist_sq(Vector2 a, Vector2 b) noexcept {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

void flip_tooltip_page(void* content_tmp, int32_t total_pages, float now) noexcept {
    if (!is_unity_alive(content_tmp) || total_pages <= 1) return;
    if ((now - g_last_flip_time) < 0.15f) return; // 150ms 冷却防连跳

    using fn_get_page = int32_t (*)(void*, const void*);
    using fn_set_page = void (*)(void*, int32_t, const void*);
    int32_t cur = fn_at<fn_get_page>(rva::TMP_Text_get_pageToDisplay)(content_tmp, nullptr);
    int32_t next = (cur < total_pages) ? (cur + 1) : 1;
    fn_at<fn_set_page>(rva::TMP_Text_set_pageToDisplay)(content_tmp, next, nullptr);
    g_last_flip_time = now;
}

} // namespace

void reset_tooltip_page() noexcept {
    void* tt = g_cached_tooltip.get();
    if (!is_unity_alive(tt)) return;
    void* content = read_field<void*>(tt, off::Tooltip_TooltipContent);
    if (!is_unity_alive(content)) return;
    using fn_set_page = void (*)(void*, int32_t, const void*);
    fn_at<fn_set_page>(rva::TMP_Text_set_pageToDisplay)(content, 1, nullptr);
}

void reset_tooltip_mod_cache() noexcept {
    g_second_finger = TouchTrack{};
    g_panel_tap = TouchTrack{};
    g_last_flip_time = -10.0f;
    g_last_badge_page = -1;
    g_last_badge_total = -1;
    g_last_title_str_ptr = nullptr;
}

void hook_tooltip_awake(void* self, const void* method) noexcept {
    if (g_orig_tooltip_awake) {
        g_orig_tooltip_awake(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        // 仅绑定手机端存活实例 (IsForPhones == 1)，绝不触碰即将被原版销毁的 PC 实例
        uint8_t is_phone = read_field<uint8_t>(self, off::Tooltip_IsForPhones);
        if (!is_phone) return;

        ensure_ui_types();
        g_cached_tooltip.set(self);

        void* fitter = get_component_in_parent_by_type(self, s_type_fitter);
        if (is_unity_alive(fitter)) {
            g_cached_fitter.set(fitter);
            using fn_set_fit = void (*)(void*, int32_t, const void*);
            fn_at<fn_set_fit>(rva::ContentSizeFitter_set_verticalFit)(fitter, off::kFitMode_Unconstrained, nullptr);
        }

        void* content = read_field<void*>(self, off::Tooltip_TooltipContent);
        if (is_unity_alive(content)) {
            // 清空预制体残留的 "dsfse" 默认占位文字
            using fn_set_text = void (*)(void*, Il2CppString*, const void*);
            fn_at<fn_set_text>(rva::TMP_Text_set_text)(content, new_il2cpp_string(""), nullptr);

            using fn_set_ov = void (*)(void*, int32_t, const void*);
            fn_at<fn_set_ov>(rva::TMP_Text_set_overflowMode)(content, off::kTextOverflowModes_Page, nullptr);
        }
    } catch (...) {}
}

void hook_tooltip_lateupdate(void* self, const void* method) noexcept {
    if (g_orig_tooltip_lateupdate) {
        g_orig_tooltip_lateupdate(self, method);
    }
    try {
        if (!is_unity_alive(self)) return;
        if (!read_field<uint8_t>(self, off::Tooltip_IsForPhones)) return;
        int32_t tt_count = read_field<int32_t>(self, off::Tooltip_TooltipCount);
        if (tt_count <= 0) {
            g_second_finger.active = false;
            g_panel_tap.active = false;
            return;
        }

        ensure_ui_types();
        if (!g_cached_tooltip.valid()) {
            g_cached_tooltip.set(self);
        }

        void* fitter = g_cached_fitter.get();
        if (!is_unity_alive(fitter)) {
            fitter = get_component_in_parent_by_type(self, s_type_fitter);
            if (is_unity_alive(fitter)) {
                g_cached_fitter.set(fitter);
                using fn_set_fit = void (*)(void*, int32_t, const void*);
                fn_at<fn_set_fit>(rva::ContentSizeFitter_set_verticalFit)(fitter, off::kFitMode_Unconstrained, nullptr);
            }
        }

        // 1. 自适应高度：内容未超屏时交由 ContentSizeFitter(PreferredSize=2) 完整撑开防吞字；
        //    仅当超过 90% 屏高时切换 Unconstrained(0) 限高并触发 Page 分页
        void* screen_rect = read_field<void*>(self, off::Tooltip_ScreenRect);
        void* vlg = get_component_by_type(self, s_type_vlg);
        void* rect_tr = read_field<void*>(self, off::Tooltip_TooltipRect);
        if (!is_unity_alive(rect_tr)) {
            rect_tr = get_component_by_type(self, s_type_rect);
        }
        if (is_unity_alive(screen_rect) && is_unity_alive(vlg) && is_unity_alive(rect_tr)) {
            using fn_get_rect = void (*)(void*, Rect*, const void*);
            using fn_get_pref = float (*)(void*, const void*);
            using fn_get_sd = void (*)(void*, Vector2*, const void*);
            using fn_set_sd = void (*)(void*, Vector2*, const void*);
            using fn_set_fit = void (*)(void*, int32_t, const void*);

            Rect sr{};
            fn_at<fn_get_rect>(rva::RectTransform_get_rect_Injected)(screen_rect, &sr, nullptr);
            float pref_h = fn_at<fn_get_pref>(rva::LayoutGroup_get_preferredHeight)(vlg, nullptr);
            float max_h = sr.m_Height * 0.92f;
            if (pref_h > max_h && max_h > 64.0f) {
                if (is_unity_alive(fitter)) {
                    fn_at<fn_set_fit>(rva::ContentSizeFitter_set_verticalFit)(fitter, off::kFitMode_Unconstrained, nullptr);
                }
                Vector2 sd{};
                fn_at<fn_get_sd>(rva::RectTransform_get_sizeDelta_Injected)(rect_tr, &sd, nullptr);
                if (std::fabs(sd.y - max_h) > 0.5f) {
                    sd.y = max_h;
                    fn_at<fn_set_sd>(rva::RectTransform_set_sizeDelta_Injected)(rect_tr, &sd, nullptr);
                }
            } else if (is_unity_alive(fitter)) {
                fn_at<fn_set_fit>(rva::ContentSizeFitter_set_verticalFit)(fitter, 2 /* PreferredSize */, nullptr);
            }
        }

        // 2. 锁定 Title 最小高度防被压缩
        void* title = read_field<void*>(self, off::Tooltip_TooltipTitle);
        if (is_unity_alive(title)) {
            using fn_pref = float (*)(void*, const void*);
            float th = fn_at<fn_pref>(rva::TMP_Text_get_preferredHeight)(title, nullptr);
            write_value_field<float>(title, off::TMP_Text_m_minHeight, th);
        }

        // 3. 多页触屏双触发防误触翻页
        void* content = read_field<void*>(self, off::Tooltip_TooltipContent);
        if (!is_unity_alive(content)) return;

        using fn_get_ti = void* (*)(void*, const void*);
        void* text_info = fn_at<fn_get_ti>(rva::TMP_Text_get_textInfo)(content, nullptr);
        if (!text_info) return;
        int32_t total_pages = read_field<int32_t>(text_info, off::TMP_TextInfo_pageCount);
        if (total_pages <= 1) {
            g_second_finger.active = false;
            g_panel_tap.active = false;
            g_last_badge_page = -1;
            g_last_badge_total = -1;
            return;
        }

        // 多页时在标题末尾显示 [当前页/总页]（原生指针与页码脏比对，零每帧分配）
        if (is_unity_alive(title)) {
            using fn_get_page = int32_t (*)(void*, const void*);
            int32_t cur_page = fn_at<fn_get_page>(rva::TMP_Text_get_pageToDisplay)(content, nullptr);
            auto* cur_title_ptr = read_field<Il2CppString*>(title, off::TMP_Text_m_text);
            if (cur_page != g_last_badge_page || total_pages != g_last_badge_total || cur_title_ptr != g_last_title_str_ptr) {
                std::string tstr = il2cpp_string_to_utf8(cur_title_ptr);
                // 剥离旧页码后缀 " [x/y]" 防重复叠加
                auto pos = tstr.rfind(" [");
                if (pos != std::string::npos && !tstr.empty() && tstr.back() == ']') {
                    tstr.resize(pos);
                }
                tstr += " [" + std::to_string(cur_page) + "/" + std::to_string(total_pages) + "]";
                Il2CppString* new_ts = new_il2cpp_string(tstr);
                if (new_ts) {
                    using fn_set_text = void (*)(void*, Il2CppString*, const void*);
                    fn_at<fn_set_text>(rva::TMP_Text_set_text)(title, new_ts, nullptr);
                    g_last_title_str_ptr = read_field<Il2CppString*>(title, off::TMP_Text_m_text);
                    g_last_badge_page = cur_page;
                    g_last_badge_total = total_pages;
                }
            }
        }

        using fn_touch_count = int32_t (*)(const void*);
        using fn_get_touch = UnityTouch (*)(int32_t, const void*);
        using fn_unscaled_time = float (*)(const void*);
        using fn_dragged = void* (*)(const void*);
        using fn_rect_contains = bool (*)(void*, Vector2, void*, const void*);

        int32_t tc = fn_at<fn_touch_count>(rva::Input_get_touchCount)(nullptr);
        if (tc <= 0) return;

        float now = fn_at<fn_unscaled_time>(rva::Time_get_unscaledTime)(nullptr);
        // iPhone 8P/SE3 @2x~@3x 屏幕下 15pt 约合 35px，保守取 40px 半径 (1600 px^2)
        constexpr float kMaxMoveSq = 40.0f * 40.0f;
        constexpr float kMaxTapSec = 0.25f;

        // 触发方式 1：双指第二指轻触（长按卡牌期间另一根手指轻点屏幕任意处翻页）
        if (tc >= 2) {
            for (int32_t i = 1; i < tc; ++i) {
                UnityTouch t = fn_at<fn_get_touch>(rva::Input_GetTouch)(i, nullptr);
                if (t.m_Phase == 0) { // Began
                    g_second_finger.active = true;
                    g_second_finger.finger_id = t.m_FingerId;
                    g_second_finger.start_time = now;
                    g_second_finger.start_pos = t.m_Position;
                } else if (g_second_finger.active && t.m_FingerId == g_second_finger.finger_id) {
                    if (t.m_Phase == 3) { // Ended
                        if ((now - g_second_finger.start_time) < kMaxTapSec &&
                            dist_sq(t.m_Position, g_second_finger.start_pos) < kMaxMoveSq) {
                            flip_tooltip_page(content, total_pages, now);
                        }
                        g_second_finger.active = false;
                    } else if (t.m_Phase == 4) { // Canceled
                        g_second_finger.active = false;
                    }
                }
            }
        } else if (tc == 1) {
            // 触发方式 2：非拖牌态单指轻点 Tooltip 面板区域翻页（点面板外放行原生关闭）
            void* dragged = fn_at<fn_dragged>(rva::GameManager_get_DraggedCard)(nullptr);
            if (!is_unity_alive(dragged) && is_unity_alive(rect_tr)) {
                UnityTouch t = fn_at<fn_get_touch>(rva::Input_GetTouch)(0, nullptr);
                void* cam = read_field<void*>(self, off::Tooltip_MainCam);
                if (t.m_Phase == 0) { // Began
                    bool inside = fn_at<fn_rect_contains>(rva::RectTransformUtility_RectContains)(
                        rect_tr, t.m_Position, is_unity_alive(cam) ? cam : nullptr, nullptr);
                    if (inside) {
                        g_panel_tap.active = true;
                        g_panel_tap.finger_id = t.m_FingerId;
                        g_panel_tap.start_time = now;
                        g_panel_tap.start_pos = t.m_Position;
                    } else {
                        g_panel_tap.active = false;
                    }
                } else if (g_panel_tap.active && t.m_FingerId == g_panel_tap.finger_id) {
                    if (t.m_Phase == 3) { // Ended
                        bool inside = fn_at<fn_rect_contains>(rva::RectTransformUtility_RectContains)(
                            rect_tr, t.m_Position, is_unity_alive(cam) ? cam : nullptr, nullptr);
                        if (inside &&
                            (now - g_panel_tap.start_time) < kMaxTapSec &&
                            dist_sq(t.m_Position, g_panel_tap.start_pos) < kMaxMoveSq) {
                            flip_tooltip_page(content, total_pages, now);
                        }
                        g_panel_tap.active = false;
                    } else if (t.m_Phase == 4) {
                        g_panel_tap.active = false;
                    }
                }
            } else {
                g_panel_tap.active = false;
            }
        }
    } catch (...) {}
}

} // namespace csti
