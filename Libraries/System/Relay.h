#ifndef __RELAY_H
#define __RELAY_H

#include "stm32f10x.h"

/* 继电器初始化 */
void Relay_Init(void);

/* 继电器吸合 */
void Relay_ON(void);

/* 继电器释放 */
void Relay_OFF(void);

#endif
