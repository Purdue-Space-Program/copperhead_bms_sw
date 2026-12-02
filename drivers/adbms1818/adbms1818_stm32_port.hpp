#pragma once

#include <cstddef>
#include <cstdint>

#include "adbms1818_port.hpp"
#include "stm32c0xx_hal.h"

namespace adbms1818
{

class Stm32Adbms1818Port final : public Adbms1818Port
{
  public:
	explicit Stm32Adbms1818Port(SPI_HandleTypeDef& spi);

	Status transfer(const uint8_t* txData, uint8_t* rxData, size_t length) override;
	void chipSelectLow() override;
	void chipSelectHigh() override;
	void delayUs(uint32_t microseconds) override;
	void sleepMs(uint32_t milliseconds) override;
	uint32_t nowTick() override;

  private:
	SPI_HandleTypeDef& spi_;
};

} // namespace adbms1818
