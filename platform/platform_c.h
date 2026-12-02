#ifndef PLATFORM_C_H
#define PLATFORM_C_H

#include <stdint.h>

#ifdef PLATFORM_C_WITH_HAL
#include "stm32c0xx_hal.h"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

	void fault_assert(uint32_t line);
	void fault_unexpectedIrq(void);
	void fault_nmi(void);
	void fault_hardFault(const uint32_t* frame);

#ifdef PLATFORM_C_WITH_HAL
	extern TIM_HandleTypeDef htim17;
#endif

#ifdef __cplusplus
}
#endif

#endif
