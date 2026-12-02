#pragma once

#include <cstddef>
#include <cstdint>

#include "adbms1818_types.hpp"

namespace adbms1818
{

class Adbms1818Port
{
  public:
	Adbms1818Port(const Adbms1818Port&) = delete;
	Adbms1818Port& operator=(const Adbms1818Port&) = delete;
	Adbms1818Port(Adbms1818Port&&) = delete;
	Adbms1818Port& operator=(Adbms1818Port&&) = delete;

	virtual Status transfer(const uint8_t* txData, uint8_t* rxData, size_t length) = 0;
	virtual void chipSelectLow() = 0;
	virtual void chipSelectHigh() = 0;
	virtual void delayUs(uint32_t microseconds) = 0;
	virtual void sleepMs(uint32_t milliseconds) = 0;
	virtual uint32_t nowTick() = 0;

  protected:
	Adbms1818Port() = default;
	virtual ~Adbms1818Port() = default;
};

} // namespace adbms1818
