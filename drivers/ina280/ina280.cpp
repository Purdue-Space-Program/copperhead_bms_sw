#include "ina280.hpp"

#include "FreeRTOS.h"
#include "board.hpp"
#include "fault.hpp"
#include "ina280_calibration.hpp"
#include "ina280_scale.hpp"
#include "stm32c0xx_hal.h"
#include "task.h"

namespace ina280
{

namespace
{

constexpr uint32_t kConversionTimeoutMs = 2U;
constexpr uint32_t kVddaMinMilliVolt = 3000U;
constexpr uint32_t kVddaMaxMilliVolt = 3600U;

TaskHandle_t owner = nullptr;
bool initialised = false;
uint16_t seq = 0U;
CurrentReading latest{};

void checkCaller()
{
	if (xTaskGetCurrentTaskHandle() != owner)
	{
		fault::raise(fault::Reason::WrongCaller);
	}
}

Status selectChannel(uint32_t channel)
{
	ADC_ChannelConfTypeDef config{};
	config.Channel = channel;
	config.Rank = ADC_REGULAR_RANK_1;
	config.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
	return HAL_ADC_ConfigChannel(&board::adc1(), &config) == HAL_OK ? Status::Ok : Status::HalError;
}

Status sampleChannel(uint32_t channel, uint16_t& average)
{
	if (selectChannel(channel) != Status::Ok)
	{
		return Status::HalError;
	}
	ADC_HandleTypeDef& adc = board::adc1();
	uint32_t sum = 0U;
	for (uint32_t sample = 0U; sample < kSamples; ++sample)
	{
		if (HAL_ADC_Start(&adc) != HAL_OK || HAL_ADC_PollForConversion(&adc, kConversionTimeoutMs) != HAL_OK)
		{
			HAL_ADC_Stop(&adc);
			return Status::HalError;
		}
		sum += HAL_ADC_GetValue(&adc);
	}
	average = static_cast<uint16_t>((sum + (kSamples / 2U)) / kSamples);
	return Status::Ok;
}

} // namespace

Status init()
{
	owner = xTaskGetCurrentTaskHandle();
	initialised = false;
	if (selectChannel(ADC_CHANNEL_VREFINT) != Status::Ok)
	{
		return Status::HalError;
	}
	initialised = true;
	return Status::Ok;
}

Status read(CurrentReading& out)
{
	checkCaller();
	if (!initialised)
	{
		return Status::NotInitialised;
	}

	uint16_t vrefCounts = 0U;
	uint16_t currentCounts = 0U;
	if (sampleChannel(ADC_CHANNEL_VREFINT, vrefCounts) != Status::Ok ||
	    sampleChannel(board::kAdcCurrentChannel, currentCounts) != Status::Ok)
	{
		return Status::HalError;
	}

	const uint32_t vdda = vrefCounts == 0U ? 0U : __HAL_ADC_CALC_VREFANALOG_VOLTAGE(vrefCounts, ADC_RESOLUTION_12B);
	const bool plausible = vdda >= kVddaMinMilliVolt && vdda <= kVddaMaxMilliVolt;

	seq = static_cast<uint16_t>(seq + 1U);
	CurrentReading reading{};
	reading.rawCounts = currentCounts;
	reading.vddaMilliVolt = plausible ? static_cast<uint16_t>(vdda) : 0U;
	reading.milliAmps = plausible ? countsToMilliAmps(currentCounts, reading.vddaMilliVolt) : 0;
	reading.saturated = isSaturated(currentCounts);
	reading.seq = seq;
	reading.tick = xTaskGetTickCount();
	out = reading;

	if (!plausible)
	{
		return Status::Implausible;
	}
	taskENTER_CRITICAL();
	latest = reading;
	taskEXIT_CRITICAL();
	return Status::Ok;
}

void lastReading(CurrentReading& out)
{
	taskENTER_CRITICAL();
	out = latest;
	taskEXIT_CRITICAL();
}

} // namespace ina280
