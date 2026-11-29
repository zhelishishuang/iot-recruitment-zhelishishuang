#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "stm32f10x.h"

//初始化为几秒中断一次
void SysTick_Init(void);

//获取从开机到现在的秒数（相当于millis())
uint32_t Get_Tick(void);

#endif