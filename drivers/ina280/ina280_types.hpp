#pragma once

#include <cstdint>

namespace ina280
{

enum class Status : uint8_t
{
	Ok,
	NotInitialised,
	HalError,
	Implausible
};

struct CurrentReading
{
	int32_t milliAmps;
	uint16_t rawCounts;
	uint16_t vddaMilliVolt;
	bool saturated;
	uint16_t seq;
	uint32_t tick;
};

} // namespace ina280
