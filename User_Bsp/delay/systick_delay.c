/**
 * @file systick_delay.c
 * @brief SysTick timer based delay implementation.
 * @author 亚博智能
 */
#include <stdint.h>
#define SCS_BASE            (0xE000E000UL)
#define SysTick_BASE        (SCS_BASE +  0x0010UL)
#define SysTick_LOAD        (*(volatile uint32_t *)(SysTick_BASE + 0x004))
#define SysTick_VAL         (*(volatile uint32_t *)(SysTick_BASE + 0x008))

//搭配滴答定时器实现的精确us延时 Accurate us delay with tick timer
void systick_delay_us(unsigned long __us, unsigned long coreClock_Hz) 
{
    uint32_t ticks;
    uint32_t told, tnow, tcnt = 38;

    // 计算需要的时钟数 = 延迟微秒数 * 每微秒的时钟数
		// Calculate the number of clocks required = delay microseconds * number of clocks per microsecond
    ticks = __us * (coreClock_Hz / 1000000);

    // 获取当前的SysTick值 Get the current SysTick value
    told = SysTick_VAL;

    while (1)
    {
        // 重复刷新获取当前的SysTick值 Repeatedly refresh to get the current SysTick value
        tnow = SysTick_VAL;

        if (tnow != told)
        {
            if (tnow < told)
                tcnt += told - tnow;
            else
                tcnt += SysTick_LOAD - tnow + told;

            told = tnow;

            // 如果达到了需要的时钟数，就退出循环
						// If the required number of clocks is reached, exit the loop
            if (tcnt >= ticks)
                break;
        }
    }
}
