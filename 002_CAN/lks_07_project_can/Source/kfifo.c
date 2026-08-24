#include "kfifo.h"


struct kfifo g_kfifo;

#define min(a, b) (((a) < (b)) ? (a) : (b))
#if 0
static inline uint32_t roundup_power_of_2(uint32_t a)
{
    if (a == 0)
        return 0;
 
    uint32_t position = 0;
    for (int i = a; i != 0; i >>= 1)
        position++;
 
    return (uint32_t)(1 << position);
}
#endif
static inline uint32_t rounddown_power_of_2(uint32_t a)
{
    if (a == 0)
        return 0;
    
    uint32_t position = 0;
    uint32_t temp = a;
    
    // 计算最高位1的位置
    while (temp != 0) {
        position++;
        temp >>= 1;
    }
    
    // 返回2的(position-1)次幂
    return (uint32_t)(1 << (position - 1));
}

static inline void byteloop_cpy(unsigned char *dst, unsigned char *src, unsigned int l)
{
    while (l--)
    {
        *dst++ = *src++;
    }
}

unsigned int kfifo_init(struct kfifo *fifo, 
                        unsigned char *buffer, unsigned int size)
{
    // 这里不使用malloc，size向下匹配，避免数组访问越界
	size = rounddown_power_of_2(size);

	fifo->size = size;
	fifo->buffer = buffer;
    fifo->in = 0;
	fifo->out = 0;

	return 0;    
}

unsigned int kfifo_put(struct kfifo *fifo,
                       unsigned char *buffer, unsigned int len)
{
    unsigned int l;
 
    // len = min(len, fifo->size - fifo->in + fifo->out);
    /* reurn if space is not enough */
    if (len > (fifo->size - fifo->in + fifo->out))
    {
        return 0;
    }
 
    /*
     * Ensure that we sample the fifo->out index -before- we
     * start putting bytes into the kfifo.
     */
    smp_mb();
 
    /* first put the data starting from fifo->in to buffer end */
    l = min(len, fifo->size - (fifo->in & (fifo->size - 1)));
    byteloop_cpy(fifo->buffer + (fifo->in & (fifo->size - 1)), buffer, l);
 
    /* then put the rest (if any) at the beginning of the buffer */
    byteloop_cpy(fifo->buffer, buffer + l, len - l);
 
    /*
     * Ensure that we add the bytes to the kfifo -before-
     * we update the fifo->in index.
     */
    smp_wmb();
 
    fifo->in += len;
 
    return len;
}

unsigned int kfifo_get(struct kfifo *fifo,
                       unsigned char *buffer, unsigned int len)
{
    unsigned int l;
 
    len = min(len, fifo->in - fifo->out);
 
    /*
     * Ensure that we sample the fifo->in index -before- we
     * start removing bytes from the kfifo.
     */
    smp_rmb();
 
    /* first get the data from fifo->out until the end of the buffer */
    l = min(len, fifo->size - (fifo->out & (fifo->size - 1)));
    byteloop_cpy(buffer, fifo->buffer + (fifo->out & (fifo->size - 1)), l);
 
    /* then get the rest (if any) from the beginning of the buffer */
    byteloop_cpy(buffer + l, fifo->buffer, len - l);
 
    /*
     * Ensure that we remove the bytes from the kfifo -before-
     * we update the fifo->out index.
     */
    smp_mb();
 
    fifo->out += len;
 
    return len;
}

void kfifo_clear(struct kfifo *fifo)
{
    fifo->in = 0;
    fifo->out = 0;
}

unsigned int kfifo_used(struct kfifo *fifo)
{
    return fifo->in - fifo->out;
}

unsigned int kfifo_unused(struct kfifo *fifo)
{
    return fifo->size - (fifo->in - fifo->out);
}
