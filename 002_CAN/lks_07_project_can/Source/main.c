/*******************************************************************************
 * 版权所有 (C)2015, LINKO SEMICONDUCTOR Co.ltd
 *
 * 文件名称： Main.c
 * 文件标识：
 * 内容摘要： 工程主代码
 * 其它说明： 无
 * 当前版本： V 1.0
 * 作    者： Howlet Li
 * 完成日期： 2020年8月5日
 *
 * 修改记录1：
 * 修改日期：2020年8月16日
 * 版 本 号：V 1.0
 * 修 改 人：Howlet Li
 * 修改内容：创建
 *
 *******************************************************************************/
#include "hardware_init.h"
#include "kfifo.h"
#include "rtt_debug.h"
#include <string.h>

#if (KFIFO_ENABLE == 1)
#define KFIFO_SIZE  1024
u8 kfifo_buf[KFIFO_SIZE] = {0x00};
#endif

void Hardware_init(void);
/*******************************************************************************
 函数名称：    int main(void)
 功能描述：    主程序入口
 输入参数：    无
 输出参数：    无
 返 回 值：    无
 其它说明：    实验使用LKS32MC071芯片的P0.6(CAN_RX)和P0.7(CAN_TX)，配置CAN波特率为
               500K，在主循环发送8字节数据，帧地址为0x234，标准帧，数据帧。
							 
               CAN接收数据在CAN接收中断内对CAN帧进行解析，解析数据存储在can_par内。						
 修改日期      版本号          修改人            修改内容
 -----------------------------------------------------------------------------
2023/02/13      V1.0         HuangMG             创建
 *******************************************************************************/
u8 msgs[10][8] = {
        {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, },
        {0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, },
        {0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, 0x33, },
        {0x44, 0x44, 0x44, 0x44, 0x44, 0x44, 0x44, 0x44, },
        {0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, 0x55, },
        {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x66, },
        {0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, },
        {0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, 0x88, },
        {0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, },
        {0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, },
    };

void test_slow_send(void);
void test_fast_send(void);
void test_stb_send_one(void);
void test_stb_send_all(void);
    
void print_recv_data(CANRxMsg *param);

#define TEST_CASE   1
    
int main(void)
{
    PRINTF("start lks_07x_can project.\r\n");
#if (KFIFO_ENABLE == 1)
    kfifo_init(&g_kfifo, kfifo_buf, KFIFO_SIZE);
#endif
    
    Hardware_init(); /* 硬件初始化*/
    while (1)
    {
#if (TEST_CASE == 0)
        
#elif (TEST_CASE == 1)
        test_slow_send();
#elif (TEST_CASE == 2)
        test_fast_send();
#elif (TEST_CASE == 3)
        test_stb_send_one();
#elif (TEST_CASE == 4)
        test_stb_send_all();
#endif
        
#if (KFIFO_ENABLE == 1)
        CANRxMsg rx_msg;
        while (kfifo_used(&g_kfifo) >= CANRXMSG_HEADLEN)
        {
            kfifo_get(&g_kfifo, (u8*)&rx_msg, CANRXMSG_HEADLEN);
            if (kfifo_used(&g_kfifo) >= rx_msg.len)
            {
                kfifo_get(&g_kfifo, rx_msg.buf, rx_msg.len);
                print_recv_data(&rx_msg);
            }
        }
#else
        if (g_rxMsg.valid)
        {
            print_recv_data(&g_rxMsg);
            g_rxMsg.valid = 0;
        }
#endif
        SoftDelay(0xFFFF);
    }
}

/*
* 慢速发送测试
*/
void test_slow_send(void)
{
    int i = 0;
    CANTxMsg tx_msg = {0};

    for (i = 0; i < 10; i++)
    {
        tx_msg.id = i + 1;
        tx_msg.ide = 0;
        tx_msg.rtr = 0;
        
        tx_msg.buf = msgs[i];
        tx_msg.len = 8;
        tx_msg.tbsel = TBSel_PTB;
        
        CAN_Send(&tx_msg);
        SoftDelay(0xFFFFF);
    }
}

/*
* 快速发送测试
*/
void test_fast_send(void)
{
    int i = 0;
    int cnt = 0;
    CanSendRet ret;
    CANTxMsg tx_msg = {0};

    for (i = 0; i < 10; i++)
    {
        tx_msg.id = i + 1;
        tx_msg.ide = 0;
        tx_msg.rtr = 0;
        
        tx_msg.buf = msgs[i];
        tx_msg.len = 8;
        tx_msg.tbsel = TBSel_PTB;
        
        while (cnt++ < 0xFFFF)
        {
            ret = CAN_Send(&tx_msg);
            if (ret == CanSend_NotIdle)
            {
                SoftDelay(0xFF);
            }
            else
            {
                break;
            }
        }
    }
}

/*
* 快速发送测试，使用STB
* 每添加一帧，立即触发发送
*/
void test_stb_send_one(void)
{
    int i = 0;
    int cnt = 0;
    CanSendRet ret;
    CANTxMsg tx_msg = {0};
    
    CAN_SetSTBMode(STB_FIFOMode);       // FIFO模式缓冲区
    
    for (i = 0; i < 10; i++)
    {
        tx_msg.id = i + 1;
        tx_msg.ide = 0;
        tx_msg.rtr = 0;
        
        tx_msg.buf = msgs[i];
        tx_msg.len = 8;
        tx_msg.tbsel = TBSel_STB;
        
        while (cnt++ < 0xFFFF)
        {
            ret = CAN_Send(&tx_msg);
            if (ret == CanSend_STBFull)
            {
                SoftDelay(0xFF);
            }
            else
            {
                CAN_Send_Trig(STB_TransAll);
                break;
            }
        }
    }
}

/*
* 快速发送测试，使用STB
* 先添加发送列表到缓冲区，最后统一发送
*/
void test_stb_send_all(void)
{
    int i = 0;
    CanSendRet ret;
    CANTxMsg tx_msg = {0};
    
    CAN_SetSTBMode(STB_FIFOMode);       // FIFO模式缓冲区
    
    while (i < 10)
    {
        tx_msg.id = i + 1;
        tx_msg.ide = 0;
        tx_msg.rtr = 0;
        
        tx_msg.buf = msgs[i];
        tx_msg.len = 8;
        tx_msg.tbsel = TBSel_STB;
        
        ret = CAN_Send(&tx_msg);
        if (ret == CanSend_STBFull)
        {
            // 缓冲区满，无法再添加，先发出去
            CAN_Send_Trig(STB_TransAll);
            SoftDelay(0xFFFF);
        }
        else
        {
            // 成功添加一帧，i++
            i++;
        }
    }
    
    CAN_Send_Trig(STB_TransAll);
}

void print_recv_data(CANRxMsg *param)
{
    static char s[100] = {0};
    static char c[4] = {0};
    s[0] = 0;
    for (int i = 0; i < param->len; i++)
    {
        snprintf(c, 4, "%02X ", param->buf[i]);
        strcat(s, c);
    }
    
    PRINTF("id:0x%08X, ide:%u, rtr:%u, dlc:%u, ", param->id, param->ide, param->rtr, param->len);
    PRINTF("RX:%s\r\n", s);
}

/************************ (C) COPYRIGHT LINKO SEMICONDUCTOR **********************/
/* ------------------------------END OF FILE------------------------------------ */



