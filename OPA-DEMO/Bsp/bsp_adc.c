/* Includes ------------------------------------------------------------------*/
#include "bsp_config.h"
#include "hardware_config.h"
#include "function_config.h"

#include "bsp_adc.h"


//TDO: NTC与母线电压软件定时触发采样


/*******************************************************************************
 函数名称：    void bsp_PGAInit(void)
 功能描述：    PGA初始化
 操作的表：    无
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 多任务访问:   该函数涉及全局表项操作，不可重入
 其它说明：    10毫欧采样电阻
 修改日期      版本号          修改人            修改内容
 *******************************************************************************/
void bsp_PGAInit(void)
{
    OPA_InitTypeDef OPA_InitStruct;

    OPA_StructInit(&OPA_InitStruct);

    OPA_InitStruct.OPA_IT		= PHASE_CURRENT_OPA_IT;			/*opa偏置电流调节*/
    OPA_InitStruct.OPA_CLEna	= ENABLE;			/*使能OPA*/

    OPA_InitStruct.OPA_Gain		= PHASE_CURRENT_OPA_GIAN;

    OPA_Init(OPA0, &OPA_InitStruct);
    OPA_Init(OPA1, &OPA_InitStruct);
    OPA_Init(OPA2, &OPA_InitStruct);
    OPA_Init(OPA3, &OPA_InitStruct);
}


/*******************************************************************************
 函数名称：    void ADC_NormalModeCFG(void)
 功能描述：    ADC正常工作模式通道配置
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 其它说明：
 修改日期      版本号          修改人            修改内容
 *******************************************************************************/
void ADC_NormalModeCFG(void)
{

}


/*******************************************************************************
 函数名称：    void bsp_AdcConfigChannel(void)
 功能描述：    ADC采样通道配置
 操作的表：    无
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 多任务访问:   该函数涉及全局表项操作，不可重入
 其它说明：    双电阻 + 双霍尔 一段采样
 修改日期      版本号          修改人            修改内容
 *******************************************************************************/
void bsp_AdcConfigChannel(void)
{
    ADC_CHN_GAIN_CFG(ADC0, CHN0, ADC0_CURRETN_A_CHANNEL, ADC_GAIN3V6);
    ADC_CHN_GAIN_CFG(ADC0, CHN1, ADC0_CURRETN_B_CHANNEL, ADC_GAIN3V6);
}


/*******************************************************************************
 函数名称：    void bsp_Adc0Init(void)
 功能描述：    ADC0硬件初始化
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 其它说明：    TWO RSHUT OPA2IN~IP OPA3IN~IP  HALL1~2=>ADC0_CH10~11
 修改日期      版本号          修改人            修改内容
 *******************************************************************************/
void bsp_Adc0Init(void)
{
    ADC_InitTypeDef ADC_InitStructure;

    //ADC0设置
    ADC_StructInit(&ADC_InitStructure);
    ADC_InitStructure.RE         = 0;                   // DMA请求使能
    ADC_InitStructure.DATA_ALIGN = DISABLE;             // DAT右对齐使能
    ADC_InitStructure.CSMP       = DISABLE;             // 连续采样使能
    ADC_InitStructure.TCNT       = 0;                   // 触发一次采样所需的事件数 0：表示需要发生 1 次事件才能触发一次采样  8KHZ
    //                          1：表示需要发生 2 次事件才能触发一次采样  16KHZ
    ADC_InitStructure.TROVS      = DISABLE;             // 手动触发过采样使能，开启后一次采样需要多次触发
    ADC_InitStructure.OVSR       = 0;                   // 过采样率

    ADC_InitStructure.TRIG       = ADC_TRIG_MCPWM0_T0;  // 触发信号
    ADC_InitStructure.NSMP       = 0;                    // 0:单段采样， 1:两段采样
    ADC_InitStructure.IE		 = ADC_SF1_IE;         // 第一段常规采样完成中断使能
    ADC_InitStructure.S1         = 2;                   // 第一段常规采样次数
    ADC_InitStructure.S2         = 0;                   // 第二段常规采样次数
    ADC_InitStructure.IS1        = 0;                   // 空闲采样次数

    ADC_InitStructure.LTH        = 0;                   // ADC 模拟看门狗 0 下阈值
    ADC_InitStructure.HTH        = 0;                   // ADC 模拟看门狗 0 上阈值
    ADC_InitStructure.GEN        = DISABLE;             // ADC 模拟看门狗 0 对应使能位
    ADC_Init(ADC0, &ADC_InitStructure);

    ADC_ClearIRQFlag(ADC0, ADC_ALL_IF);//清除所有中断标志位

    bsp_AdcConfigChannel();

    ADC0_STATE_RESET();  //复位一下
}

