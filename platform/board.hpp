#pragma once

#include <cstdint>

#include "stm32c0xx_hal.h"

namespace board
{

constexpr uint32_t kSysClkHz = 48'000'000U;

constexpr uint32_t kSpiPrescaler = 64U;
constexpr uint32_t kSpiBaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
constexpr uint32_t kSpiClockHz = kSysClkHz / kSpiPrescaler;
constexpr uint32_t kSpiMaxClockHz = 1'000'000U;
static_assert(kSpiClockHz <= kSpiMaxClockHz);

constexpr uint32_t kAdcCurrentChannel = ADC_CHANNEL_8;

constexpr uint16_t kSwitchPins = static_cast<uint16_t>(GPIO_PIN_9 | GPIO_PIN_10);
constexpr uint16_t kChipSelectPin = GPIO_PIN_4;
constexpr uint16_t kSpiSckPin = GPIO_PIN_5;
constexpr uint16_t kSpiDataPins = static_cast<uint16_t>(GPIO_PIN_6 | GPIO_PIN_7);
constexpr uint16_t kAdcCurrentPin = GPIO_PIN_8;

void clockInit();
void gpioInit();
void spi1Init();
void adc1Init();

SPI_HandleTypeDef& spi1();
ADC_HandleTypeDef& adc1();

} // namespace board
