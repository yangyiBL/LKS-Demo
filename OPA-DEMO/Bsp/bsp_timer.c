#include "bsp_config.h"
#include "hardware_config.h"

#include "bsp_timer.h"

static uint8_t g_sysclk_mhz = SYSCLK_MHZ;


//·Ç¾«È·ÑÓ³Ù
void bsp_delay_us(uint32_t us)
{
    uint32_t Tdata = us * g_sysclk_mhz / 10;//us * SYSCLK_MHZ / 8; ///5;
    uint32_t i;
    for(i = 0; i < Tdata; i++)
    {
        __nop();
    }
}

void bsp_delay_ms(uint32_t ms)
{
    while( ms-- != 0)
    {
        bsp_delay_us(1000);
    }
}






