#include "movement.h"






void movement::RunFeatures(void* cmd)
{
    F272430((int)(intptr_t)cmd);                              // 0x1C8DC2

    // --- SPECIAL 门 ---
    if (*(int32_t*)0x9F351C == 2) goto SPECIAL;               // 0x1C8DD0
    if (*(int32_t*)0x9F351C == 1) {                           // 0x1C8DD9
        void* gr = F266660();                                 // C_CSGameRulesProxy
        if (gr && *(int32_t*)0xCF9F80 &&
            F11220((uint8_t*)gr + *(int32_t*)0xCF9F80))
            goto SPECIAL;                                     // 0x1C8DF9
    }
    if (F26B810(1)) goto SPECIAL;                             // 0x1C8E08

    // --- 清状态块 0x9F3C60..0x9F3C98 / 0xCFE888 ---
    ZeroStateBlock();                                         // 0x1C8E0E

    // --- movement 功能链（全部无条件）---
    F1DEE00(cmd);    // mouse_limiter    0x1C8EB7
    F1DFF30(cmd);    // pixel_surf       0x1C8EBF
    F1EBBA0(cmd);    // edgebug          0x1C8EC7
    F1E0DE0(cmd);    // airstrafe        0x1C8ECF

    // --- jumpbug（cmd 标识变化才跑）---
    if (*(uint64_t*)((uint8_t*)cmd + 8) != g_lastCmdId) {      // 0x1C8EDF
        g_lastCmdId = *(uint64_t*)((uint8_t*)cmd + 8);
        bool skip = g_cc409b;
        g_cc409b = g_cc409f; g_cc409f = false;                 // 0x1C8EE8
        if (!skip) {
            void* b = g_baseInited ? g_base : BuildBase();      // 0x1C8F15
            F1EACB0(&b, *(uint64_t*)((uint8_t*)cmd + 8));      // 0x1C8F47
        }
    }

    F1DD2E0(cmd);    // tricks(subtick 按钮)  0x1C8F4F
    F1DDDB0(cmd);    // quick_stop?           0x1C8F57  ★
    F273560(cmd);    // grenade               0x1C8F5F
    FDD1E0(cmd);     // auto_pistol           0x1C8F67

    // --- 某个按钮位的 10 秒节流 ---
    const uint64_t now = GetTickCount64();                     // 0x1C8F6C
    if (*(uint8_t*)0x920E2C && !F26B8A0()) {
        if (*(uint8_t*)0xCCF78B) {
            *(uint64_t*)((uint8_t*)cmd + 0x60) &= ~(1ULL << 33);   // 0x1C8FAD
            *(uint64_t*)((uint8_t*)cmd + 0x68) |= (1ULL << 33);
            *(uint64_t*)((uint8_t*)cmd + 0x70) &= ~(1ULL << 33);
        }
        else {
            if ((*(uint64_t*)((uint8_t*)cmd + 0x68) |
                *(uint64_t*)((uint8_t*)cmd + 0x70)) & (1ULL << 33))
                g_lastBtn = now;
            if (!(*(uint64_t*)((uint8_t*)cmd + 0x60) & (1ULL << 33)) &&
                now - g_lastBtn >= 10000) {
                *(uint64_t*)((uint8_t*)cmd + 0x60) |= (1ULL << 33);
                *(uint64_t*)((uint8_t*)cmd + 0x68) |= (1ULL << 33);
                *(uint8_t*)0xCCF78B = 1;
            }
        }
    }
    else {
        *(uint8_t*)0xCCF78B = 0;
        *(uint64_t*)0xCF8F70 = now;
    }

    F2A21E0(cmd);    // legit                 0x1C902F
    F2ABD00(cmd);    // seed                  0x1C9037
    F241850();       // netvar 缓存           0x1C903C
    F24F710(*(int32_t*)((uint8_t*)cmd + 8));                   // 0x1C9044
    F1E1C20(cmd);    // 每 cmd 一次           0x1C904C

    if ((*(uint32_t*)((uint8_t*)cmd + 0x68) &
        *(uint32_t*)((uint8_t*)cmd + 0x60) & 0x801) ||
        *(uint8_t*)0xCD034D)
        *(uint8_t*)0xCC3E7B = 1;                               // 0x1C9067

    if (!F266720(cmd, &second)) goto REJECT;                   // 0x1C9075
    *(int32_t*)0x9F3518 = *(int32_t*)((uint8_t*)cmd + 8);      // 0x1C9082
    return;

SPECIAL:
    F2A21E0(cmd);                                              // 0x1C92CB
    F2ABD00(cmd);
    F2A2DA0(cmd, 1);
    F265140(cmd, *(void**)((uint8_t*)cmd + 0x40));
    F265200(*(void**)((uint8_t*)cmd + 0x40));
    F2A2680(cmd);
    return;

REJECT:
    F72000(cmd);                                               // 0x1C92C1
}
