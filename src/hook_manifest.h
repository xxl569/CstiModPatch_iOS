// 自动生成文件：由 patcher/csti_macho_patcher.py 同步生成，严禁手工修改！
#pragma once
#include <cstdint>

namespace csti {

struct StaticHookEntry {
    uint32_t target_rva;
    uint32_t stub_rva;
    uint32_t orig_stub_rva;
    uint32_t slot_rva;
    uint32_t expected_entry_insn;
    const char* name;
};

enum HookId : uint32_t {
    HOOK_GAMEMANAGER_ADDCARD = 0,
    HOOK_GAMEMANAGER_AWAKE = 1,
    HOOK_TOOLTIP_AWAKE = 2,
    HOOK_TOOLTIP_LATEUPDATE = 3,
    HOOK_CARD_ONHOVERENTER = 4,
    HOOK_CARD_ONHOVEREXIT = 5,
    HOOK_DRAGCARD_ONENDDRAG = 6,
    HOOK_INSPECTION_SETUP = 7,
    HOOK_EQUIPBTN_UPDATE = 8,
    HOOK_EQUIPBTN_ONDISABLE = 9,
    HOOK_STATGRAPHICS_UPDATE = 10,
    HOOK_AFFECTEDSTAT_SETUP = 11,
    HOOK_STATINFLUENCE_SETUP = 12,
    HOOK_DISMANTLE_ONHOVERENTER = 13,
    HOOK_DISMANTLE_ONHOVEREXIT = 14,
    HOOK_DISMANTLE_ONDISABLE = 15,
    HOOK_TP_ONHOVERENTER = 16,
    HOOK_TP_ONHOVEREXIT = 17,
    HOOK_TP_ONDISABLE = 18,
    HOOK_ENCOUNTER_DISPLAY = 19,
    HOOK_ENCOUNTER_GENWOUND = 20,
    HOOK_COUNT = 21
};

static constexpr StaticHookEntry kHookManifest[HOOK_COUNT] = {
    { 0x0CF6FF4u, 0x16478D0u, 0x16478E0u, 0x1B71300u, 0x14254237u, "GameManager$$AddCard_22" },
    { 0x0CF1BECu, 0x16478E8u, 0x16478F8u, 0x1B71308u, 0x1425573Fu, "GameManager$$Awake" },
    { 0x0C89984u, 0x1647900u, 0x1647910u, 0x1B71310u, 0x1426F7DFu, "Tooltip$$Awake" },
    { 0x0C89B78u, 0x1647918u, 0x1647928u, 0x1B71318u, 0x1426F768u, "Tooltip$$LateUpdate" },
    { 0x0D3F67Cu, 0x1647930u, 0x1647940u, 0x1B71320u, 0x142420ADu, "InGameCardBase$$OnHoverEnter" },
    { 0x0D3F730u, 0x1647948u, 0x1647958u, 0x1B71328u, 0x14242086u, "InGameCardBase$$OnHoverExit" },
    { 0x0C43E14u, 0x1647960u, 0x1647970u, 0x1B71330u, 0x14280ED3u, "InGameDraggableCard$$OnEndDrag" },
    { 0x0C4BD04u, 0x1647978u, 0x1647988u, 0x1B71338u, 0x1427EF1Du, "InspectionPopup$$Setup" },
    { 0x0CDF05Cu, 0x1647990u, 0x16479A0u, 0x1B71340u, 0x1425A24Du, "EquipmentButton$$Update" },
    { 0x0CDEEA0u, 0x16479A8u, 0x16479B8u, 0x1B71348u, 0x1425A2C2u, "EquipmentButton$$OnDisable" },
    { 0x0C83E1Cu, 0x16479C0u, 0x16479D0u, 0x1B71350u, 0x14270EE9u, "StatStatusGraphics$$Update" },
    { 0x0C126E4u, 0x16479D8u, 0x16479E8u, 0x1B71358u, 0x1428D4BDu, "AffectedStatInfo$$Setup" },
    { 0x0C80014u, 0x16479F0u, 0x1647A00u, 0x1B71360u, 0x14271E77u, "StatInfluenceInfo$$SetupStatSource" },
    { 0x0CC2B38u, 0x1647A08u, 0x1647A18u, 0x1B71368u, 0x142613B4u, "DismantleActionButton$$OnHoverEnter" },
    { 0x0CC2D6Cu, 0x1647A20u, 0x1647A30u, 0x1B71370u, 0x1426132Du, "DismantleActionButton$$OnHoverExit" },
    { 0x0CC2DC4u, 0x1647A38u, 0x1647A48u, 0x1B71378u, 0x1426131Du, "DismantleActionButton$$OnDisable" },
    { 0x0C8AC04u, 0x1647A50u, 0x1647A60u, 0x1B71380u, 0x1426F393u, "TooltipProvider$$OnHoverEnter" },
    { 0x0C8AC34u, 0x1647A68u, 0x1647A78u, 0x1B71388u, 0x1426F38Du, "TooltipProvider$$OnHoverExit" },
    { 0x0C8AC60u, 0x1647A80u, 0x1647A90u, 0x1B71390u, 0x1426F388u, "TooltipProvider$$OnDisable" },
    { 0x0CD1634u, 0x1647A98u, 0x1647AA8u, 0x1B71398u, 0x1425D919u, "EncounterPopup$$DisplayPlayerActions" },
    { 0x0CD41E0u, 0x1647AB0u, 0x1647AC0u, 0x1B713A0u, 0x1425CE34u, "EncounterPopup$$GenerateEnemyWound" },
};

} // namespace csti
