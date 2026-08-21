#include "hardware_config.h"
#include "bsp_config.h"
#include "bsp_sysclk.h"
#include "bsp_adc.h"
#include "bsp_pwm.h"
#include "bsp_timer.h"
#include "bsp_bios.h"


#include "Peripheral.h"


void peripheral_Init(void)
{
    IWDG_DISABLE();  /* 关闭独立看门狗使能 */

    SYS_WR_PROTECT = 0x7a83;
    SYS_DBG_CFG |= BIT14;   /* 软件复位通用寄存器*/

    FLASH_CFG |= 0x00080000; /* enable prefetch */
    
    bsp_DspInit();           /* DSP模块初始化*/
    bsp_BiosInit();

    bsp_Adc0Init();

    bsp_PGAInit();
    bsp_PWMInit();

    bsp_delay_ms(100);      /* 延时等待硬件初始化稳定 */

    NVIC_SetPriority(ADC0_IRQn, 1);
	
    NVIC_EnableIRQ(ADC0_IRQn);   /* enable the ADC0 interrupt */
}

