#ifndef __USART_H__
#define __USART_H__

void usart_init();

void send_string(const char* data);

void send_char(unsigned char ch);

void send_num(unsigned num);

#endif