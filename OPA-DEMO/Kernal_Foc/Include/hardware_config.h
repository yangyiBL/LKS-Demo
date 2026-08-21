#ifndef __HARDWARE_CONFIG_H_
#define __HARDWARE_CONFIG_H_

#include "lks32mc07x_lib.h"

/* ==============================PWM 频率及死区定义=========================== */
#define MCU_SERISE                          (07)                /*  MCU系列  目前仅支持 03 07 08 */
#define SYSCLK_MHZ                          96//64
#define LP_SYSCLK_MHZ                       12
#define MCU_MCLK                       		((u32)96000000uL)   /**<  PWM模块运行主频 */
#define LP_MCLK                             ((u32)12000000uL) 
#define PWM_MCLK							MCU_MCLK			/* PWM模块运行主频 */
#define PWM_PRSC 							((uint8_t)0) 			/* PWM模块运行预分频器 */
#define PWM_FREQ 							((uint16_t)16000)   /* PWM斩波频率 */

#define PWM_PERIOD         					((uint16_t) (PWM_MCLK / (u32)(2 * PWM_FREQ *(PWM_PRSC+1)))) 	/* PWM 周期计数器值 */

#define DEADTIME_NS        					 ((uint16_t)950)												/* 死区时间 */
#define DEADTIME           					 (uint16_t)(((unsigned long long)PWM_MCLK * (unsigned long long)DEADTIME_NS)/1000000000uL)

/* ******************************输入输出端口定义****************************************** */
#define BREAK_INPUT_MASK                  	(1)  													/* 刹车信号输入 */
#define BREAK_INPUT                       	(BIT1)    												/* 刹车信号 */


/*----------------------------------------ADC基准电压及运放放大倍数(P3)------------------------------------------------------------------------------------------------------*/
#define ADC_SUPPLY_VOLTAGE                (3.6)                                                    /* 单位: V  ADC基准电压，3.6或者2.4,大部分应用选择3.6 */
#define AMPLIFICATION_GAIN                (29.09) //12.37A                                                /* 运放放大倍数 */

/*----------------------------------------采样电阻配置-----------------------------------------------------------------------------------------*/
#define RSHUNT                            (0.01)//(0.005)//竞品5毫欧  


/* ******************************ADC通道号定义****************************************** */
#define ADC0_CHANNEL_OPA0              ADC_CHANNEL_0
#define ADC0_CHANNEL_OPA1              ADC_CHANNEL_1
#define ADC0_CHANNEL_OPA2              ADC_CHANNEL_2
#define ADC0_CHANNEL_OPA3              ADC_CHANNEL_3

#define ADC1_CHANNEL_OPA0              ADC_CHANNEL_0
#define ADC1_CHANNEL_OPA1              ADC_CHANNEL_1
#define ADC1_CHANNEL_OPA2              ADC_CHANNEL_2
#define ADC1_CHANNEL_OPA3              ADC_CHANNEL_3

/* ADC相电流采样时序，硬件相关 ------------------------------------------------ */
#define ADC0_CHANNEL_OPA2                  ADC_CHANNEL_2
#define ADC0_CHANNEL_OPA3                  ADC_CHANNEL_3//ps: 必须为adc采用序列中第一个通道

#define ADC0_CURRETN_A_CHANNEL             (ADC0_CHANNEL_OPA2)//V
#define ADC0_CURRETN_B_CHANNEL             (ADC0_CHANNEL_OPA3)//U


//320 / (10 + 1) = 29.09
#define PHASE_CURRENT_OPA_GIAN             PGA_GAIN_32//PGA_GAIN_4//放大倍数
#if PHASE_CURRENT_OPA_GIAN == PGA_GAIN_32
#define PHASE_CURRENT_OPA_IT               PGA_IT_1P5//最大放大倍数选用此配置(RES_OPA = 0x00)
#else
#define PHASE_CURRENT_OPA_IT               PGA_IT_1
#endif


/* HALL采样时序 ------------------------------------------------ */
#define ADC0_HALL_A_CHANNEL               (uint16_t)(ADC_CHANNEL_10)
#define ADC0_HALL_B_CHANNEL               (uint16_t)(ADC_CHANNEL_11)

/* 温度 母线 采样时序 ------------------------------------------------ */
#define ADC_NTC_CHANNEL                    (uint16_t)(ADC_CHANNEL_11)
#define ADC_VBUS_CHANNEL                   (uint16_t)(ADC_CHANNEL_12)

/* 相电流ADC通道采样结果宏定义 */
#define GET_CURRENT_A_ADC_RESULT           		(ADC0_DAT1)
#define GET_CURRENT_B_ADC_RESULT           		(ADC0_DAT0)

/* 线性HALL ADC通道采样结果宏定义 */
#define GET_HALL_B_ADC_RESULT           		(ADC0_DAT2)
#define GET_HALL_A_ADC_RESULT           		(ADC0_DAT3)

/* NTC电压ADC通道采样结果宏定义 */
#define GET_NTC_ADC_RESULT           		(ADC1_DAT0)

/* 母线电压ADC通道采样结果宏定义 */
#define GET_BUS_VOL_ADC_RESULT         		(ADC1_DAT1)



#define ADC_STATE_RESET()               {ADC0_CFG |= BIT11; ADC1_CFG |= BIT11;}   /* ADC0 状态机复位,用以极限情况下确定ADC工作状态 */
#define ADC0_STATE_RESET()              {ADC0_CFG |= BIT11; }   /* ADC0 状态机复位,用以极限情况下确定ADC工作状态 */
#define ADC1_STATE_RESET()              {ADC1_CFG |= BIT11; }
#define ADC_SOFTWARE_TRIG_ONLY()        {ADC0_TRIG = 0;}      /* ADC设置为仅软件触发 */



/* ******************************PGA及最大限流定义****************************************** */
#define CURRENT_ADC_PER_A                 	(uint16_t)(SHUNT_RESISTOR*BUS_PGA_GAIN*32752/3.6) 	/* 每安电流ADC值 */
#define CURRENT_ADC_PER_1_8A              	(uint16_t)(CURRENT_ADC_PER_A >> 3) 					/* 每八分之一安电流ADC值 */
#define CURRENT_LIM_VALUE                 	(uint16_t)(MAX_BUS_CURRENT_SETTINT*SHUNT_RESISTOR*BUS_PGA_GAIN*32752/3.6) 	/* 最大电流ADC值 */
#define ABS_CURRENT_VALUE                 	(uint16_t)(ABS_CURRENT_SETTINT*SHUNT_RESISTOR*BUS_PGA_GAIN*32752/3.6)  		/* 最小电流ADC值 */

#define PHASE_MAX_CURRENT                  	(uint16_t)(15000 / RESIS_NUMBER)						/* 最大相线电流 */

/* ------------------------------DAC操作相关定义 ------------------------------ */
#define DAC_RANGE_1V2                  		1                   							/* DAC 1.2V量程 */
#define DAC_RANGE_3V0                  		0                   							/* DAC 3.0V量程 */
//#define DAC_RANGE_4V85                 		2                   							/* DAC 4.85V量程 */



#endif


