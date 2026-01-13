#include "sys_init.h"
#include "register.h"

void clock_init(void)
{
    // Enable HSE
    *(volatile unsigned int*)(RCC_BASE + 0x00) |= (1 << 16); // RCC_CR_HSEON
    while (!(*(volatile unsigned int*)(RCC_BASE + 0x00) & (1 << 17))); // 等待HSERDY

    // 1. Set 2 Flash LATENCY = 2
    (*(volatile unsigned *)(0x40022000)) |= 0x00000002;
    // 2. Set PRFTBE = 1
    (*(volatile unsigned *)(0x40022000)) |= 0x00000010;

    // Configure PLL
    *(volatile unsigned int*)(RCC_BASE + 0x04) |= (0b0111 << 18) | (1 << 16); // PLLMUL=9, PLLSRC=HSE
    *(volatile unsigned int*)(RCC_BASE + 0x00) |= (1 << 24); // RCC_CR_PLLON
    while (!(*(volatile unsigned int*)(RCC_BASE + 0x00) & (1 << 25))); // Wait PLLRDY
    
    // Set APB1 prescaler
    RCC_CFGR |= (0x4 << 8);

    // Switch system clock to PLL
    *(volatile unsigned int*)(RCC_BASE + 0x04) |= (1 << 1); // SW=PLL
    while (((*(volatile unsigned int*)(RCC_BASE + 0x04) >> 2) & 0x3) != 0x2); // 等待SWS=PLL
}

extern unsigned int __bss_start__;
extern unsigned int __bss_end__;
void zero_bss()
{
    unsigned char *start = (unsigned char *)&__bss_start__;
    unsigned char *end = (unsigned char *)&__bss_end__;

    for (unsigned char *p = start; p < end; p++)
    {
        *p = 0;
    }
}

extern unsigned int _sdata, _edata, _sidata;
void data_init(void) {
    unsigned int *data_ram_start = &_sdata;
    unsigned int *data_ram_end = &_edata;
    unsigned int *data_flash_src = &_sidata;
    unsigned int data_size = (char*)data_ram_end - (char*)data_ram_start;

    for (unsigned int i = 0; i < data_size; i++) {
        ((char*)data_ram_start)[i] = ((char*)data_flash_src)[i];
    }
}