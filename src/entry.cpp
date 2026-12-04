// CstiModPatch.dylib 入口：
// 1. 定位 UnityFramework ASLR slide；
// 2. 逐点校验静态补丁入口指令字防版本错配；
// 3. 解析 il2cpp_* 动态符号并填装 Phase 2A v5 19 个 __DATA zerofill Hook 指针槽（含槽 16/17/18）。
#include "hook_manifest.h"
#include "il2cpp_api.h"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mach-o/dyld.h>
#include <os/log.h>

extern "C" {
extern void* g_orig_addcard;
void csti_addcard_trampoline();
}

namespace csti {

using fn_void_1 = void (*)(void*, const void*);
using fn_void_2 = void (*)(void*, void*, const void*);
using fn_affected_setup = void (*)(void*, void*, float, float, const void*);
using fn_influence_setup = void (*)(void*, void*, const void*);

extern fn_void_1 g_orig_gm_awake;
extern fn_void_1 g_orig_tooltip_awake;
extern fn_void_1 g_orig_tooltip_lateupdate;
extern fn_void_1 g_orig_card_onhoverenter;
extern fn_void_1 g_orig_card_onhoverexit;
extern fn_void_2 g_orig_dragcard_onenddrag;
extern fn_void_2 g_orig_inspection_setup;
extern fn_void_1 g_orig_equip_update;
extern fn_void_1 g_orig_equip_ondisable;
extern fn_void_1 g_orig_statgfx_update;
extern fn_affected_setup g_orig_affected_setup;
extern fn_influence_setup g_orig_influence_setup;
extern fn_void_1 g_orig_dismantle_enter;
extern fn_void_1 g_orig_dismantle_exit;
extern fn_void_1 g_orig_dismantle_disable;
extern fn_void_1 g_orig_tp_enter;
extern fn_void_1 g_orig_tp_exit;
extern fn_void_1 g_orig_tp_disable;

void hook_gamemanager_awake(void* self, const void* method) noexcept;
void hook_tooltip_awake(void* self, const void* method) noexcept;
void hook_tooltip_lateupdate(void* self, const void* method) noexcept;
void hook_card_onhoverenter(void* self, const void* method) noexcept;
void hook_card_onhoverexit(void* self, const void* method) noexcept;
void hook_dragcard_onenddrag(void* self, void* pointer, const void* method) noexcept;
void hook_inspection_setup(void* self, void* card_base, const void* method) noexcept;
void hook_equip_update(void* self, const void* method) noexcept;
void hook_equip_ondisable(void* self, const void* method) noexcept;
void hook_statgfx_update(void* self, const void* method) noexcept;
void hook_affected_stat_setup(void* self, void* game_stat, float rate_mod, float val_mod, const void* method) noexcept;
void hook_stat_influence_setup(void* self, void* in_stat, const void* method) noexcept;
void hook_dismantle_onhoverenter(void* self, const void* method) noexcept;
void hook_dismantle_onhoverexit(void* self, const void* method) noexcept;
void hook_dismantle_ondisable(void* self, const void* method) noexcept;
void hook_tp_onhoverenter(void* self, const void* method) noexcept;
void hook_tp_onhoverexit(void* self, const void* method) noexcept;
void hook_tp_ondisable(void* self, const void* method) noexcept;

namespace {

bool g_installed = false;

template <typename OrigFn>
bool install_slot(HookId id, void* hook_fn, OrigFn& out_orig) noexcept {
    const auto& entry = kHookManifest[id];
    const uintptr_t target_addr = g_uf_slide + entry.target_rva;
    const uintptr_t orig_addr   = g_uf_slide + entry.orig_stub_rva;
    const uintptr_t slot_addr   = g_uf_slide + entry.slot_rva;

    // 校验目标函数入口 4 字节是否与静态补丁生成时一致，防二进制版本错配
    uint32_t actual_insn = *reinterpret_cast<const uint32_t*>(target_addr);
    if (actual_insn != entry.expected_entry_insn) {
        os_log_error(OS_LOG_DEFAULT, "[CstiModPatch] 入口校验不匹配 %{public}s: actual=0x%08x expect=0x%08x",
                     entry.name, actual_insn, entry.expected_entry_insn);
        return false;
    }

    out_orig = reinterpret_cast<OrigFn>(orig_addr);
    // 原子 release 写入 __DATA zerofill 指针槽，确保 orig 指针先可见再激活跳板
    auto* slot_ptr = reinterpret_cast<std::atomic<uintptr_t>*>(slot_addr);
    slot_ptr->store(reinterpret_cast<uintptr_t>(hook_fn), std::memory_order_release);
    return true;
}

void try_install_hooks(intptr_t slide, const char* uf_image_path) noexcept {
    if (g_installed) return;
    g_uf_slide = static_cast<uintptr_t>(slide);

    if (!init_il2cpp_api(uf_image_path)) {
        os_log_error(OS_LOG_DEFAULT, "[CstiModPatch] il2cpp_* 符号解析失败");
        return;
    }

    int ok_count = 0;
    ok_count += install_slot(HOOK_GAMEMANAGER_ADDCARD, reinterpret_cast<void*>(&csti_addcard_trampoline), g_orig_addcard) ? 1 : 0;
    ok_count += install_slot(HOOK_GAMEMANAGER_AWAKE, reinterpret_cast<void*>(&hook_gamemanager_awake), g_orig_gm_awake) ? 1 : 0;
    ok_count += install_slot(HOOK_TOOLTIP_AWAKE, reinterpret_cast<void*>(&hook_tooltip_awake), g_orig_tooltip_awake) ? 1 : 0;
    ok_count += install_slot(HOOK_TOOLTIP_LATEUPDATE, reinterpret_cast<void*>(&hook_tooltip_lateupdate), g_orig_tooltip_lateupdate) ? 1 : 0;
    ok_count += install_slot(HOOK_CARD_ONHOVERENTER, reinterpret_cast<void*>(&hook_card_onhoverenter), g_orig_card_onhoverenter) ? 1 : 0;
    ok_count += install_slot(HOOK_CARD_ONHOVEREXIT, reinterpret_cast<void*>(&hook_card_onhoverexit), g_orig_card_onhoverexit) ? 1 : 0;
    ok_count += install_slot(HOOK_DRAGCARD_ONENDDRAG, reinterpret_cast<void*>(&hook_dragcard_onenddrag), g_orig_dragcard_onenddrag) ? 1 : 0;
    ok_count += install_slot(HOOK_INSPECTION_SETUP, reinterpret_cast<void*>(&hook_inspection_setup), g_orig_inspection_setup) ? 1 : 0;
    ok_count += install_slot(HOOK_EQUIPBTN_UPDATE, reinterpret_cast<void*>(&hook_equip_update), g_orig_equip_update) ? 1 : 0;
    ok_count += install_slot(HOOK_EQUIPBTN_ONDISABLE, reinterpret_cast<void*>(&hook_equip_ondisable), g_orig_equip_ondisable) ? 1 : 0;
    ok_count += install_slot(HOOK_STATGRAPHICS_UPDATE, reinterpret_cast<void*>(&hook_statgfx_update), g_orig_statgfx_update) ? 1 : 0;
    ok_count += install_slot(HOOK_AFFECTEDSTAT_SETUP, reinterpret_cast<void*>(&hook_affected_stat_setup), g_orig_affected_setup) ? 1 : 0;
    ok_count += install_slot(HOOK_STATINFLUENCE_SETUP, reinterpret_cast<void*>(&hook_stat_influence_setup), g_orig_influence_setup) ? 1 : 0;
    ok_count += install_slot(HOOK_DISMANTLE_ONHOVERENTER, reinterpret_cast<void*>(&hook_dismantle_onhoverenter), g_orig_dismantle_enter) ? 1 : 0;
    ok_count += install_slot(HOOK_DISMANTLE_ONHOVEREXIT, reinterpret_cast<void*>(&hook_dismantle_onhoverexit), g_orig_dismantle_exit) ? 1 : 0;
    ok_count += install_slot(HOOK_DISMANTLE_ONDISABLE, reinterpret_cast<void*>(&hook_dismantle_ondisable), g_orig_dismantle_disable) ? 1 : 0;
    ok_count += install_slot(HOOK_TP_ONHOVERENTER, reinterpret_cast<void*>(&hook_tp_onhoverenter), g_orig_tp_enter) ? 1 : 0;
    ok_count += install_slot(HOOK_TP_ONHOVEREXIT, reinterpret_cast<void*>(&hook_tp_onhoverexit), g_orig_tp_exit) ? 1 : 0;
    ok_count += install_slot(HOOK_TP_ONDISABLE, reinterpret_cast<void*>(&hook_tp_ondisable), g_orig_tp_disable) ? 1 : 0;

    g_installed = true;
    os_log_info(OS_LOG_DEFAULT, "[CstiModPatch] Phase 2A v5 热修初始化完成: 激活 %d/21 个静态 Hook 槽 (预期 19/21, slide=0x%lx)",
                ok_count, static_cast<unsigned long>(g_uf_slide));
}

void on_image_added(const struct mach_header* mh, intptr_t vmaddr_slide) {
    if (g_installed) return;
    uint32_t count = _dyld_image_count();
    for (uint32_t i = 0; i < count; ++i) {
        if (_dyld_get_image_header(i) == mh) {
            const char* name = _dyld_get_image_name(i);
            if (name && std::strstr(name, "UnityFramework.framework/UnityFramework") != nullptr) {
                try_install_hooks(vmaddr_slide, name);
            }
            break;
        }
    }
}

__attribute__((constructor))
void csti_mod_patch_init() {
    // 1. 若 UnityFramework 已映射到进程，直接初始化
    uint32_t count = _dyld_image_count();
    for (uint32_t i = 0; i < count; ++i) {
        const char* name = _dyld_get_image_name(i);
        if (name && std::strstr(name, "UnityFramework.framework/UnityFramework") != nullptr) {
            try_install_hooks(_dyld_get_image_vmaddr_slide(i), name);
            if (g_installed) return;
        }
    }
    // 2. 若由 UnityFramework 依赖触发、主库尚未完成映射回调，注册 dyld 加载通知
    _dyld_register_func_for_add_image(on_image_added);
}

} // namespace
} // namespace csti
