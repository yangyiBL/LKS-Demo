/* Includes ------------------------------------------------------------------*/
#include "mc_type.h"
#include "bsp_config.h"
#include "hardware_config.h"
#include "function_config.h"

#include "bsp_bios.h"


//OVP
#define OVP_GPIO                GPIO0
#define OVP_PIN                 GPIO_Pin_13





/** Configure PINs
*/
void bsp_BiosInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    GPIO_StructInit(&GPIO_InitStruct);

    /* MCPWM GPIO INIT P1.4~P1.9*/
    GPIO_PinAFConfig(GPIO1, GPIO_PinSource_4, AF3_MCPWM);
    GPIO_PinAFConfig(GPIO1, GPIO_PinSource_5, AF3_MCPWM);
    GPIO_PinAFConfig(GPIO1, GPIO_PinSource_6, AF3_MCPWM);
    GPIO_PinAFConfig(GPIO1, GPIO_PinSource_7, AF3_MCPWM);
    GPIO_PinAFConfig(GPIO1, GPIO_PinSource_8, AF3_MCPWM);
    GPIO_PinAFConfig(GPIO1, GPIO_PinSource_9, AF3_MCPWM);

    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_Init(GPIO1, &GPIO_InitStruct);

    /*OVP GPIO*/
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_Pin  = OVP_PIN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_Init(OVP_GPIO, &GPIO_InitStruct);
    GPIO_ResetBits(OVP_GPIO, OVP_PIN);
}



void bsp_DspInit(void)
{
    DSP_Init();
}


