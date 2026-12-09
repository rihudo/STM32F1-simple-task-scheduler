#ifndef __REGISTER_H__
#define __REGISTER_H__
/* 寄存器地址定义 */
#include <stdint.h>
#define RCC_BASE        0x40021000
#define GPIOC_BASE      0x40011000
#define GPIOB_BASE      0x40010C00
#define GPIOA_BASE      0x40010800
#define TIMER6_BASE     0x40001000
#define TIMER1_BASE     0x40012C00
#define USART1_BASE     0x40013800
#define DMA1_BASE       0x40020000
#define SYS_TIMER_BASE  0xE000E010
#define I2C1_BASE       0x40005400

struct SYS_TIMER_REGISTER
{
    volatile uint32_t STK_CTRL;
    volatile uint32_t STK_LOAD;
    volatile uint32_t STK_VAL;
    volatile uint32_t STK_CALIB;
};

/* Address of DMA1 */
#define DMA1_ISR        *((volatile unsigned int*)DMA1_BASE)
#define DMA1_IFCR       *((volatile unsigned int*)(DMA1_BASE + 0x04))
#define DMA1_CH4_CCR    *((volatile unsigned int*)(DMA1_BASE + 0x08 + 20 * (4 - 1)))
#define DMA1_CH4_CNDTR  *((volatile unsigned int*)(DMA1_BASE + 0x0c + 20 * (4 - 1)))
#define DMA1_CH4_CPAR   *((volatile unsigned int*)(DMA1_BASE + 0x10 + 20 * (4 - 1)))
#define DMA1_CH4_CMAR   *((volatile unsigned int*)(DMA1_BASE + 0x14 + 20 * (4 - 1)))

#define DMA1_CH5_CCR    *((volatile unsigned int*)(DMA1_BASE + 0x08 + 20 * (5 - 1)))
#define DMA1_CH5_CNDTR  *((volatile unsigned int*)(DMA1_BASE + 0x0c + 20 * (5 - 1)))
#define DMA1_CH5_CPAR   *((volatile unsigned int*)(DMA1_BASE + 0x10 + 20 * (5 - 1)))
#define DMA1_CH5_CMAR   *((volatile unsigned int*)(DMA1_BASE + 0x14 + 20 * (5 - 1)))

/* RCC寄存器 */
#define RCC_APB2ENR     *((volatile unsigned int*)(RCC_BASE + 0x18))
#define RCC_APB1ENR     *((volatile unsigned int*)(RCC_BASE + 0x1C))
#define RCC_CFGR        *((volatile unsigned int*)(RCC_BASE + 0x04))
#define RCC_APB1RSTR    *((volatile unsigned int*)(RCC_BASE + 0x10))
#define RCC_AHBENR      *((volatile unsigned int*)(RCC_BASE + 0x14))

struct GPIO_REGISTER
{
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
};

struct I2C
{
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
};

/* GPIOC寄存器 */
#define GPIOC_CRL       *((volatile unsigned int*)GPIOC_BASE)
#define GPIOC_CRH       *((volatile unsigned int*)(GPIOC_BASE + 0x04))
#define GPIOC_ODR       *((volatile unsigned int*)(GPIOC_BASE + 0x0C))
#define GPIOC_BSRR      *((volatile unsigned int*)(GPIOC_BASE + 0x10))

/* Address of register GPIOA */
#define GPIOA_CRL       *((volatile unsigned int*)GPIOA_BASE)
#define GPIOA_CRH       *((volatile unsigned int*)(GPIOA_BASE + 0x04))
#define GPIOA_ODR       *((volatile unsigned int*)(GPIOA_BASE + 0x0C))
#define GPIOA_BSRR      *((volatile unsigned int*)(GPIOA_BASE + 0x10))

/* Address of register GPIOB */
#define GPIOB_CRL       *((volatile unsigned int*)GPIOB_BASE)

/* Address of register of TIMER1 */
#define TIMER1_PSC      *((volatile unsigned short*)(TIMER1_BASE + 0x28))
#define TIMER1_ARR      *((volatile unsigned short*)(TIMER1_BASE + 0x2C))
#define TIMER1_RCR      *((volatile unsigned short*)(TIMER1_BASE + 0x30))
#define TIMER1_EGR      *((volatile unsigned short*)(TIMER1_BASE + 0x14))
#define TIMER1_DIER     *((volatile unsigned short*)(TIMER1_BASE + 0x0C))
#define TIMER1_SR       *((volatile unsigned short*)(TIMER1_BASE + 0x10))
#define TIMER1_CR1      *((volatile unsigned short*)(TIMER1_BASE))

/* Address of register of TIMER6 */
#define TIMER6_PSC      *((volatile unsigned short*)(TIMER6_BASE + 0x28))
#define TIMER6_ARR      *((volatile unsigned short*)(TIMER6_BASE + 0x2C))
#define TIMER6_DIER     *((volatile unsigned short*)(TIMER6_BASE + 0x0C))
#define TIMER6_SR       *((volatile unsigned short*)(TIMER6_BASE + 0x10))
#define TIMER6_EGR      *((volatile unsigned short*)(TIMER6_BASE + 0x14))
#define TIMER6_CNT      *((volatile unsigned short*)(TIMER6_BASE + 0x24))
#define TIMER6_CR1      *((volatile unsigned short*)(TIMER6_BASE))

#define NVIC_ISER0      *((volatile unsigned int*)0xE000E100) // 中断设置使能寄存器
#define NVIC_ISER1      *((volatile unsigned int*)0xE000E104) // 中断设置使能寄存器

// Address of register of usart1
#define USART1_BRR      *((volatile unsigned short*)(USART1_BASE + 0x08))
#define USART1_CR1      *((volatile unsigned short*)(USART1_BASE + 0x0C))
#define USART1_CR2      *((volatile unsigned short*)(USART1_BASE + 0x10))
#define USART1_CR3      *((volatile unsigned short*)(USART1_BASE + 0x14))
#define USART1_SR       *((volatile unsigned short*)(USART1_BASE))
#define USART1_DR       *((volatile unsigned short*)(0x40013800 + 0x04))

/* 位定义 */
#define IOPCEN_BIT      (1 << 4)    // GPIOC时钟使能位
#define IOPAEN_BIT      (1 << 2)
#define TIMER1_BIT      (1 << 11)
#define USARTEN_BIT     (1 << 14)
#define SPI1EN_BIT      (1 << 12)


#define SPI1_BASE   0x40013000
#define SPI1_CR1    *((volatile unsigned int*)(SPI1_BASE))
#define SPI1_CR2    *((volatile unsigned int*)(SPI1_BASE + 0x04))
#define SPI1_SR     *((volatile unsigned int*)(SPI1_BASE + 0x08))
#define SPI1_DR     *((volatile unsigned int*)(SPI1_BASE + 0x0c))

#define I2C_BASE    0x40005400
#define I2C_CR1     *((volatile unsigned int*)(I2C_BASE))
#define I2C_CR2     *((volatile unsigned int*)(I2C_BASE + 0x4))
#define I2C_CCR     *((volatile unsigned int*)(I2C_BASE + 0x1c))
#define I2C_TRISE   *((volatile unsigned int*)(I2C_BASE + 0x20))
#define I2C_SR1     *((volatile unsigned int*)(I2C_BASE + 0x14))
#define I2C_SR2     *((volatile unsigned int*)(I2C_BASE + 0x18))
#define I2C_DR      *((volatile unsigned int*)(I2C_BASE + 0x10))

/* systick register */
#define SYST_CSR    *((volatile unsigned int*)0xE000E010)
#define SYST_RVR    *((volatile unsigned int*)0xE000E014)
#define SYST_CVR    *((volatile unsigned int*)0xE000E018)
#define SYST_CALIB  *((volatile unsigned int*)0xE000E01C)

/* interrupt register */
#define ICSR *((volatile unsigned int*)0xE000ED04) 
#define SHPR3 *((volatile unsigned int*)0xE000ED20)

#define SYSTICK_CTRL   (*(volatile unsigned int *)0xE000E010)
#define SYSTICK_LOAD   (*(volatile unsigned int *)0xE000E014)
#define SYSTICK_VAL    (*(volatile unsigned int *)0xE000E018)
#endif