#include "SysTick.h"

//每次都去读取
volatile uint32_t g_msTicks = 0;

/**
  * @brief  SysTick 中断一毫秒一次
  * @note   此函数名来自系统
  */
void SysTick_Handler(void)
{
    g_msTicks++; // 
}

/**
  * @brief  初始化Systick为一毫秒中断
  */
void SysTick_Init(void)
{
    // SystemCoreClock：72000000的系统主频
    // 
    SysTick_Config(SystemCoreClock / 1000); 
}

/**
  * @brief 获取当前时间戳
  * @retval 从开机到现在经过的毫秒数
  */
uint32_t Get_Tick(void)
{
    return g_msTicks;
}
