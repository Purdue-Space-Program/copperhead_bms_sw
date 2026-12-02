#pragma once

#include <cstdint>

namespace ina280
{

int32_t countsToMilliAmps(uint16_t counts, uint16_t vddaMilliVolt);
bool isSaturated(uint16_t counts);

} // namespace ina280
