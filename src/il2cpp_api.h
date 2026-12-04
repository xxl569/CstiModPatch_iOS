// IL2CPP 运行时桥接封装：
// 严格遵循师父红线：dlsym 动态解析、强制写屏障、GCHandle 跨帧保活、Unity 假空校验、RAII 守卫
#pragma once
#include "il2cpp_types.h"
#include <cstdint>
#include <string>

namespace csti {

// 全局运行时基址（UnityFramework 的 ASLR slide）
extern uintptr_t g_uf_slide;

#ifdef CSTI_MOCK_TEST
void* mock_resolve_rva(uint32_t rva_addr) noexcept;
template <typename Fn>
inline Fn fn_at(uint32_t rva_addr) noexcept {
    return reinterpret_cast<Fn>(mock_resolve_rva(rva_addr));
}
#else
template <typename Fn>
inline Fn fn_at(uint32_t rva_addr) noexcept {
    return reinterpret_cast<Fn>(g_uf_slide + static_cast<uintptr_t>(rva_addr));
}
#endif

template <typename T>
inline T read_field(const void* obj, size_t offset) noexcept {
    if (!obj) return T{};
    return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(obj) + offset);
}

template <typename T>
inline void write_value_field(void* obj, size_t offset, const T& val) noexcept {
    if (!obj) return;
    *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(obj) + offset) = val;
}

// 初始化 il2cpp_* 函数指针（3 级解析：dlopen(uf_path, RTLD_NOLOAD)+dlsym -> RTLD_DEFAULT -> slide+RVA 兜底）
bool init_il2cpp_api(const char* uf_image_path = nullptr) noexcept;

// UnityEngine.Object 假空校验：读写任意 Unity 对象前强制调用
inline bool is_unity_alive(const void* obj) noexcept {
    if (!obj) return false;
    return read_field<void*>(obj, off::UnityObject_m_CachedPtr) != nullptr;
}

// 强制写屏障：向任何托管对象写入引用字段一律走此接口
void set_managed_field(void* obj, size_t offset, void* value) noexcept;

// 创建托管对象 / 托管字符串
void* new_managed_object(void* klass) noexcept;
Il2CppString* new_il2cpp_string(const std::string& utf8) noexcept;
std::string il2cpp_string_to_utf8(const Il2CppString* str) noexcept;

// 读取 LocalizedString（优先 LocalizedText -> LocalizationManager.GetText -> DefaultText）
std::string read_localized_string(const void* obj, size_t offset) noexcept;
std::string read_localized_string_ptr(const LocalizedString* ls) noexcept;

// 通过程序集名+命名空间+类名查找 Il2CppClass* 与 System.Type*
void* find_class(const char* assembly_name, const char* ns, const char* name) noexcept;
void* get_system_type(const char* assembly_name, const char* ns, const char* name) noexcept;
bool is_instance_of(void* obj, void* target_klass) noexcept;

// GCHandle 跨帧保活 RAII 封装（严格配对释放，切场景统一 reset）
class ManagedHandle {
public:
    ManagedHandle() noexcept = default;
    ~ManagedHandle() noexcept { reset(); }
    ManagedHandle(const ManagedHandle&) = delete;
    ManagedHandle& operator=(const ManagedHandle&) = delete;

    void set(void* obj) noexcept;
    void* get() const noexcept;
    void reset() noexcept;
    bool valid() const noexcept { return handle_ != 0; }

private:
    uint32_t handle_ = 0;
};

// 天气/唯一卡查掉落前临时清零 CardData.UniqueOnBoard 的 RAII 守卫（师父红线 3）
class UniqueOnBoardGuard {
public:
    explicit UniqueOnBoardGuard(void* card_model) noexcept : model_(card_model) {
        if (is_unity_alive(model_) &&
            read_field<int32_t>(model_, off::CardData_CardType) == off::kCardTypes_Weather) {
            saved_ = read_field<uint8_t>(model_, off::CardData_UniqueOnBoard);
            active_ = true;
            write_value_field<uint8_t>(model_, off::CardData_UniqueOnBoard, 0);
        }
    }
    ~UniqueOnBoardGuard() noexcept {
        if (active_ && is_unity_alive(model_)) {
            write_value_field<uint8_t>(model_, off::CardData_UniqueOnBoard, saved_);
        }
    }
    UniqueOnBoardGuard(const UniqueOnBoardGuard&) = delete;
    UniqueOnBoardGuard& operator=(const UniqueOnBoardGuard&) = delete;

private:
    void* model_ = nullptr;
    uint8_t saved_ = 0;
    bool active_ = false;
};

// Unity 辅助调用包装
void* get_component_by_type(void* component, void* sys_type) noexcept;
void* get_component_in_parent_by_type(void* component, void* sys_type) noexcept;
std::string get_unity_object_name(void* unity_obj) noexcept;

// 全局缓存状态（切场景时通过 GameManager.Awake 统一清空）
extern ManagedHandle g_cached_game_manager;
extern ManagedHandle g_cached_tooltip;
extern ManagedHandle g_cached_fitter;
void reset_all_scene_caches() noexcept;

// 获取 CharacterScreen 窗口并判断指定卡牌是否已装备
inline void* get_character_window() noexcept {
    void* gm = g_cached_game_manager.get();
    if (!is_unity_alive(gm)) return nullptr;
    void* gfx = read_field<void*>(gm, off::GameManager_GameGraphics);
    if (!is_unity_alive(gfx)) return nullptr;
    void* cw = read_field<void*>(gfx, off::GraphicsManager_CharacterWindow);
    return is_unity_alive(cw) ? cw : nullptr;
}

inline bool has_card_equipped(void* card_base) noexcept {
    if (!is_unity_alive(card_base)) return false;
    void* cw = get_character_window();
    if (!cw) return false;
    using fn_has_eq = bool (*)(void*, void*, const void*);
    return fn_at<fn_has_eq>(rva::CharacterScreen_HasCardEquipped)(cw, card_base, nullptr);
}

// 安全调用 GameManager.GetCollectionDropsReport（入参判空 + try/catch 隔离，禁止在 Update 中逐帧调用）
inline bool safe_get_drop_report(
    void* gm,
    void* action,
    void* from_card,
    bool check_env,
    CollectionDropReport& out
) noexcept {
    out = CollectionDropReport{};
    if (!is_unity_alive(gm) || !action || !is_unity_alive(from_card)) return false;
    try {
        using fn_get_rep = CollectionDropReport (*)(void*, void*, void*, bool, const void*);
        out = fn_at<fn_get_rep>(rva::GameManager_GetCollectionDropsReport)(gm, action, from_card, check_env, nullptr);
        return out.DropsInfo != nullptr && out.DropsInfo->max_length > 0 && out.DropsInfo->max_length <= 64;
    } catch (...) {
        out = CollectionDropReport{};
        return false;
    }
}

// 创建/更新托管 TooltipText 对象（严格走 il2cpp_object_new + 写屏障，所有字符串字段显式初始化非 null）
void* create_tooltip_text(
    const std::string& title,
    const std::string& content,
    int32_t priority = 0,
    const std::string& hold_text = ""
) noexcept;

void update_tooltip_text(
    void* tt,
    const std::string& title,
    const std::string& content,
    const std::string& hold_text = ""
) noexcept;

// 各模块缓存清理回调（由 reset_all_scene_caches 统一触发）
void reset_tooltip_mod_cache() noexcept;
void reset_card_mod_cache() noexcept;
void reset_stat_mod_cache() noexcept;
void reset_action_mod_cache() noexcept;
void reset_blueprint_mod_cache() noexcept;

} // namespace csti
