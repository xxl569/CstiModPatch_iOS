// 扩展 B-1：PrefabMod（天气卡可检视）+ 切场景全局缓存清理
#include "il2cpp_api.h"

namespace csti {

using fn_gm_awake = void (*)(void*, const void*);
fn_gm_awake g_orig_gm_awake = nullptr;

void hook_gamemanager_awake(void* self, const void* method) noexcept {
    // 每次进入新局 / 切换场景，先清空全部跨帧 GCHandle 与脏比对缓存
    try {
        reset_all_scene_caches();
    } catch (...) {}

    if (g_orig_gm_awake) {
        g_orig_gm_awake(self, method);
    }

    try {
        if (!is_unity_alive(self)) return;
        g_cached_game_manager.set(self);

        // 通过静态非泛型 CardVisualsManager.GetPrefab(CardTypes.Weather = 5) 获取天气卡预制体
        using fn_get_prefab = void* (*)(int32_t, const void*);
        void* weather_gfx = fn_at<fn_get_prefab>(rva::CardVisualsManager_GetPrefab)(off::kCardTypes_Weather, nullptr);
        if (is_unity_alive(weather_gfx)) {
            write_value_field<uint8_t>(weather_gfx, off::CardGraphics_DontBlockRaycasts, 0);
        }

        void* cur_weather = read_field<void*>(self, off::GameManager_CurrentWeatherCard);
        if (is_unity_alive(cur_weather)) {
            using fn_set_raycast = void (*)(void*, bool, const void*);
            fn_at<fn_set_raycast>(rva::InGameCardBase_set_BlocksRaycasts)(cur_weather, true, nullptr);
        }
    } catch (...) {}
}

} // namespace csti
