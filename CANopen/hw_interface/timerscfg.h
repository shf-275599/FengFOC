#ifndef __TIMERSCFG_H__
#define __TIMERSCFG_H__

/* 官方 CanFestival 的 timers.h 会包含 <timerscfg.h>。
 * 定时参数（TIMEVAL、TIMEVAL_MAX、MS_TO_TIMEVAL、US_TO_TIMEVAL）和驱动原型
 * 沿用参考工程的做法，统一放在 timer_driver.h 中，这里只做转发。
 * 先包含 applicfg.h，保证 timer_driver.h 的原型用到 UNS32 之前类型已定义。 */
#include "applicfg.h"
#include "timer_driver.h"

#endif
