#include "mc_type.h"
#include "bsp_config.h"
#include "hardware_config.h"

#include "bsp_bios.h"
#include "bsp_pwm.h"

#include "Peripheral.h"
#include "mc_task.h"


/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
    __disable_irq(); /* 关闭中断 中断总开关 */

    peripheral_Init();//

    FOC_Init();
    __enable_irq();/* 开启中断 */

    while (1)
    {
		
    }
}

