#include "register.h"
#include "usart.h"
#include "sys_init.h"

#define TASK_STACK_SIZE 512
#define MAX_TASK_NUM    8

typedef struct
{
    unsigned* stack;
    void (*task_func)(void);
} TCB;

static unsigned task_count = 0;
static volatile unsigned cur_idx = 0xFFFFFFFF;
static volatile unsigned next_idx = 42;
static unsigned task_stack[MAX_TASK_NUM][TASK_STACK_SIZE / 4];
static TCB task_table[MAX_TASK_NUM];
static volatile unsigned clock_count = 0;

void task_exit_handler(void)
{
    send_string("ERROR: Task should never return!\r\n");
    while(1);
}

void os_init_task_stack(TCB* tcb)
{
    unsigned *stack = tcb->stack;
    stack = (unsigned*)((unsigned)stack & ~0x7);

    // Initialize a stack frame to simulate the stack for exception return
    *(--stack) = (unsigned)4242424242;   // xPSR
    *(--stack) = (unsigned)0x01000000;   // xPSR
    *(--stack) = (unsigned)tcb->task_func; // PC
    *(--stack) = (unsigned)task_exit_handler;   // LR
    *(--stack) = (unsigned)0x12121212;   // R12
    *(--stack) = (unsigned)0x03030303;   // R3
    *(--stack) = (unsigned)0x02020202;   // R2
    *(--stack) = (unsigned)0x01010101;   // R1
    *(--stack) = (unsigned)0x00000000;   // R0
    
    *(--stack) = (unsigned)0x11111111;   // R11
    *(--stack) = (unsigned)0x10101010;   // R10
    *(--stack) = (unsigned)0x09090909;   // R9
    *(--stack) = (unsigned)0x08080808;   // R8
    *(--stack) = (unsigned)0x07070707;   // R7
    *(--stack) = (unsigned)0x06060606;   // R6
    *(--stack) = (unsigned)0x05050505;   // R5
    *(--stack) = (unsigned)0x04040404;   // R4
    
    tcb->stack = stack;
}

void os_create_task(void (*task_func)(void))
{
    if (task_count >= MAX_TASK_NUM)
        return;

    task_table[task_count].task_func = task_func;
    task_table[task_count].stack = (unsigned*)((unsigned)task_stack[task_count] + TASK_STACK_SIZE);
    
    os_init_task_stack(&task_table[task_count]);

    ++task_count;
}

void __attribute__((naked)) pendsv_isr()
{
    __asm volatile(
        "CPSID   I                   \n"  // Disable interrupt
        
        "MRS     R0, PSP             \n"  // R0 = PSP   
        
        // If it's first time calling pendsv_isr, we don't nee to save context
        "LDR     R1, =cur_idx        \n"
        "LDR     R2, [R1]            \n"
        "CMP     R2, #0xFFFFFFFF     \n"
        "BEQ     restore_next_ctx    \n"
        
        // Save context of current task
        "STMDB   R0!, {R4-R11}       \n"
        
        // Update stask of current task
        "LDR     R3, =task_table     \n"
        "LSL     R2, R2, #3          \n"  // cur_idx * 8 (Size of TCB)
        "ADD     R3, R3, R2          \n"
        "STR     R0, [R3]            \n"
        
    "restore_next_ctx:               \n"
        // cur_idx = next_idx
        "LDR     R1, =next_idx       \n"
        "LDR     R2, [R1]            \n"
        "LDR     R1, =cur_idx        \n"
        "STR     R2, [R1]            \n"
        
        // Get stack of new task. Save to R0
        "LDR     R3, =task_table     \n"
        "LSL     R2, R2, #3          \n"  // next_idx * 8 (size of tcb)
        "ADD     R3, R3, R2          \n"
        "LDR     R0, [R3]            \n"
        
        // Resotre R4-R11 of new task
        "LDMIA   R0!, {R4-R11}       \n"
        // Update PSP to stask of new task
        "MSR     PSP, R0             \n"
        
        "ORR     LR, LR, #0x04       \n"  // Confirm use PSP to return from interrupt
        "CPSIE   I                   \n"  // Enable interrupt
        "BX      LR                  \n"  // Return and perform new task
    );
}

void os_init()
{
    // Use PSP in thread mode
    __asm volatile(
        // "MOV R0, #0x0       \n"
        // "MSR PSP, R0        \n"
        // "ISB                \n"
        "MOV R0, #0x02      \n"
        "MSR CONTROL, R0    \n"
        "ISB"
    );

    // Initialize systick
    SYST_RVR = 72000 * 10 - 1; // 10ms
    SYST_CVR = 0;
    SYST_CSR |= (1 << 0) | (1 << 2) | (1 << 1);

    // Set pendsv isr priority to lowest
    SHPR3 |= (0xff << 16);

}

#define PEND_SV (ICSR |= 1 << 28);
void __attribute__((interrupt)) systick_isr()
{
    ++clock_count;
    // switch task
    if (task_count > 1)
    {
        // You can replace this piece of code with your own task scheduler
        next_idx = (cur_idx + 1) % task_count;
        PEND_SV
    }
}
/*---------------------------- Task demo-----------------------------------------*/
void blink_LED(volatile unsigned int* RCC_APBENR_REGISTER, unsigned GPIO_ENABLE_BIT,
    volatile unsigned* CHR_CRL, unsigned OUTPUT_BIT, volatile unsigned* ODR)
{
    // Enable GPIO clock
    *RCC_APBENR_REGISTER |= GPIO_ENABLE_BIT;

    // Configure GPIO port: output push-pull
    *CHR_CRL |= OUTPUT_BIT;

    // First set GPIO port to high level
    *ODR |= 1 << 13;

    static unsigned tmp_count = 0;
    while (1)
    {
        if (clock_count - tmp_count >= 100)
        {
            tmp_count = clock_count;
            *ODR ^= 1 << 13;
        }
    }
}

void blink_pc13()
{
    blink_LED(&RCC_APB2ENR, IOPCEN_BIT, &GPIOC_CRH, 0x03 << 20, &GPIOC_ODR);
}

void print_task1()
{
    static unsigned tmp_count = 0;
    while (1)
    {
        if (clock_count - tmp_count >= 200)
        {
            tmp_count = clock_count;
            send_string("task1\n\r");
        }
    }
}

void print_task2()
{
    static unsigned tmp_count = 0;
    while (1)
    {
        if (clock_count - tmp_count >= 400)
        {
            tmp_count = clock_count;
            send_string("task2\n\r");
        }
    }
}

/*----------------------------End Task demo-----------------------------------------*/

void main()
{
    clock_init();
    zero_bss();
    data_init();
    usart_init();
    // You can create your task here.
    os_create_task(print_task1);
    os_create_task(print_task2);
    os_create_task(blink_pc13);

    os_init();
    while (1);
}

void hard_fault_handler(void)
{
    send_string("Hard fault\r\n");
    while(1);
}

__attribute__((section(".isr_vector")))
void(* const vector_table[])(void) = {
    (void*)0x20005000, // MSP
    main,
    [3] = hard_fault_handler,
    [14] = pendsv_isr,
    [15] = systick_isr
};