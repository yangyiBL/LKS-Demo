
#include "mc_type.h"
#include "hardware_config.h"

#include "bsp_pwm.h"
#include "bsp_bios.h"
#include "bsp_timer.h"


//零点漂移值
static int16_t Offset_Ia, Offset_Ib;
static void CurrentPhaseOffsetRead(void)
{
    uint16_t t_cnt;
    int32_t t_offset_a = 0, t_offset_b = 0;
    for (t_cnt = 0; t_cnt < (512+1); t_cnt++)//62.5*512 = 30ms
    {
        ADC0_IF = 0x03;
        //通过PWM定时触发采样 //ADC_SWT = 0x00005AA5;//软件触发
        while (!(ADC0_IF & BIT0));

        t_offset_b += (int16_t)GET_CURRENT_B_ADC_RESULT;
        t_offset_a += (int16_t)GET_CURRENT_A_ADC_RESULT;
        if(0 == t_cnt)//discard first adc data
        {
            t_offset_a = 0;
            t_offset_b = 0;
        }

        ADC0_IF |= BIT1 | BIT0;
        //ADC0_STATE_RESET();
    }

    Offset_Ib = (int16_t)(t_offset_b >> 9);//0;//
    Offset_Ia = (int16_t)(t_offset_a >> 9);//0;//
}

void FOC_Init(void)
{
    //Cali
    bsp_PWMDebugOutput();
    bsp_delay_ms(10);
    CurrentPhaseOffsetRead();
    PWMOutputs(DISABLE);
}
