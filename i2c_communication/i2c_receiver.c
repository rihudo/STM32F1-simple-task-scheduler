#include "register.h"
#include "sys_init.h"
#include "usart.h"

static struct I2C* i2c = (struct I2C*)I2C1_BASE;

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
    // 启用时钟拉伸(默认)
    i2c->CR1 &= ~(0b1 << 7);

    // 告知所挂载总线的频率：36MHz
    i2c->CR2 = (i2c->CR2 & ~(0b111111)) | (0x24 << 0);

    // 设置自身的而地址
    i2c->OAR1 = (   (0b1 << 15) | // 10bit地址模式
                    (0b1 << 14) | // 必须被软件置1的保留位
                    (0b1110101010 & 0x3FF));  // 设置10位地址
                    
    // 使能i2c_1
    i2c->CR1 |= 0b1;

    // 使能ack
    i2c->CR1 |= 0b1 << 10;

    uint8_t read_buf = 0;
    send_string("OAR1="); send_num(i2c->OAR1);
    send_string(" CR1=");  send_num(i2c->CR1);
    send_string(" CR2=");  send_num(i2c->CR2);
    send_string("\r\n");
    while (1)
    {
        send_string("Waiting for address matching\r\n");
        // 等待地址匹配 & 清空ADDR bit
        while (!(i2c->SR1 & (0b1 << 1)));
        uint32_t sr2 = i2c->SR2;

        // 判断是主机发送
        if (0 == (sr2 & (0b1 << 2)))
        {
            /* 读取数据 */
            while (1)
            {
                // 检测新的地址匹配（重复起始后的读头 0xF7）
                if (i2c->SR1 & (0b1 << 1))
                {
                    uint32_t new_sr2 = i2c->SR2;   // 清 ADDR
                    if (new_sr2 & (0b1 << 2))
                    {
                        // TRA=1：读方向，发一个数据
                        i2c->DR = read_buf;
                        // 等 AF（主机 NACK）或 STOPF
                        while (1)
                        {
                            if (i2c->SR1 & (0b1 << 10))
                            {
                                i2c->SR1 &= ~(0b1 << 10);   // 清 AF
                                break;
                            }
                            if (i2c->SR1 & (0b1 << 4))
                            {
                                (void)i2c->SR1;
                                (void)i2c->CR1;
                                break;
                            }
                        }
                        break;   // 回到 while(1) 顶部等下一次地址
                    }
                    // TRA=0：新的写头，继续接收
                    continue;
                }
                // 等待RXNE bit
                if (i2c->SR1 & (0b1 << 6))
                {
                    read_buf = i2c->DR;
                    send_string("Slave got ");
                    send_num(read_buf);
                    send_string("\r\n");
                    continue;
                }

                // 检测事务是否已经结束：stopf bit
                if (i2c->SR1 & (0b1 << 4))
                {
                    // 清空stopf bit
                    i2c->SR1;
                    i2c->CR1 |= (1 << 0);
                    break;
                }
            }
        }
    }
}


__attribute__((section(".isr_vector")))
void(* const vector_table[])(void) = {
    (void*)0x20005000, // MSP
    reset_handler
};