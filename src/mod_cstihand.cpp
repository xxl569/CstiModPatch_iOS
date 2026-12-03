// 扩展 A：CSTIHAND 原生移植（针对 GameManager.AddCard 0xCF6FF4）
// 若 CardData.CardTags 包含 tag_inhands（忽略大小写），则将 SlotInfo.SlotType 重定向为 SlotsTypes.Hand (6)
#include "il2cpp_api.h"
#include "format_utils.h"

namespace {

bool card_has_inhands_tag(void* card_data) noexcept {
    using namespace csti;
    if (!is_unity_alive(card_data)) return false;
    auto* tags = read_field<Il2CppArrayHeader*>(card_data, off::CardData_CardTags);
    if (!tags || tags->max_length == 0 || tags->max_length > 256) return false;

    auto* items = reinterpret_cast<void* const*>(reinterpret_cast<const uint8_t*>(tags) + 0x20);
    for (uintptr_t i = 0; i < tags->max_length; ++i) {
        void* tag = items[i];
        if (!is_unity_alive(tag)) continue;
        std::string name = to_lower_ascii(get_unity_object_name(tag));
        if (name.find("tag_inhands") != std::string::npos) {
            return true;
        }
    }
    return false;
}

} // namespace

extern "C" {

// 由 entry.cpp 填入 slide + orig_stub_rva，供 trampoline_arm64.S 尾调用
void* g_orig_addcard = nullptr;

// 严格 noexcept + try/catch(...) 异常绝对隔离，严禁 C++ 异常跨裸汇编帧展开
void* csti_addcard_prefix(void* /*gm*/, void* card_data, void* slot_info) noexcept {
    try {
        using namespace csti;
        if (!card_has_inhands_tag(card_data)) {
            return slot_info;
        }
        if (slot_info) {
            write_value_field<int32_t>(slot_info, off::SlotInfo_SlotType, off::kSlotsTypes_Hand);
            return slot_info;
        }
        // _Slot 为空时：立刻新建 SlotInfo 并初始化，避免残留未托管临时引用
        static void* s_slot_info_klass = nullptr;
        if (!s_slot_info_klass) {
            s_slot_info_klass = find_class("Assembly-CSharp.dll", "", "SlotInfo");
        }
        void* fresh = new_managed_object(s_slot_info_klass);
        if (!fresh) return slot_info;
        write_value_field<int32_t>(fresh, off::SlotInfo_SlotType, off::kSlotsTypes_Hand);
        write_value_field<int32_t>(fresh, off::SlotInfo_SlotIndex, 0);
        return fresh;
    } catch (...) {
        return slot_info;
    }
}

} // extern "C"
