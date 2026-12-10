#include "register.h"
#include "sys_init.h"
#include "spi_register.h"
#include "usart.h"

static struct SPI_REGISTER* spi_reg = (struct SPI_REGISTER*)SPI1_BASE;
static struct GPIO_REGISTER* gpioa = (struct GPIO_REGISTER*)GPIOA_BASE;

/* 使用spi1 */
void reset_handler(void)
{
    /* 进行系统初始化 */
    clock_init();
    zero_bss();
    data_init();
    usart_init();

    /* 初始化spi1相关gpio引脚 */
    // 使能gpioa时钟
    RCC_APB2ENR |= IOPAEN_BIT;
    // PA4-NSS 设置为浮空输入
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (4 * 4))) | (0b0100 << (4 * 4));
    // PA5-SCK 设置为浮空输入
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (5 * 4))) | (0b0100 << (5 * 4));
    // PA6-MISO 设置为复用推挽输出
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (6 * 4))) | (0b1011 << (6 * 4));
    // PA7-MOSI 设置为浮空输入
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (7 * 4))) | (0b0100 << (7 * 4));

    /* 进行SPI相关配置 */
    // 使能SPI1时钟
    RCC_APB2ENR |= SPI1EN_BIT;

    // 设置自身为从机模式
    spi_reg->SPI_CR1 &= ~(0b1 << 2);

    // 将片选信号设置为软件管理，并设置为0
    spi_reg->SPI_CR1 |=  (1 << 8);   // SSM = 1，软件 NSS 管理
    spi_reg->SPI_CR1 &= ~(1 << 9);   // SSI = 0 → 内部 NSS 低 → 从机一直选中

    // 设置波特率
    spi_reg->SPI_CR1 = (spi_reg->SPI_CR1 & ~(0b111 << 3)) | (0b111 << 3);

    // 设置时钟极性与相位: 空闲时为低电平, 在上升沿抓取数据
    spi_reg->SPI_CR1 &= ~(0b11 << 0);

    // 设置数据格式: LSB优先, 长度为16
    spi_reg->SPI_CR1 |= 0b1 << 7;
    spi_reg->SPI_CR1 |= 0b1 << 11;
    
    // 使能中断
    // spi_reg->SPI_CR2 |= 0b1 << 6;
    // NVIC_ISER1 |= (0b1 << (35 - 32));

    // 使能SPI
    spi_reg->SPI_CR1 |= 0b1 << 6;

    uint16_t buf = 0;
    send_string("Start spi receive\r\n");
    while (1)
    {
        // 等待数据
        while (!(spi_reg->SPI_SR & (0b1 << 0)));
        // 读取数据
        buf = spi_reg->SPI_DR & 0xFFFF;
        
        send_string("receved ");
        send_num(buf);
        send_string("\r\n");

        // 发送数据
        while (!(spi_reg->SPI_SR & (0b1 << 1)));
        spi_reg->SPI_DR = buf;
    }
}

void spi_isr(void)
{
    if (spi_reg->SPI_SR & (0b1 << 0))
    {
        uint16_t data = *(volatile uint16_t*)&spi_reg->SPI_DR;
        send_string("I got ");
        send_num(data);
        send_string("\r\n");
    }
}

__attribute__((section(".isr_vector")))
void (* const vector_table[])(void) = {
    (void*)0x20005000,
    reset_handler
    // [35 + 16] = spi_isr
};