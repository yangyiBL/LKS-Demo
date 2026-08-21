#ifndef __BSP_PWM_H__
#define __BSP_PWM_H__

#include "mc_type.h"

#define  LKS32MC033H6S8    1
#define  LKS32MC033H6Q8    2
#define  LKS32MC037        3
#define  LKS32MC034D       4
#define  LKS32MC035D       5
#define  LKS32MC037E
#define  LKS32MC037F       7


#define P_HIGH__N_HIGH                   0                 /* 预驱预动极性设置 上管高电平有效，下管高电平有效 */
#define P_HIGH__N_LOW                    1                 /* 预驱预动极性设置 上管高电平有效，下管低电平有效 */

//LKS32MC077EM8S8 真值表无需取反
#define  CHIP_PART_NUMBER              LKS32MC077EM8S8//      /* 芯片型号选择，选择不正确将影响芯片模块的初始化 */


#if ((CHIP_PART_NUMBER == LKS32MC077EM8S8) || (CHIP_PART_NUMBER == LKS32MC074D)||(CHIP_PART_NUMBER == LKS32MC076D)||(CHIP_PART_NUMBER == LKS32MC077D))
#define  MCPWM_SWAP_FUNCTION           1                    /*芯片是否内置预驱，若内置预驱改为取消注释，若无内置预驱请注释*/
#define  PRE_DRIVER_POLARITY           P_HIGH__N_HIGH     /* 预驱预动极性设置 上管高电平有效，下管高电平有效 */
#else

#define  PRE_DRIVER_POLARITY           P_HIGH__N_LOW      /* 预驱预动极性设置 上管高电平有效，下管低电平有效 */
#endif

void bsp_PWMInit(void);
void bsp_PWMDebugOutput(void);


#endif // 
