#define PLATFORM_C_WITH_HAL
#include "platform_c.h"

#define TIM17_COUNTER_HZ 1000000U
#define TIM17_PERIOD 999U

TIM_HandleTypeDef htim17;

HAL_StatusTypeDef HAL_InitTick(uint32_t TickPriority)
{
	if (TickPriority >= (1UL << __NVIC_PRIO_BITS))
	{
		return HAL_ERROR;
	}

	__HAL_RCC_TIM17_CLK_ENABLE();

	htim17.Instance = TIM17;
	htim17.Init.Prescaler = (HAL_RCC_GetPCLK1Freq() / TIM17_COUNTER_HZ) - 1U;
	htim17.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim17.Init.Period = TIM17_PERIOD;
	htim17.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim17.Init.RepetitionCounter = 0U;
	htim17.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
	if (HAL_TIM_Base_Init(&htim17) != HAL_OK)
	{
		return HAL_ERROR;
	}

	HAL_NVIC_SetPriority(TIM17_IRQn, TickPriority, 0U);
	HAL_NVIC_EnableIRQ(TIM17_IRQn);

	if (HAL_TIM_Base_Start_IT(&htim17) != HAL_OK)
	{
		return HAL_ERROR;
	}

	uwTickPrio = TickPriority;
	return HAL_OK;
}

void HAL_SuspendTick(void)
{
	__HAL_TIM_DISABLE_IT(&htim17, TIM_IT_UPDATE);
}

void HAL_ResumeTick(void)
{
	__HAL_TIM_ENABLE_IT(&htim17, TIM_IT_UPDATE);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim)
{
	if (htim->Instance == TIM17)
	{
		HAL_IncTick();
	}
}
