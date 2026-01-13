rm -f wll_os.elf
rm -f wll_os.bin

# 使用arm-none-eabi工具链编译
arm-none-eabi-gcc -g -mcpu=cortex-m3 -mthumb -nostdlib -T stm32f103.ld -o wll_os.elf main.c usart.c sys_init.c


# 生成二进制文件
arm-none-eabi-objcopy -O binary wll_os.elf wll_os.bin