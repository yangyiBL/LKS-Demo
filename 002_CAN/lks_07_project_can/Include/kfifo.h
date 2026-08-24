#ifndef K_FIFO_H
#define K_FIFO_H

#include <stdbool.h>
#include <stdint.h>


/*
 * kfifo环形链表缓冲区的定义，原理参考：
 * https://blog.csdn.net/linyt/article/details/53355355
 * 请将kfifo_init时使用的buffer size定义为2的n次方，否则将向下对齐造成RAM浪费。
 *
 * 在不使用操作系统的情况下，smp_mb smp_wmb smp_rmb保留为空，kfifo在单入单出
 * 的情况下数据是安全的。一般是在接收中断里向kfifo_put数据，在主循环或其它位置
 * 从kfifo_get数据。
 * 注意保证数据的单出，不能在主循环和其它中断同时kfifo_get。
*/

#ifndef smp_mb
    #define smp_mb()
#endif

#ifndef smp_wmb
    #define smp_wmb()
#endif

#ifndef smp_rmb
    #define smp_rmb()
#endif


struct kfifo {
    unsigned char *buffer;    /* the buffer holding the data */
    unsigned int size;        /* the size of the allocated buffer */
    unsigned int in;          /* data is added at offset (in % size) */
    unsigned int out;         /* data is extracted from off. (out % size) */
};

unsigned int kfifo_init(struct kfifo *fifo, 
                        unsigned char *buffer, unsigned int size);

unsigned int kfifo_put(struct kfifo *fifo,
                        unsigned char *buffer, unsigned int len);

unsigned int kfifo_get(struct kfifo *fifo,
                        unsigned char *buffer, unsigned int len);

void kfifo_clear(struct kfifo *fifo);
unsigned int kfifo_used(struct kfifo *fifo);
unsigned int kfifo_unused(struct kfifo *fifo);
    
extern struct kfifo g_kfifo;

#endif
