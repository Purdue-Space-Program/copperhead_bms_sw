#include "bench.hpp"

#ifdef PLATFORM_BENCH

#include <array>
#include <cstddef>
#include <cstdint>

#include "board.hpp"
#include "fault.hpp"
#include "stm32c0xx_hal.h"

#include "FreeRTOS.h"
#include "task.h"

namespace bench
{

namespace
{

constexpr int kHook = PLATFORM_BENCH;

constexpr int kSpiHook = 1;
constexpr int kAdcHook = 2;
constexpr int kTelemNoCheckInHook = 3;
constexpr int kHardFaultHook = 4;
constexpr int kIwdgResetHook = 5;
constexpr int kTim16TimerHook = 6;

static_assert(kHook >= kSpiHook && kHook <= kTim16TimerHook);

constexpr uint32_t kHalTimeoutMs = 5U;
constexpr uint32_t kTim16CounterHz = 1'000'000U;
constexpr uint32_t kTim16Period = 0xFFFFU;
constexpr size_t kRdcfgaFrameBytes = 12U;
constexpr std::array<uint8_t, kRdcfgaFrameBytes> kRdcfgaFrame = {0x00U, 0x02U, 0x2BU, 0x0AU, 0xFFU, 0xFFU,
                                                                 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU};

uint32_t readChannel(uint32_t channel)
{
	ADC_ChannelConfTypeDef config{};
	config.Channel = channel;
	config.Rank = ADC_REGULAR_RANK_1;
	config.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
	if (HAL_ADC_ConfigChannel(&board::adc1(), &config) != HAL_OK || HAL_ADC_Start(&board::adc1()) != HAL_OK ||
	    HAL_ADC_PollForConversion(&board::adc1(), kHalTimeoutMs) != HAL_OK)
	{
		return 0U;
	}
	const uint32_t value = HAL_ADC_GetValue(&board::adc1());
	static_cast<void>(HAL_ADC_Stop(&board::adc1()));
	return value;
}

} // namespace

std::array<uint8_t, kRdcfgaFrameBytes> spiRx{};
volatile uint32_t vddaMv = 0U;
volatile uint32_t currentSenseMv = 0U;
TIM_HandleTypeDef tim16{};

void start(TaskHandle_t telemTask)
{
	if constexpr (kHook == kTelemNoCheckInHook)
	{
		vTaskSuspend(telemTask);
	}

	if constexpr (kHook == kHardFaultHook)
	{
		if (!fault::bootReport().hasFault)
		{
			__asm volatile("udf #0");
		}
	}

	if constexpr (kHook == kIwdgResetHook)
	{
		if (fault::bootReport().cause != fault::ResetCause::Iwdg)
		{
			taskDISABLE_INTERRUPTS();
			for (;;)
			{
			}
		}
	}

	if constexpr (kHook == kTim16TimerHook)
	{
		__HAL_RCC_TIM16_CLK_ENABLE();
		tim16.Instance = TIM16;
		tim16.Init.Prescaler = (HAL_RCC_GetPCLK1Freq() / kTim16CounterHz) - 1U;
		tim16.Init.CounterMode = TIM_COUNTERMODE_UP;
		tim16.Init.Period = kTim16Period;
		tim16.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
		tim16.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
		if (HAL_TIM_Base_Init(&tim16) == HAL_OK)
		{
			static_cast<void>(HAL_TIM_Base_Start(&tim16));
		}
	}
}

void tick()
{
	if constexpr (kHook == kSpiHook)
	{
		HAL_GPIO_WritePin(GPIOA, board::kChipSelectPin, GPIO_PIN_RESET);
		static_cast<void>(
		    HAL_SPI_TransmitReceive(&board::spi1(), kRdcfgaFrame.data(), spiRx.data(), kRdcfgaFrameBytes, kHalTimeoutMs));
		HAL_GPIO_WritePin(GPIOA, board::kChipSelectPin, GPIO_PIN_SET);
	}

	if constexpr (kHook == kAdcHook)
	{
		const uint32_t vrefint = readChannel(ADC_CHANNEL_VREFINT);
		const uint32_t sense = readChannel(board::kAdcCurrentChannel);
		if (vrefint != 0U)
		{
			const uint32_t vdda = __LL_ADC_CALC_VREFANALOG_VOLTAGE(vrefint, LL_ADC_RESOLUTION_12B);
			vddaMv = vdda;
			currentSenseMv = __LL_ADC_CALC_DATA_TO_VOLTAGE(vdda, sense, LL_ADC_RESOLUTION_12B);
		}
	}
}

uint32_t micros()
{
	if constexpr (kHook == kTim16TimerHook)
	{
		return __HAL_TIM_GET_COUNTER(&tim16);
	}
	return 0U;
}

} // namespace bench

#else

namespace bench
{

void start([[maybe_unused]] TaskHandle_t telemTask)
{
}

void tick()
{
}

uint32_t micros()
{
	return 0U;
}

} // namespace bench

#endif
