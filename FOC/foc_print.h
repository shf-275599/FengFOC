#ifndef __FOC_PRINT_H__
#define __FOC_PRINT_H__

#include <stdint.h>

/* JustFloat 通道分配（VOFA+ JustFloat 协议，9 通道 + 4 字节帧尾 = 40 字节/帧）：
 * [0] theta 电角度 rad | [1..3] ccr_a/b/c 比较值 | [4] alpha | [5] beta | [6..8] Ua/Ub/Uc
 */
#define JUSTFLOAT_CH_COUNT 9U

typedef struct {
    float fdata[JUSTFLOAT_CH_COUNT]; /* 各通道数值 */
    uint8_t tail[4];                 /* 帧尾 {0x00,0x00,0x80,0x7f}（+NaN 位模式） */
} JustFloat_Frame_t;

void FOC_JustFloatPrint_Loop(void);

#endif
