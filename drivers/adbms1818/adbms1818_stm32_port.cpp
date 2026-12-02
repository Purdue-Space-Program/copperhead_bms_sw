#include "adbms1818_stm32_port.hpp"

#include "FreeRTOS.h"
#include "board.hpp"
#include "task.h"

namespace adbms1818
{

namespace
{

constexpr uint32_t kSpiTimeoutMs = 5U;
constexpr uint32_t kHzPerMHz = 1'000'000U;
constexpr uint32_t kCyclesPerUs = board::kSysClkHz / kHzPerMHz;
constexpr uint32_t kCyclesPerIteration = 4U;

static_assert(sizeof(TickType_t) == sizeof(uint32_t));

} // namespace

Stm32Adbms1818Port::Stm32Adbms1818Port(SPI_HandleTypeDef& spi) : spi_(spi)
{
}

Status Stm32Adbms1818Port::transfer(const uint8_t* txData, uint8_t* rxData, size_t length)
{
	const HAL_StatusTypeDef result =
	    HAL_SPI_TransmitReceive(&spi_, txData, rxData, static_cast<uint16_t>(length), kSpiTimeoutMs);
	return result == HAL_OK ? Status::Ok : Status::HalError;
}

void Stm32Adbms1818Port::chipSelectLow()
{
	HAL_GPIO_WritePin(GPIOA, board::kChipSelectPin, GPIO_PIN_RESET);
}

void Stm32Adbms1818Port::chipSelectHigh()
{
	HAL_GPIO_WritePin(GPIOA, board::kChipSelectPin, GPIO_PIN_SET);
}

void Stm32Adbms1818Port::delayUs(uint32_t microseconds)
{
	const uint32_t iterations = ((kCyclesPerUs * microseconds) + kCyclesPerIteration - 1U) / kCyclesPerIteration;
	volatile uint32_t counter = 0U;
	while (counter < iterations)
	{
		counter = counter + 1U;
	}
}

void Stm32Adbms1818Port::sleepMs(uint32_t milliseconds)
{
	vTaskDelay(pdMS_TO_TICKS(milliseconds) + 1U);
}

uint32_t Stm32Adbms1818Port::nowTick()
{
	return xTaskGetTickCount();
}

} // namespace adbms1818
