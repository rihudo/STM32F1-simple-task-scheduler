#include "register.h"
#include "sys_init.h"
#include "usart.h"

static struct I2C* i2c = (struct I2C*)I2C1_BASE;
static struct SYS_TIMER_REGISTER* sys_timer = (struct SYS_TIMER_REGISTER*)SYS_TIMER_BASE;

/* SysClk 为 72MHz */
void Delay_ms(unsigned int ms)
{
    /* 72MHz 下 1ms = 72000 个时钟周期，LOAD 写 72000-1 */
    sys_timer->STK_LOAD = 72000 - 1;
    sys_timer->STK_VAL = 0;

    /* CTRL: bit2=1 选 HCLK(72MHz)，bit1=0 不使能中断，bit0=1 使能计数 */
    sys_timer->STK_CTRL = 0x05;

    while (ms--) {
        /* bit16 是 COUNTFLAG，计数到 0 时硬件置 1；读 CTRL 后自动清零 */
        while (!(sys_timer->STK_CTRL & (1 << 16)));
    }

    sys_timer->STK_CTRL = 0x00;  /* 关闭 SysTick */
}

static void
start_sending_10addr(uint16_t addr, uint8_t is_read) //is_read 为0时候表示读取
{
    send_string("send addr 1\r\n");
    // 等待总线空闲 busy bit
    while (i2c->SR2 & (0b1 << 1));
    send_string("send addr 2\r\n");
    // 发送start
    i2c->CR1 |= 1 << 8;
    while (!(i2c->SR1 & 1)); // Wait for SB bit
    send_string("send addr 3\r\n");
    // 先发送地址的第一个字节
    uint8_t header = 0xF0 | ((addr & 0x300) >> 7);
    i2c->DR = header;

    // 等待地址首字节发送完成
    while (0 == (i2c->SR1 & 0b1 << 3)) {
        if (i2c->SR1 & (0b1 << 10)) {          // AF: 无应答
            send_string("No ACK from slave!\r\n");
            i2c->SR1 &= ~(0b1 << 10);          // 写0清AF
            i2c->CR1 |= (0b1 << 9);            // 发STOP结束本次传输
            return;
        }
    }
    send_string("send addr 4\r\n");
    // 发送地址第二个字节 同时清空ADDR10 bit
    i2c->DR = (uint8_t)(addr & 0xFF);

    // 等待地址第二个字节发送完成
    while (0 == (i2c->SR1 & 1 << 1));
    send_string("send addr 5\r\n");
    // 读取SR2的来清空ADDR bit
    i2c->SR2;

    if (0 == is_read)
    {
        // 发送repeat start
        i2c->CR1 |= 1 << 8;
        while (!(i2c->SR1 & 1)); // Wait for SB bit

        // 发送用于表示读取的地址
        header |= 0b1;
        i2c->DR = header;

        // 等待用于表示读取的地址发送完毕
        while (0 == (i2c->SR1 & 1 << 1));

        // 清空ACK:只接收一份数据,既收到到一份数据后发送nack
        i2c->CR1 &= ~(0b1 << 10);

        // 读取SR2的来清空ADDR bit
        i2c->SR2;
    }

    send_string("send addr 6\r\n");
}

static void
send_data(uint8_t data)
{
    // 等待写入缓冲区空闲 txe bit
    while (!(i2c->SR1 & (1 << 7)));

    // 写入数据
    i2c->DR = data;
}

static void
stop_sending()
{
    // 等待数据数据发送完毕 btf bit
    while (!(i2c->SR1 & (0b1 << 2)));

    // 产生stop
    i2c->CR1 |= 0b1 << 9;
}

void
reset_handler(void)
{
    clock_init();
    zero_bss();
    data_init();
    usart_init();

    /* 使能GPIO_B */
    RCC_APB2ENR |= 1 << 3;
    /* 使能I2C1 */
    RCC_APB1ENR |= 0b1 << 21;

    /* 初始化gpio */
    struct GPIO_REGISTER* gpiob = (struct GPIO_REGISTER*)GPIOB_BASE;
    gpiob->CRL |= (0b1111 << 4 * 6); // pb6 scl
    gpiob->CRL |= (0b1111 << 4 * 7); // pb7 sda

    /* 设置I2C_1 */
    // 告知所挂载总线的频率：36MHz
    i2c->CR2 = (i2c->CR2 & ~(0b111111)) | (0x24 << 0);
    // 设置波特率
        // 1. 设置标准模式(选这个) or 快速模式
    i2c->CCR &= ~(0b1 << 15);
        // 2. 设置波特率为100K: 36M / [(1 + 1) * CCR[11:0]] = 100K 所以CCR[11:0] = 180; 其中1 + 1表示的是高电平与低电平持续时间的比例
    i2c->CCR = ( (i2c->CCR & ~(0xFFF)) | 180 );
        // 3. 设置时钟电源边沿最大上升时间：TRISE=(最大允许上升时间 / T_PCLK1) + 1; TRISE=[1000ns / (1s/36M)] + 1 = 37
    i2c->TRISE = 37;

    // 启用时钟拉伸(默认)
    i2c->CR1 &= ~(0b1 << 7);

    // 使能i2c_1
    i2c->CR1 |= 0b1;


    uint8_t send_buf = 0;
    uint8_t read_buf = 0;
    send_string("Before send addr\r\n");
    while (1)
    {
        // 写一个数据
        start_sending_10addr(0b1110101010, 1);
        send_data(send_buf++);
        stop_sending();
        #if 1
        // 读一个数据
        start_sending_10addr(0b1110101010, 0);
        while (!(i2c->SR1 & (0b1 << 6)));
        read_buf = i2c->DR;
        i2c->CR1 |= 0b1 << 9;        // 直接发 STOP，不等 BTF
        // stop_sending();
        send_string("Master got: ");
        send_num(read_buf);
        send_string("\r\n");
#endif

        Delay_ms(1000);
    }
}

__attribute__((section(".isr_vector")))
void(* const vector_table[])(void) = {
    (void*)0x20005000, // MSP
    reset_handler
};