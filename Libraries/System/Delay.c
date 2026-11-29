#include "stm32f10x.h"
#include "Delay.h"

/**
  * @brief  初始化 DWT 周期计数器，用于精准的微秒级延时
  * @note   这一步必须在 main 函数的最开始调用！
  */
void Delay_Init(void)
{
    // 1. 开启 DWT 的总开关
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    
    // 2. 清零计数器
    DWT->CYCCNT = 0;
    
    // 3. 启动周期计数器
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief  微秒级延时 (基于 DWT 硬件周期计数，不占用 SysTick)
  * @param  us: 要延时的微秒数
  */
void Delay_us(uint32_t us)
{
    uint32_t startTick = DWT->CYCCNT;       // 记录当前计数值
    uint32_t delayTicks = us * 72;          // 计算需要等待的周期数 (假设主频72MHz，1微秒=72个周期)
    
    // 死等，直到周期数差值达到目标
    while ((DWT->CYCCNT - startTick) < delayTicks);
}

/**
  * @brief  毫秒级延时 (虽然我们任务二不用死等毫秒了，但留作备用)
  * @param  ms: 要延时的毫秒数
  */
void Delay_ms(uint32_t ms)
{
    while(ms--)
    {
        Delay_us(1000);
    }
}
