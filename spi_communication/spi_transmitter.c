#include "usart.h"
#include "register.h"
#include "sys_init.h"
#include "spi_register.h"

static struct SPI_REGISTER* spi_reg = (struct SPI_REGISTER*)SPI1_BASE;
static struct SYS_TIMER_REGISTER* sys_timer = (struct SYS_TIMER_REGISTER*)SYS_TIMER_BASE;
static struct GPIO_REGISTER* gpioa = (struct GPIO_REGISTER*)GPIOA_BASE;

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

    // PA4-NSS 设置为推挽输出, 并拉高
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (4 * 4))) | (0b0011 << (4 * 4));
    gpioa->BSRR = 0b1 << 4;
    // PA5-SCK 设置复用推挽输出
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (5 * 4))) | (0b1011 << (5 * 4));
    // PA6-MISO 设置浮空输入
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (6 * 4))) | (0b0100 << (6 * 4));
    // PA7-MOSI 设置复用推挽输出
    gpioa->CRL = (gpioa->CRL & ~(0b1111 << (7 * 4))) | (0b1011 << (7 * 4));

    /* 进行SPI相关配置 */
    // 使能SPI1时钟
    RCC_APB2ENR |= SPI1EN_BIT;

    // 将自身设置为从机主机模式
    spi_reg->SPI_CR1 |= 0b1 << 2;

    // 将片选信号设置为软件管理，并设置为1
    spi_reg->SPI_CR1 |= 0b11 << 8;

    // 设置波特率
    spi_reg->SPI_CR1 = (spi_reg->SPI_CR1 & ~(0b111 << 3)) | (0b111 << 3);

    // 设置时钟极性与相位: 空闲时为低电平, 在上升沿抓取数据
    spi_reg->SPI_CR1 &= ~(0b11 << 0);

    // 设置数据格式: LSB优先, 长度为16
    spi_reg->SPI_CR1 |= 0b1 << 7;
    spi_reg->SPI_CR1 |= 0b1 << 11;

    // 使能SPI
    spi_reg->SPI_CR1 |= 0b1 << 6;

    uint16_t send_buf = 0;
    send_string("Start spi transmit\r\n");
    // 拉低片选
    gpioa->BSRR = 0b1 << (4 + 16);
    while (1)
    {
        /* 发送数据 */
        // 发送
        while (!(spi_reg->SPI_SR & 0b1 << 1));
        spi_reg->SPI_DR = send_buf;
        
        // 读数据
        while (!(spi_reg->SPI_SR & (0b1 << 0)));
        uint16_t valid_data = spi_reg->SPI_DR & 0xFFFF;
        send_string("I got ");
        send_num(valid_data);
        send_string("\r\n");

        ++send_buf;
        Delay_ms(1000);
    }
    // 等待发送完成
    while (spi_reg->SPI_SR & (0b1 << 7));
    // 拉高片选
    gpioa->BSRR = 0b1 << 4;
}

__attribute__((section(".isr_vector")))
void (* const vector_table[])(void) = {
    (void*)0x20005000,
    reset_handler
};