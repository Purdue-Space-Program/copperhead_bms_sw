#define PLATFORM_C_WITH_HAL
#include "platform_c.h"

void TIM17_IRQHandler(void);
void NMI_Handler(void);
void HardFault_Handler(void);

void TIM17_IRQHandler(void)
{
	HAL_TIM_IRQHandler(&htim17);
}

void NMI_Handler(void)
{
	fault_nmi();
}

__attribute__((naked)) void HardFault_Handler(void)
{
	__asm volatile("movs r0, #4\n"
	               "mov r1, lr\n"
	               "tst r0, r1\n"
	               "beq 1f\n"
	               "mrs r0, psp\n"
	               "b 2f\n"
	               "1:\n"
	               "mrs r0, msp\n"
	               "2:\n"
	               "ldr r1, =fault_hardFault\n"
	               "bx r1\n");
}
