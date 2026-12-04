#include "il2cpp_api.h"
#include <cstring>
#include <dlfcn.h>

namespace csti {

uintptr_t g_uf_slide = 0;

ManagedHandle g_cached_game_manager;
ManagedHandle g_cached_tooltip;
ManagedHandle g_cached_fitter;

namespace {

using fn_il2cpp_domain_get = void* (*)();
using fn_il2cpp_domain_get_assemblies = void** (*)(void* domain, size_t* size);
using fn_il2cpp_assembly_get_image = void* (*)(void* assembly);
using fn_il2cpp_image_get_name = const char* (*)(void* image);
using fn_il2cpp_class_from_name = void* (*)(void* image, const char* ns, const char* name);
using fn_il2cpp_class_get_type = void* (*)(void* klass);
using fn_il2cpp_type_get_object = void* (*)(void* type);
using fn_il2cpp_class_is_assignable_from = bool (*)(void* klass, void* oklass);
using fn_il2cpp_object_new = void* (*)(void* klass);
using fn_il2cpp_string_new_len = Il2CppString* (*)(const char* str, uint32_t length);
using fn_il2cpp_gc_wbarrier_set_field = void (*)(void* obj, void** targetAddress, void* value);
using fn_il2cpp_gchandle_new = uint32_t (*)(void* obj, bool pinned);
using fn_il2cpp_gchandle_get_target = void* (*)(uint32_t gchandle);
using fn_il2cpp_gchandle_free = void (*)(uint32_t gchandle);

fn_il2cpp_domain_get p_domain_get = nullptr;
fn_il2cpp_domain_get_assemblies p_domain_get_assemblies = nullptr;
fn_il2cpp_assembly_get_image p_assembly_get_image = nullptr;
fn_il2cpp_image_get_name p_image_get_name = nullptr;
fn_il2cpp_class_from_name p_class_from_name = nullptr;
fn_il2cpp_class_get_type p_class_get_type = nullptr;
fn_il2cpp_type_get_object p_type_get_object = nullptr;
fn_il2cpp_class_is_assignable_from p_is_assignable = nullptr;
fn_il2cpp_object_new p_object_new = nullptr;
fn_il2cpp_string_new_len p_string_new_len = nullptr;
fn_il2cpp_gc_wbarrier_set_field p_wbarrier_set_field = nullptr;
fn_il2cpp_gchandle_new p_gchandle_new = nullptr;
fn_il2cpp_gchandle_get_target p_gchandle_get_target = nullptr;
fn_il2cpp_gchandle_free p_gchandle_free = nullptr;

template <typename T>
bool resolve_sym(T& out, void* uf_handle, const char* name, uint32_t fallback_rva) noexcept {
    void* p = nullptr;
    if (uf_handle) {
        p = dlsym(uf_handle, name);
    }
    if (!p) {
        p = dlsym(RTLD_DEFAULT, name);
    }
    if (!p && g_uf_slide != 0 && fallback_rva != 0) {
        p = reinterpret_cast<void*>(g_uf_slide + static_cast<uintptr_t>(fallback_rva));
    }
    out = reinterpret_cast<T>(p);
    return out != nullptr;
}

} // namespace

bool init_il2cpp_api(const char* uf_image_path) noexcept {
    void* uf_handle = nullptr;
    if (uf_image_path && uf_image_path[0] != '\0') {
        uf_handle = dlopen(uf_image_path, RTLD_NOLOAD | RTLD_LAZY);
    }
    bool ok = true;
    ok &= resolve_sym(p_domain_get, uf_handle, "il2cpp_domain_get", rva::il2cpp_domain_get);
    ok &= resolve_sym(p_domain_get_assemblies, uf_handle, "il2cpp_domain_get_assemblies", rva::il2cpp_domain_get_assemblies);
    ok &= resolve_sym(p_assembly_get_image, uf_handle, "il2cpp_assembly_get_image", rva::il2cpp_assembly_get_image);
    ok &= resolve_sym(p_image_get_name, uf_handle, "il2cpp_image_get_name", rva::il2cpp_image_get_name);
    ok &= resolve_sym(p_class_from_name, uf_handle, "il2cpp_class_from_name", rva::il2cpp_class_from_name);
    ok &= resolve_sym(p_class_get_type, uf_handle, "il2cpp_class_get_type", rva::il2cpp_class_get_type);
    ok &= resolve_sym(p_type_get_object, uf_handle, "il2cpp_type_get_object", rva::il2cpp_type_get_object);
    ok &= resolve_sym(p_is_assignable, uf_handle, "il2cpp_class_is_assignable_from", rva::il2cpp_class_is_assignable_from);
    ok &= resolve_sym(p_object_new, uf_handle, "il2cpp_object_new", rva::il2cpp_object_new);
    ok &= resolve_sym(p_string_new_len, uf_handle, "il2cpp_string_new_len", rva::il2cpp_string_new_len);
    ok &= resolve_sym(p_wbarrier_set_field, uf_handle, "il2cpp_gc_wbarrier_set_field", rva::il2cpp_gc_wbarrier_set_field);
    ok &= resolve_sym(p_gchandle_new, uf_handle, "il2cpp_gchandle_new", rva::il2cpp_gchandle_new);
    ok &= resolve_sym(p_gchandle_get_target, uf_handle, "il2cpp_gchandle_get_target", rva::il2cpp_gchandle_get_target);
    ok &= resolve_sym(p_gchandle_free, uf_handle, "il2cpp_gchandle_free", rva::il2cpp_gchandle_free);
    return ok;
}

void set_managed_field(void* obj, size_t offset, void* value) noexcept {
    if (!obj) return;
    auto** field_ptr = reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(obj) + offset);
    if (p_wbarrier_set_field) {
        p_wbarrier_set_field(obj, field_ptr, value);
    } else {
        *field_ptr = value;
    }
}

void* new_managed_object(void* klass) noexcept {
    if (!klass || !p_object_new) return nullptr;
    return p_object_new(klass);
}

Il2CppString* new_il2cpp_string(const std::string& utf8) noexcept {
    if (!p_string_new_len) return nullptr;
    return p_string_new_len(utf8.c_str(), static_cast<uint32_t>(utf8.size()));
}

std::string il2cpp_string_to_utf8(const Il2CppString* str) noexcept {
    if (!str || str->length <= 0 || str->length > 65536) return {};
    std::string out;
    out.reserve(static_cast<size_t>(str->length) * 2);
    for (int32_t i = 0; i < str->length; ++i) {
        uint32_t cp = str->chars[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && (i + 1) < str->length) {
            uint32_t lo = str->chars[i + 1];
            if (lo >= 0xDC00 && lo <= 0xDFFF) {
                cp = 0x10000 + (((cp - 0xD800) << 10) | (lo - 0xDC00));
                ++i;
            }
        }
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    return out;
}

std::string read_localized_string_ptr(const LocalizedString* ls) noexcept {
    if (!ls) return {};
    if (ls->LocalizedText && ls->LocalizedText->length > 0) {
        return il2cpp_string_to_utf8(ls->LocalizedText);
    }
    // 关键修复：LocalizedText 为懒加载缓存，平时为 null，必须通过 LocalizationManager.GetText 查当前简体中文词典
    if (ls->LocalizationKey && ls->LocalizationKey->length > 0) {
        using fn_get_text = bool (*)(Il2CppString*, Il2CppString**, const void*);
        Il2CppString* localized = nullptr;
        bool ok = fn_at<fn_get_text>(rva::LocalizationManager_GetText)(ls->LocalizationKey, &localized, nullptr);
        if (ok && localized && localized->length > 0) {
            return il2cpp_string_to_utf8(localized);
        }
    }
    if (ls->DefaultText && ls->DefaultText->length > 0) {
        return il2cpp_string_to_utf8(ls->DefaultText);
    }
    return {};
}

std::string read_localized_string(const void* obj, size_t offset) noexcept {
    if (!obj) return {};
    const auto* ls = reinterpret_cast<const LocalizedString*>(
        reinterpret_cast<const uint8_t*>(obj) + offset);
    return read_localized_string_ptr(ls);
}

void* find_class(const char* assembly_name, const char* ns, const char* name) noexcept {
    if (!p_domain_get || !p_domain_get_assemblies || !p_assembly_get_image ||
        !p_image_get_name || !p_class_from_name || !name) {
        return nullptr;
    }
    void* domain = p_domain_get();
    if (!domain) return nullptr;
    size_t count = 0;
    void** assemblies = p_domain_get_assemblies(domain, &count);
    if (!assemblies) return nullptr;
    const char* ns_str = ns ? ns : "";

    // 第一趟：按指定程序集名精确或去后缀匹配
    if (assembly_name) {
        for (size_t i = 0; i < count; ++i) {
            void* img = p_assembly_get_image(assemblies[i]);
            if (!img) continue;
            const char* img_name = p_image_get_name(img);
            if (!img_name) continue;
            if (std::strcmp(img_name, assembly_name) == 0 || std::strstr(img_name, assembly_name) != nullptr) {
                void* klass = p_class_from_name(img, ns_str, name);
                if (klass) return klass;
            }
        }
    }
    // 第二趟：全程序集兜底扫描（兼容 iOS IL2CPP 去掉 .dll 后缀或程序集拆分）
    for (size_t i = 0; i < count; ++i) {
        void* img = p_assembly_get_image(assemblies[i]);
        if (!img) continue;
        void* klass = p_class_from_name(img, ns_str, name);
        if (klass) return klass;
    }
    return nullptr;
}

void* get_system_type(const char* assembly_name, const char* ns, const char* name) noexcept {
    void* klass = find_class(assembly_name, ns, name);
    if (!klass || !p_class_get_type || !p_type_get_object) return nullptr;
    void* type = p_class_get_type(klass);
    if (!type) return nullptr;
    return p_type_get_object(type);
}

bool is_instance_of(void* obj, void* target_klass) noexcept {
    if (!obj || !target_klass || !p_is_assignable) return false;
    void* oklass = reinterpret_cast<Il2CppObject*>(obj)->klass;
    if (!oklass) return false;
    return p_is_assignable(target_klass, oklass);
}

void ManagedHandle::set(void* obj) noexcept {
    reset();
    if (obj && p_gchandle_new) {
        handle_ = p_gchandle_new(obj, false);
    }
}

void* ManagedHandle::get() const noexcept {
    if (!handle_ || !p_gchandle_get_target) return nullptr;
    return p_gchandle_get_target(handle_);
}

void ManagedHandle::reset() noexcept {
    if (handle_ && p_gchandle_free) {
        p_gchandle_free(handle_);
    }
    handle_ = 0;
}

void* get_component_by_type(void* component, void* sys_type) noexcept {
    if (!is_unity_alive(component) || !sys_type) return nullptr;
    using fn_t = void* (*)(void*, void*, const void*);
    return fn_at<fn_t>(rva::Component_GetComponent)(component, sys_type, nullptr);
}

void* get_component_in_parent_by_type(void* component, void* sys_type) noexcept {
    if (!is_unity_alive(component) || !sys_type) return nullptr;
    using fn_t = void* (*)(void*, void*, const void*);
    return fn_at<fn_t>(rva::Component_GetComponentInParent)(component, sys_type, nullptr);
}

std::string get_unity_object_name(void* unity_obj) noexcept {
    if (!is_unity_alive(unity_obj)) return {};
    using fn_t = Il2CppString* (*)(void*, const void*);
    Il2CppString* s = fn_at<fn_t>(rva::Object_get_name)(unity_obj, nullptr);
    return il2cpp_string_to_utf8(s);
}

void* create_tooltip_text(
    const std::string& title,
    const std::string& content,
    int32_t priority,
    const std::string& hold_text
) noexcept {
    static void* s_tt_klass = nullptr;
    if (!s_tt_klass) {
        s_tt_klass = find_class("Assembly-CSharp.dll", "", "TooltipText");
    }
    void* tt = new_managed_object(s_tt_klass);
    if (!tt) return nullptr;
    write_value_field<int32_t>(tt, off::TooltipText_Priority, priority);
    write_value_field<float>(tt, off::TooltipText_NormalizedHoldTime, 0.0f);
    update_tooltip_text(tt, title, content, hold_text);
    return tt;
}

void update_tooltip_text(
    void* tt,
    const std::string& title,
    const std::string& content,
    const std::string& hold_text
) noexcept {
    if (!tt) return;
    Il2CppString* s_title = new_il2cpp_string(title);
    Il2CppString* s_content = new_il2cpp_string(content);
    Il2CppString* s_hold = new_il2cpp_string(hold_text);
    set_managed_field(tt, off::TooltipText_TooltipTitle, s_title);
    set_managed_field(tt, off::TooltipText_TooltipContent, s_content);
    set_managed_field(tt, off::TooltipText_HoldText, s_hold);
}

void reset_all_scene_caches() noexcept {
    g_cached_game_manager.reset();
    g_cached_tooltip.reset();
    g_cached_fitter.reset();
    reset_tooltip_mod_cache();
    reset_card_mod_cache();
    reset_stat_mod_cache();
    reset_action_mod_cache();
    reset_blueprint_mod_cache();
}

} // namespace csti
