// ARM64 23 参数防踩栈前置蹦床（严格遵循师父 ABI 红线）：
// 1. 成对保存恢复 x29, x30, x0..x8 与 q0..q7，全程保持 sp 16 字节对齐，绝不触碰调用方栈参数；
// 2. 仅将 (x0=gm, x1=cardData, x2=slotInfo) 传入 noexcept C++ helper，返回值写回 x2 槽位；
// 3. 尾调用原函数统一使用 x16 加载 _g_orig_addcard 后 br x16，严禁污染任何参数寄存器。

.text
.align 4
.globl _csti_addcard_trampoline
.extern _csti_addcard_prefix
.extern _g_orig_addcard

_csti_addcard_trampoline:
    // 分配 240 字节栈帧（16 字节对齐）：
    // [sp +   0.. 15] x29, x30
    // [sp +  16.. 31] x0, x1
    // [sp +  32.. 47] x2, x3
    // [sp +  48.. 63] x4, x5
    // [sp +  64.. 79] x6, x7
    // [sp +  80.. 95] x8, xzr
    // [sp +  96..127] q0, q1
    // [sp + 128..159] q2, q3
    // [sp + 160..191] q4, q5
    // [sp + 192..223] q6, q7
    sub     sp, sp, #240
    stp     x29, x30, [sp, #0]
    mov     x29, sp
    stp     x0,  x1,  [sp, #16]
    stp     x2,  x3,  [sp, #32]
    stp     x4,  x5,  [sp, #48]
    stp     x6,  x7,  [sp, #64]
    stp     x8,  xzr, [sp, #80]
    stp     q0,  q1,  [sp, #96]
    stp     q2,  q3,  [sp, #128]
    stp     q4,  q5,  [sp, #160]
    stp     q6,  q7,  [sp, #192]

    // 调用 C++ noexcept 前置处理：SlotInfo* csti_addcard_prefix(GameManager*, CardData*, SlotInfo*)
    bl      _csti_addcard_prefix

    // 若返回非空指针，覆写栈中保存的 x2（_Slot 参数）
    cbz     x0, 1f
    str     x0, [sp, #32]
1:
    // 完整恢复所有向量寄存器与通用参数寄存器（含可能已修改的 x2）
    ldp     q6,  q7,  [sp, #192]
    ldp     q4,  q5,  [sp, #160]
    ldp     q2,  q3,  [sp, #128]
    ldp     q0,  q1,  [sp, #96]
    ldp     x8,  xzr, [sp, #80]
    ldp     x6,  x7,  [sp, #64]
    ldp     x4,  x5,  [sp, #48]
    ldp     x2,  x3,  [sp, #32]
    ldp     x0,  x1,  [sp, #16]
    ldp     x29, x30, [sp, #0]
    add     sp, sp, #240

    // 经 x16 尾调用 orig_stub（零触碰调用方栈参数，不污染 x0..x8 / q0..q7）
    adrp    x16, _g_orig_addcard@PAGE
    ldr     x16, [x16, _g_orig_addcard@PAGEOFF]
    br      x16
