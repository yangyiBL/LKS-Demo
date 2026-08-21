/* Includes ------------------------------------------------------------------*/
#include "mc_type.h"
#include "bsp_config.h"

#include "hardware_config.h"
#include "function_config.h"

#include "bsp_pwm.h"

/*******************************************************************************
 函数名称：    void bsp_PWMInit(void)
 功能描述：    MCPWM硬件初始化
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 其它说明：
 修改日期      版本号          修改人            修改内容
 *******************************************************************************/
void bsp_PWMInit(void)
{
    MCPWM_InitTypeDef MCPWM_InitStructure;

    MCPWM_StructInit(&MCPWM_InitStructure);

    MCPWM_InitStructure.CLK_DIV = 0;				    /* MCPWM时钟分频设置 */
    MCPWM_InitStructure.MCLK_EN = ENABLE;				/* 模块时钟开启 */
    MCPWM_InitStructure.IO_CMP_FLT_CLKDIV  = 12;        /* 急停事件(来自IO口或比较器信号)数字滤波器时间设置 */

    MCPWM_InitStructure.AUEN = MCPWM0_ALL_AUPDAT;		/*自动加载使能*/

    /* MCPWM0_CNT0	 第一组PWM设置*/

    MCPWM_InitStructure.BASE_CNT0_EN	= ENABLE;		/* 主计数器开始计数使能开关 */
    MCPWM_InitStructure.TH0				= PWM_PERIOD;			/* 计数周期设置即MCPWM输出周期*/

    MCPWM_InitStructure.MCPWM_WorkModeCH0 = MCPWM0_CENTRAL_PWM_MODE; /* MCPWM CH0工作模式：中心对齐PWM模式 */
    MCPWM_InitStructure.MCPWM_WorkModeCH1 = MCPWM0_CENTRAL_PWM_MODE; /* 通道工作模式设置，中心对齐或边沿对齐 */
    MCPWM_InitStructure.MCPWM_WorkModeCH2 = MCPWM0_CENTRAL_PWM_MODE;
    MCPWM_InitStructure.DeadTimeCH012N = DEADTIME;		/* 死区时间设置 */
    MCPWM_InitStructure.DeadTimeCH012P = DEADTIME;

    MCPWM_InitStructure.CMP_CTRL_CNT0  = DISABLE ;		/* CMP控制CNT0计数使能位 */
    MCPWM_InitStructure.EVT_CNT0_EN    = DISABLE ; 		/* MCPWM_CNT1外部触发使能位 */
    MCPWM_InitStructure.EVT0		       = DISABLE ;		/* 外部触发 */

    MCPWM_InitStructure.TR0_UP_INTV 	  = DISABLE;
    MCPWM_InitStructure.TR0_T0_UpdateEN = ENABLE ;		/*T0时刻更新使能*/
    MCPWM_InitStructure.TR0_T1_UpdateEN = DISABLE ;
    MCPWM_InitStructure.TR0_AEC 		    = DISABLE;		/*自动清除MCPWM0_EIF标志位*/
    //IMPORVE: 采样点配置
    MCPWM_InitStructure.TMR0 = (u16)(30 - PWM_PERIOD);	//3000 /* MCPWM_TMR0  设置采样点 */
    MCPWM_InitStructure.TMR1 = (u16)(PWM_PERIOD - 1);		/* MCPWM_TMR1 设置 */


#if (PRE_DRIVER_POLARITY == P_HIGH__N_LOW)                    /* CHxP 高有效， CHxN低电平有效 */
    MCPWM_InitStructure.CH0N_Polarity_INV = ENABLE;           /* CH0N通道输出极性设置 | 正常输出或取反输出*/
    MCPWM_InitStructure.CH0P_Polarity_INV = DISABLE;          /* CH0P通道输出极性设置 | 正常输出或取反输出 */
    MCPWM_InitStructure.CH1N_Polarity_INV = ENABLE;
    MCPWM_InitStructure.CH1P_Polarity_INV = DISABLE;
    MCPWM_InitStructure.CH2N_Polarity_INV = ENABLE;
    MCPWM_InitStructure.CH2P_Polarity_INV = DISABLE;

    MCPWM_InitStructure.Switch_CH0N_CH0P =  DISABLE;           /* 通道交换选择设置 | CH0P和CH0N是否选择信号交换 */
    MCPWM_InitStructure.Switch_CH1N_CH1P =  DISABLE;           /* 通道交换选择设置 */
    MCPWM_InitStructure.Switch_CH2N_CH2P =  DISABLE;           /* 通道交换选择设置 */

    /* 默认电平设置 默认电平输出不受MCPWM_IO01和MCPWM_IO23的 BIT0、BIT1、BIT8、BIT9、BIT6、BIT14
                                                     通道交换和极性控制的影响，直接控制通道输出 */
    MCPWM_InitStructure.CH0P_default_output = MCPWM0_LOW_LEVEL;
    MCPWM_InitStructure.CH0N_default_output = MCPWM0_HIGH_LEVEL;
    MCPWM_InitStructure.CH1P_default_output = MCPWM0_LOW_LEVEL;      /* CH1P对应引脚在空闲状态输出低电平 */
    MCPWM_InitStructure.CH1N_default_output = MCPWM0_HIGH_LEVEL;     /* CH1N对应引脚在空闲状态输出高电平 */
    MCPWM_InitStructure.CH2P_default_output = MCPWM0_LOW_LEVEL;
    MCPWM_InitStructure.CH2N_default_output = MCPWM0_HIGH_LEVEL;
#else
#if (PRE_DRIVER_POLARITY == P_HIGH__N_HIGH)                    /* CHxP 高有效， CHxN高电平有效 */
    MCPWM_InitStructure.CH0N_Polarity_INV = DISABLE;           /* CH0N通道输出极性设置 | 正常输出或取反输出*/
    MCPWM_InitStructure.CH0P_Polarity_INV = DISABLE;          /* CH0P通道输出极性设置 | 正常输出或取反输出 */
    MCPWM_InitStructure.CH1N_Polarity_INV = DISABLE;
    MCPWM_InitStructure.CH1P_Polarity_INV = DISABLE;
    MCPWM_InitStructure.CH2N_Polarity_INV = DISABLE;
    MCPWM_InitStructure.CH2P_Polarity_INV = DISABLE;

    MCPWM_InitStructure.Switch_CH0N_CH0P = DISABLE;           /* 通道交换选择设置 | CH0P和CH0N是否选择信号交换 */
    MCPWM_InitStructure.Switch_CH1N_CH1P = DISABLE;           /* 通道交换选择设置 */
    MCPWM_InitStructure.Switch_CH2N_CH2P = DISABLE;           /* 通道交换选择设置 */

    /* 默认电平设置 默认电平输出不受MCPWM_IO01和MCPWM_IO23的 BIT0、BIT1、BIT8、BIT9、BIT6、BIT14
                                                     通道交换和极性控制的影响，直接控制通道输出 */

    //TODO: 低功耗需要关闭下管预驱使能High to Low
    MCPWM_InitStructure.CH0P_default_output = MCPWM0_LOW_LEVEL;
    MCPWM_InitStructure.CH0N_default_output = MCPWM0_HIGH_LEVEL;//MCPWM0_LOW_LEVEL;//下管高电平执行短路制动  //;//
    MCPWM_InitStructure.CH1P_default_output = MCPWM0_LOW_LEVEL;      /* CH1P对应引脚在空闲状态输出低电平 */
    MCPWM_InitStructure.CH1N_default_output = MCPWM0_HIGH_LEVEL;//MCPWM0_LOW_LEVEL;//MCPWM0_LOW_LEVEL;//    /* CH1N对应引脚在空闲状态输出高电平 */
    MCPWM_InitStructure.CH2P_default_output = MCPWM0_LOW_LEVEL;
    MCPWM_InitStructure.CH2N_default_output = MCPWM0_HIGH_LEVEL;//MCPWM0_LOW_LEVEL;//MCPWM0_LOW_LEVEL;//
#endif
#endif


    MCPWM_InitStructure.T0_Update0_INT_EN = DISABLE;   /* T0更新事件 中断使能位 */
    MCPWM_InitStructure.T1_Update0_INT_EN = DISABLE ;  /* T1更新事件 中断使能位*/
    MCPWM_InitStructure.Update0_INT_EN = DISABLE;	   /* CNT0更新事件中断使能	双电阻不使用PWM中断  */

    MCPWM_InitStructure.CH0N_FAIL_EN = ENABLE ;
    MCPWM_InitStructure.CH0P_FAIL_EN = ENABLE ;
    MCPWM_InitStructure.CH1N_FAIL_EN = ENABLE ;
    MCPWM_InitStructure.CH1P_FAIL_EN = ENABLE ;
    MCPWM_InitStructure.CH2N_FAIL_EN = ENABLE ;
    MCPWM_InitStructure.CH2P_FAIL_EN = ENABLE ;

    //FAIL输入事件
    MCPWM_InitStructure.FAIL0_INPUT_EN	 = DISABLE ;//FAIL_0CAP
    MCPWM_InitStructure.FAIL0_INT_EN	 = DISABLE;
    MCPWM_InitStructure.FAIL0_Signal_Sel = MCPWM0_FAIL_SEL_CMP ;//FAIL_0CAP
    MCPWM_InitStructure.FAIL0_Polarity	 = MCPWM0_HIGH_LEVEL_ACTIVE;

    MCPWM_InitStructure.FAIL1_INPUT_EN	 = DISABLE ;//FAIL_1CAP，打开CAP1
    MCPWM_InitStructure.FAIL1_INT_EN	  = DISABLE;//fail中断
    MCPWM_InitStructure.FAIL1_Signal_Sel = MCPWM0_FAIL_SEL_CMP ;//FAIL_0CAP
    MCPWM_InitStructure.FAIL1_Polarity	 = MCPWM0_HIGH_LEVEL_ACTIVE;


    MCPWM_InitStructure.HALT_PRT0		 = ENABLE ;   /* 在接上仿真器debug程序时，暂停MCU运行时，选择各PWM通道正常输出调制信号
																	 还是输出默认电平，保护功率器件 ENABLE:正常输出 DISABLE:输出默认电平*/
    MCPWM_InitStructure.FAIL_0CAP		 = ENABLE ;   //FAIL01事件发生时 将MCPWM0_CNT0值存入MCPWM0_FCNT 使能

#ifdef MCPWM_SWAP_FUNCTION//内置预驱
    MCPWM0_PRT = 0x0000DEAD; /*enter password to unlock write protection */
    PWM_SWAP = 0x67;
#endif
    MCPWM_Init(&MCPWM_InitStructure);
}

/*******************************************************************************
 函数名称：    void bsp_PWMDebugOutput(void)
 功能描述：    PWM输出功能调试   输出50%占空比
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 其它说明：
 修改日期      版本号          修改人            修改内容
 *******************************************************************************/
void bsp_PWMDebugOutput(void)
{
    MCPWM0_TH00 = (int16_t)(0L - (PWM_PERIOD >> 1 ));
    MCPWM0_TH01 = (PWM_PERIOD >> 1 );
    MCPWM0_TH10 = (int16_t)(0L - (PWM_PERIOD >> 1 ));
    MCPWM0_TH11 = (PWM_PERIOD >> 1 );
    MCPWM0_TH20 = (int16_t)(0L - (PWM_PERIOD >> 1 ));
    MCPWM0_TH21 = (PWM_PERIOD >> 1 );

    PWMOutputs(ENABLE);
}

