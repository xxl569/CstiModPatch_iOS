// IL2CPP 运行时桥接封装：
// 严格遵循师父 4 条红线：dlsym 动态解析、强制写屏障、GCHandle 跨帧保活、Unity 假空校验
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

// 读取 LocalizedString（优先 LocalizedText，回退 DefaultText，避免 32B 结构体传参 ABI 风险）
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

// Unity 辅助调用包装
void* get_component_by_type(void* component, void* sys_type) noexcept;
void* get_component_in_parent_by_type(void* component, void* sys_type) noexcept;
std::string get_unity_object_name(void* unity_obj) noexcept;

// 全局缓存状态（切场景时通过 GameManager.Awake 统一清空）
extern ManagedHandle g_cached_game_manager;
extern ManagedHandle g_cached_tooltip;
extern ManagedHandle g_cached_fitter;
void reset_all_scene_caches() noexcept;

// 创建托管 TooltipText 对象（严格走 il2cpp_object_new + 写屏障）
void* create_tooltip_text(const std::string& title, const std::string& content, int32_t priority = 0) noexcept;
void update_tooltip_text(void* tt, const std::string& title, const std::string& content) noexcept;

// 各模块缓存清理回调（由 reset_all_scene_caches 统一触发）
void reset_tooltip_mod_cache() noexcept;
void reset_card_mod_cache() noexcept;
void reset_stat_mod_cache() noexcept;
void reset_action_mod_cache() noexcept;

} // namespace csti
