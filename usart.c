#include "usart.h"
#include "register.h"

/* PA9  ->  TXD
 * PA10 ->  RXD
 */
void usart_init()
{
    // Enable usart1 & GPIO-A
    RCC_APB2ENR |= USARTEN_BIT;
    RCC_APB2ENR |= IOPAEN_BIT;

    // Set txd(PA9 alternate function output push-pull)  adn rxd(PA10 default floating input)
    GPIOA_CRH |= (0xb << 4);

    // Enable usart1
    USART1_CR1 |= (1 << 13);
    USART1_CR1 |= (1 << 2);
    USART1_CR1 |= (1 << 3);

    // Set baud rate(115200)
    USART1_BRR = (0x27 << 4) | 0x1;
}

void send_string(const char* data)
{
    while (*data != '\0')
    {
        while (!(USART1_SR & (0x1 << 7))); // 等待发送缓冲区空
        USART1_DR = *data++;
    }
    while (!(USART1_SR & (0x1 << 7)));
}

void send_char(unsigned char ch)
{
    while (!(USART1_SR & (0x1 << 7))); // 等待发送缓冲区空
    USART1_DR = ch;
    while (!(USART1_SR & (0x1 << 7)));
}

static char num_str[16];
void send_num(unsigned num)
{
    if (0 == num)
    {
        send_char('0');
        return;
    }
    int idx = 0;
    while (num > 0)
    {
        num_str[idx++] = (char)(num % 10 + '0');
        num /= 10;
    }
    num_str[idx--] = '\0';
    int left_idx = 0;
    while (left_idx < idx)
    {
        char tmp = num_str[left_idx];
        num_str[left_idx] = num_str[idx];
        num_str[idx] = tmp;
        ++left_idx;
        --idx;
    }
    send_string(num_str);
}