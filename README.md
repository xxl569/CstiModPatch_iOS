# CstiModPatch (iOS ARM64)

纯开源轻量 C++17 / ARM64 扩展库，用于《卡牌生存：热带岛屿》（Card Survival: Tropical Island）移动端社区 Mod 支持：

- **手牌路由扩展**：识别 `tag_inhands` 标签卡牌并重定向至手牌槽位（采用零触碰调用方栈帧的 ARM64 汇编前置蹦床）；
- **详细进度与提示扩展**（移植自 MIT 开源 [CstiDetailedCardProgress](https://github.com/huxiaolu/CstiDetailedCardProgress)）：卡牌重量/容量/烹饪/8 类耐久速率与满空预告、状态精确数值/来源拆解/隐藏状态强启检视、拆解与探索掉落权重概率/耗时修正、原生 `TextMeshProUGUI` 限高分页与移动端防误触双触发触屏翻页。

> 本仓库仅包含纯开源 C++/ASM 源码与编译脚本，不含任何商业游戏二进制、元数据或第三方 Mod 资源。
